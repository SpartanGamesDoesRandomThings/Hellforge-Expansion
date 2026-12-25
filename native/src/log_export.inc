#include "catalog_inventory.h"
#include "session_privacy.h"
#include "research_audit.h"
#include "desktop_export.h"
// Still used by the Helldiver health status panel, not the report.
std::string healthObservation();
// Resolve redirected Windows known folders, including OneDrive Desktop.
static fs::path knownFolder(const GUID& id){
    using Folder=HRESULT(WINAPI*)(const GUID&,DWORD,HANDLE,wchar_t**);
    using Free=void(WINAPI*)(void*);
    static HMODULE shell=LoadLibraryExW(L"shell32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    static HMODULE ole=LoadLibraryExW(L"ole32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    static auto folder=shell?reinterpret_cast<Folder>(GetProcAddress(shell,"SHGetKnownFolderPath")):nullptr;
    static auto release=ole?reinterpret_cast<Free>(GetProcAddress(ole,"CoTaskMemFree")):nullptr;
    wchar_t* raw=nullptr;
    if(!folder||!release||FAILED(folder(id,0,nullptr,&raw))||!raw)return {};
    fs::path path(raw);release(raw);return path;
}
// Downloads remains read-only preset migration; Desktop is explicit export only.
static fs::path downloadsFolder(){
    constexpr GUID id={0x374de290,0x123f,0x4565,{0x91,0x64,0x39,0xc4,0x92,0x5e,0x46,0x7b}};
    return knownFolder(id);
}
static fs::path desktopFolder(){
    constexpr GUID id={0xb4bfcc3a,0xdb2c,0x424c,{0xb0,0x29,0x7f,0xe9,0x9a,0x87,0xc6,0x41}};
    return knownFolder(id);
}

// Only built-in game mappings are eligible for detailed diagnostics. Mod-created
// labels and identifiers can be user-supplied, so never serialize them.
static bool researchField(const Field& f){
    return !f.native || (f.native->object && f.native->object->id.rfind("mod/",0)!=0);
}
static Json privateEvents(){
    auto doc=sessionCapture.snapshot();
    if(auto list=doc.Find("events");list&&list->kind==Json::Array){
        for(auto& row:list->items){
            auto id=row.GetString("id");
            auto it=lookup.find(id);
            bool known=it!=lookup.end()&&researchField(fields[it->second]);
            const auto kind=row.GetString("kind");
            const bool setting=(kind=="setting"||kind=="setting_readback"||kind=="setting_outcome")&&hfecapture::settingToken(id);
            if(!known&&!setting)row.Erase("id");
            row.Erase("label"); // catalog maps identity to its built-in label
            for(const char* key:{"status","sdk_baseline_source","first_pre_edit_sdk_source","first_pre_edit_status"}){
                if(auto v=row.Find(key))if(!hfecapture::diagnosticToken(v->Str()))row.At(key)=Json::MakeString("reported");
            }
            if(row.GetString("kind")=="game_state"&&id.size()==1&&id[0]>='0'&&id[0]<='9')
                row.At("scene_code")=Json::MakeNumber(id[0]-'0',true);
        }
    }
    doc.Erase("started_unix_seconds");
    return doc;
}
// Keep numeric cursors only. Page and field references cannot survive a tick.
struct CatalogProgress {
    size_t fieldCount=fields.size(),pageCount=pages.size(),page=0,saved=0;
    int row=0;
    std::vector<logbundle::File> shards;
    hfecapture::CatalogInventory inventory{&shards,256};
    bool step(){
        const auto start=std::chrono::steady_clock::now();
        for(unsigned n=0;page<pageCount&&n<256;++n){
            if(n&&std::chrono::steady_clock::now()-start>=std::chrono::milliseconds(1))return false;
            const auto& p=pages[page];
            if(row>=p.count){++page;row=0;continue;}
            const auto& field=fields[p.first+row++];
            if(!researchField(field))continue;
            std::string category=p.category>=0&&p.category<(int)cats.size()&&cats[p.category]?cats[p.category]:"Uncategorized";
            // Imported fields use zero as storage when hasBase is false. Built-in
            // HFE preferences have explicit defaults; other built-in mappings do not.
            const bool known=std::isfinite(field.base)&&(field.native?field.native->hasBase:field.target&&!planetary(field));
            Json item;item.kind=Json::Object;
            const auto id=identity(field);
            item.At("id")=Json::MakeString(id);
            item.At("name")=Json::MakeString(field.label?field.label:"");
            item.At("item")=Json::MakeString(p.name?p.name:"");
            item.At("category")=Json::MakeString(category);
            item.At("section")=Json::MakeString(sectionName(field));
            if(field.key)item.At("key")=Json::MakeString(field.key);
            if(field.component)item.At("component")=Json::MakeString(field.component);
            if(field.ref){char record[24];snprintf(record,sizeof record,"0x%016llX",(unsigned long long)field.ref);item.At("record_id_hex")=Json::MakeString(record);}
            if(field.target)item.At("target")=Json::MakeString(field.target);
            item.At("offset")=Json::MakeNumber(field.offset,true);
            item.At("storage_type")=Json::MakeNumber(field.type,true);
            if(field.native&&field.native->Stat()){
                item.At("stat_kind")=Json::MakeString(field.native->statKind);
                item.At("stat_component")=Json::MakeString(field.native->statComponent);
                item.At("stat_record")=Json::MakeNumber(field.native->statRecord,true);
                char hash[24];snprintf(hash,sizeof hash,"0x%016llX",(unsigned long long)field.native->statResource);
                item.At("stat_resource_hex")=Json::MakeString(hash);
            }
            if(field.timing)item.At("timing")=Json::MakeString(field.timing);
            if(std::isfinite(field.low))item.At("min")=Json::MakeNumber(field.low,false);
            if(std::isfinite(field.high))item.At("max")=Json::MakeNumber(field.high,false);
            item.At("configured_base_status")=Json::MakeString(known?"declared":"unavailable");
            item.At("configured_base_source")=Json::MakeString(known?(field.native?"catalog":"hfe_setting_default"):"not_declared");
            item.At("configured_base")=known?Json::MakeNumber(field.base,false):Json{};
            if(field.native&&field.native->hasModDefault&&std::isfinite(field.native->modDefault))
                item.At("mod_default")=Json::MakeNumber(field.native->modDefault,false);
            item.At("sdk_baseline_status")=Json::MakeString("not_observed_in_retained_events");
            item.At("choice_count")=Json::MakeNumber(field.count,true);
            item.At("has_help")=Json::MakeBool(field.help&&*field.help);
            if(field.native){item.At("unit")=Json::MakeString(field.native->unit);item.At("verified")=Json::MakeBool(field.native->verified);}
            inventory.add(category,known,std::move(item));
            if(shards.size()!=saved)return false;
        }
        return page==pageCount&&!inventory.flushOne();
    }
};
static Json catalogIndex(hfecapture::CatalogInventory& inventory){
    auto result=inventory.finish();
    result.At("catalog_import_attempted")=Json::MakeBool(stockAttempted);
    result.At("catalog_objects")=Json::MakeNumber(nativeCatalog.objects.size(),true);
    result.At("loaded_field_entries")=Json::MakeNumber(fields.size(),true);
    result.At("page_count")=Json::MakeNumber(pages.size(),true);
    result.At("count_policy")=Json::MakeString("total_rows counts page row occurrences, not unique field IDs, catalog objects, or mapped record groups.");
    result.At("baseline_policy")=Json::MakeString("Configured defaults are declared metadata only; null is unavailable. SDK observations are retained event samples, not fresh readings or immutable stock. First pre-edit effective values may include existing layers.");
    return result;
}

static fs::path sessionLogsRoot(){const char* root=api->logs_folder(owner);return root&&*root?fs::path(hfjson::Wide(root)):fs::path{};}
static fs::path captureFolder(){
    static fs::path path;
    if(path.empty()){
        auto root=sessionLogsRoot();if(!root.empty())path=root/L"hfe-capture"/std::to_wstring(GetTickCount64());
    }
    return path;
}
static const char* captureStatus="Diagnostics off. No automatic research collection.";
static bool captureWrite(const wchar_t* name,const Json& data){
    auto folder=captureFolder();if(folder.empty()){captureStatus="Session logging: logs folder unavailable.";return false;}
    std::error_code ec;fs::create_directories(folder,ec);
    bool ok=!ec&&hfjson::WriteSnapshot((folder/name).wstring(),hfjson::Write(data));
    captureStatus=ok?"Session logging: checkpoint saved.":"Session logging: checkpoint failed; will retry.";
    return ok;
}
static hfecapture::AuditBuffer auditBuffer;
static double maxCaptureMs=0;
static std::map<std::string,double> captureStageMax;
template<class Fn> static void timedCapture(const char* stage,Fn fn){
    const auto start=std::chrono::steady_clock::now();
    fn();
    auto& peak=captureStageMax[stage];
    peak=std::max(peak,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
}
static unsigned slowCaptureTicks=0;
static bool flushAudit(){
    return auditBuffer.flush([](const std::string& data){
        auto root=captureFolder();if(root.empty())return false;
        std::error_code ec;fs::create_directories(root,ec);if(ec)return false;
        std::ofstream stream(root/L"research-values.jsonl",std::ios::binary|std::ios::app);
        stream.write(data.data(),static_cast<std::streamsize>(data.size()));
        stream.close();return bool(stream);
    });
}
static bool pausedSnapshotFailed=false;
static bool captureCheckpoint(bool force=false){
    if(!sessionCapture.active())return false;
    static uint64_t saved=0;static ULONGLONG next=0;
    auto now=GetTickCount64();if(!force&&now<next)return true;next=now+10000;
    bool ok=flushAudit();
    auto version=sessionCapture.version();
    if(force||version!=saved){
        if(captureWrite(L"session-events.json",privateEvents()))saved=version;
        else ok=false;
    }
    if(research&&discoveryDirty){
        if(captureWrite(L"discovery.json",discovery))discoveryDirty=false;
        else ok=false;
    }
    if(!ok)next=now+5000;
    return ok;
}
// Complete static mapping inventory once per loaded catalog. Individual files
// are bounded category shards; no ZIP, raw logs or live memory dumps.
static bool captureCatalogCheckpoint(bool exporting=false){
    static std::optional<CatalogProgress> job;
    static size_t written=0,writtenPages=0;
    static ULONGLONG retry=0;
    if(!stockAttempted||fields.empty()||(!research&&!job)||
       (written==fields.size()&&writtenPages==pages.size()))return true;
    if(!exporting&&GetTickCount64()<retry)return false;
    if(!job||job->fieldCount!=fields.size()||job->pageCount!=pages.size())job.emplace();
    auto root=captureFolder();if(root.empty())return false;
    do{
        // A failed write must be retried before consuming another row.
        const bool done=job->saved==job->shards.size()&&job->step();
        if(job->saved<job->shards.size()){
            auto& shard=job->shards[job->saved];
            auto dest=root/hfjson::Wide(shard.name);
            std::error_code ec;
            fs::create_directories(dest.parent_path(),ec);
            if(ec||!hfjson::WriteSnapshot(dest.wstring(),shard.body)){
                retry=GetTickCount64()+30000;return false;
            }
            std::string{}.swap(shard.body);
            ++job->saved;
        }
        if(done){
            if(!captureWrite(L"catalog-inventory.json",catalogIndex(job->inventory))){
                retry=GetTickCount64()+30000;return false;
            }
            written=fields.size();writtenPages=pages.size();job.reset();return true;
        }
    }while(exporting);
    return false;
}
// Independent phase sweeps, with armor and diver fields first.
struct ResearchSweep {size_t cursor=0;hfecapture::AuditCounts counts;};
static ResearchSweep researchSweeps[2];
static std::vector<size_t> researchOrder;
static size_t researchCatalogSize=0,researchPriorityCount=0;
static size_t researchObserved=0,researchUnavailable=0;
static unsigned researchPass=0;
static unsigned researchPriority(const Field& f){
    if(f.native&&f.native->category=="perks")return 0;
    if((f.native&&f.native->object&&f.native->object->id=="helldiver/Helldiver")||
       (f.target&&std::strcmp(f.target,"Helldiver")==0))return 1;
    return 2;
}
static void prepareResearchSweep(){
    if(researchCatalogSize==fields.size())return;
    researchCatalogSize=fields.size();researchOrder.clear();researchPriorityCount=0;
    researchSweeps[0]=ResearchSweep{};researchSweeps[1]=ResearchSweep{};
    researchObserved=researchUnavailable=0;researchPass=0;
    std::set<std::string> seen;
    for(unsigned priority=0;priority<3;++priority)for(size_t i=0;i<fields.size();++i){
        const auto& f=fields[i];
        if(!researchField(f)||researchPriority(f)!=priority||!seen.insert(identity(f)).second)continue;
        researchOrder.push_back(i);if(priority<2)++researchPriorityCount;
    }
}
static Json auditCounts(const ResearchSweep& sweep){
    const auto& c=sweep.counts;Json row;row.kind=Json::Object;
    row.At("checked")=Json::MakeNumber(c.checked,true);
    row.At("observed")=Json::MakeNumber(c.observed,true);
    row.At("unavailable")=Json::MakeNumber(c.unavailable,true);
    row.At("metadata_only")=Json::MakeNumber(c.metadata,true);
    row.At("stock_matches")=Json::MakeNumber(c.stockMatch,true);
    row.At("stock_mismatches")=Json::MakeNumber(c.stockMismatch,true);
    row.At("requested_value_mismatches")=Json::MakeNumber(c.requestMismatch,true);
    row.At("complete")=Json::MakeBool(researchCatalogSize!=0&&sweep.cursor==researchOrder.size());
    return row;
}
static void captureResearchValues(unsigned scene){
    if(!research||!stockAttempted||fields.empty()||(scene!=HF_STATE_SHIP&&scene!=HF_STATE_MISSION))return;
    if(auditBuffer.full()&&!flushAudit())return;
    prepareResearchSweep();
    auto& sweep=researchSweeps[scene==HF_STATE_MISSION?1:0];
    if(sweep.cursor>=researchOrder.size())return;
    Json batch;batch.kind=Json::Object;
    batch.At("schema")=Json::MakeString("hfe.research.audit.v2");
    batch.At("phase")=Json::MakeString(scene==HF_STATE_MISSION?"mission":"ship");
    auto& rows=batch.At("rows");rows.kind=Json::Array;
    auto cursor=sweep.cursor;auto counts=sweep.counts;
    auto started=std::chrono::steady_clock::now();
    // Bounded read-only scan. No edits, resets, inputs or actions.
    for(unsigned visited=0;cursor<researchOrder.size()&&visited<48;++visited){
        if(visited&&std::chrono::steady_clock::now()-started>std::chrono::milliseconds(1))break;
        const auto& f=fields[researchOrder[cursor++]];const auto id=identity(f);
        const bool mappedScalar=basicScalar(f)&&((f.component&&*f.component)||(f.native&&f.native->Stat()));
        HfLiveValue live{};MovementReadback movement{};
        const bool localMovement=f.target&&read_movement_value(f.target,f.key,movement);
        bool eligible=mappedScalar||localMovement;
        bool readable=mappedScalar&&readScalar(f,live);
        std::optional<double> observed,base,declared,requested;
        bool external=false;
        if(readable&&live.now.type==f.type&&std::isfinite(live.now.number))observed=live.now.number;
        if(readable&&live.base.type==f.type&&std::isfinite(live.base.number)){base=live.base.number;external=live.mod&&*live.mod;}
        if(f.native&&f.native->hasBase&&std::isfinite(f.native->base))declared=f.native->base;
        if(localMovement){
            if(movement.available)observed=movement.current;
            if(movement.stockKnown)base=movement.stock;
            if(movement.referenceKnown)declared=movement.reference;
        }
        auto edit=edits.find(id);if(eligible&&edit!=edits.end()&&std::isfinite(edit->second))requested=edit->second;
        Json row;row.kind=Json::Object;
        row.At("id")=Json::MakeString(id);
        row.At("status")=Json::MakeString(!eligible?"metadata_only":observed?"observed":"unavailable");
        row.At("gameplay_status")=Json::MakeString("not_tested");
        // Keep unfiltered SDK evidence and independent numeric observations
        // separately. The editor's validated view alone can hide the discrepancy.
        if(f.native&&(f.native->component=="PassiveModifier"||f.native->component=="PassiveStat")){
            HfLiveValue raw{};const auto key=descriptor(&f);
            const bool loaded=api->get_live(owner,f.ref,&key,&raw)!=0;
            const bool typedNow=loaded&&raw.now.type==f.type&&std::isfinite(raw.now.number);
            const bool typedBase=loaded&&raw.base.type==f.type&&std::isfinite(raw.base.number);
            double directValue=0;
            const bool direct=readPassiveNumber(f.component,f.ref,f.offset,directValue);
            auto& audit=row.At("passive_evidence");audit.kind=Json::Object;
            audit.At("sdk_read_succeeded")=Json::MakeBool(loaded);
            audit.At("sdk_now_type")=Json::MakeNumber(raw.now.type,true);
            audit.At("sdk_base_type")=Json::MakeNumber(raw.base.type,true);
            audit.At("sdk_now_valid")=Json::MakeBool(typedNow);
            audit.At("sdk_base_valid")=Json::MakeBool(typedBase);
            if(typedNow)audit.At("sdk_now")=Json::MakeNumber(raw.now.number,false);
            if(typedBase)audit.At("sdk_base")=Json::MakeNumber(raw.base.number,false);
            audit.At("external_base_layer")=Json::MakeBool(raw.mod&&*raw.mod);
            audit.At("independent_read_succeeded")=Json::MakeBool(direct);
            if(direct)audit.At("independent_value")=Json::MakeNumber(directValue,false);
            audit.At("source_comparison")=Json::MakeString(direct&&typedNow?(hfe::diverNumbersAgree(directValue,raw.now.number)?"match":"mismatch"):"insufficient_evidence");
            audit.At("nonzero_stock_reads_zero")=Json::MakeBool(declared&&*declared!=0&&((typedNow&&raw.now.number==0)||(direct&&directValue==0)));
        }
        if(observed)row.At("observed_value")=Json::MakeNumber(*observed,false);
        if(base){
            row.At("sdk_effective_baseline")=Json::MakeNumber(*base,false);
            row.At("sdk_baseline_source")=Json::MakeString(external?"external_layer":"game_reported");
        }
        if(declared)row.At("catalog_stock")=Json::MakeNumber(*declared,false);
        if(requested)row.At("hfe_requested_value")=Json::MakeNumber(*requested,false);
        if(localMovement){
            row.At("active_record")=Json::MakeBool(movement.activeRecord);
            if(movement.templateKnown)row.At("template_value")=Json::MakeNumber(movement.templateValue,false);
        }
        const auto* stock=hfecapture::stockAudit(declared,base,external);
        const auto* request=hfecapture::requestAudit(requested,observed);
        row.At("stock_check")=Json::MakeString(stock);
        row.At("request_check")=Json::MakeString(request);
        counts.add(eligible,observed.has_value(),stock,request);
        if(mappedScalar&&observed)rememberScalarBaseline(f,live);
        rows.items.push_back(std::move(row));
    }
    if(!rows.items.empty()){
        auditBuffer.append(hfecapture::compactJson(hfjson::Write(batch)));
        if(auditBuffer.full()||cursor==researchOrder.size())flushAudit();
    }
    sweep.cursor=cursor;sweep.counts=counts;
    researchObserved=researchSweeps[0].counts.observed+researchSweeps[1].counts.observed;
    researchUnavailable=researchSweeps[0].counts.unavailable+researchSweeps[1].counts.unavailable;
    researchPass=unsigned(researchSweeps[0].cursor==researchOrder.size())+unsigned(researchSweeps[1].cursor==researchOrder.size());
}
static bool captureReport(bool force=false){
    if(!sessionCapture.active())return false;
    static ULONGLONG next=0;auto now=GetTickCount64();if(!force&&now<next)return true;
    Json report;report.kind=Json::Object;
    report.At("schema")=Json::MakeString("hfe.session.report.v3");
    report.At("build")=Json::MakeString(api->build_id());
    report.At("sdk")=Json::MakeNumber(api->version,true);
    report.At("profile")=Json::MakeString(hfecapture::profile);
    auto& wheel=report.At("ammo_wheel");wheel.kind=Json::Object;
    wheel.At("opens")=Json::MakeNumber(wheelStats.opens,true);
    wheel.At("hud_closed")=Json::MakeNumber(wheelStats.closed,true);
    wheel.At("hud_unavailable")=Json::MakeNumber(wheelStats.unavailable,true);
    wheel.At("hud_open_frames")=Json::MakeNumber(wheelStats.frames,true);
    wheel.At("drawn_frames")=Json::MakeNumber(wheelStats.draws,true);
    wheel.At("direction_reads")=Json::MakeNumber(wheelStats.actionReads,true);
    wheel.At("direction_presses")=Json::MakeNumber(wheelStats.presses,true);
    wheel.At("queued")=Json::MakeNumber(wheelStats.queued,true);
    wheel.At("route")=Json::MakeString(wheelStats.route);
    wheel.At("last_duration_ms")=Json::MakeNumber(wheelStats.lastDuration,true);
    wheel.At("last_end")=Json::MakeString(wheelStats.lastEnd);
    report.At("audit_writes")=Json::MakeNumber(auditBuffer.writes,true);
    report.At("audit_write_failures")=Json::MakeNumber(auditBuffer.failures,true);
    report.At("audit_buffered_batches")=Json::MakeNumber(auditBuffer.batches,true);
    report.At("capture_tick_max_ms")=Json::MakeNumber(maxCaptureMs,false);
    auto& peaks=report.At("capture_stage_max_ms");peaks.kind=Json::Object;
    for(const auto& peak:captureStageMax)peaks.At(peak.first)=Json::MakeNumber(peak.second,false);
    report.At("capture_ticks_over_5ms")=Json::MakeNumber(slowCaptureTicks,true);
    report.At("research_enabled")=Json::MakeBool(research);
    report.At("knockback_requested")=Json::MakeBool(knockbackOn());
    report.At("knockback_runtime_status")=Json::MakeString(knockbackStatus());
    report.At("god_mode_requested")=Json::MakeBool(godModeOn());
    report.At("mapped_record_groups")=Json::MakeNumber(consumers.size(),true);
    report.At("pending_count")=Json::MakeNumber(pending.size(),true);
    report.At("research_observed")=Json::MakeNumber(researchObserved,true);
    report.At("research_unavailable")=Json::MakeNumber(researchUnavailable,true);
    report.At("research_scan_complete")=Json::MakeBool(researchPass>=2);
    report.At("research_unique_mappings")=Json::MakeNumber(researchOrder.size(),true);
    report.At("research_priority_mappings")=Json::MakeNumber(researchPriorityCount,true);
    report.At("ship_audit")=auditCounts(researchSweeps[0]);
    report.At("mission_audit")=auditCounts(researchSweeps[1]);
    HfSession context{};api->session(owner,&context);
    auto scene=api->game_state(owner);
    if(research&&context.role==HF_SESSION_SOLO&&(scene==HF_STATE_SHIP||scene==HF_STATE_MISSION)){
        auto& reactions=report.At("reaction_checks");reactions.kind=Json::Array;
        for(const char* key:{"extended.diver.push_scale","extended.diver.push_cap","extended.diver.push_gate",
                             "extended.diver.massive_gate","extended.diver.massive_enabled",
                             "extended.diver.knock_enabled","extended.diver.knock_ragdoll"}){
            MovementReadback sample{};read_movement_value("Helldiver",key,sample);
            Json row;row.kind=Json::Object;
            row.At("key")=Json::MakeString(key);
            row.At("status")=Json::MakeString(sample.available?"record_observed":sample.templateKnown?"template_only":"unavailable");
            if(sample.available)row.At("observed")=Json::MakeNumber(sample.current,false);
            if(sample.templateKnown)row.At("template")=Json::MakeNumber(sample.templateValue,false);
            if(sample.referenceKnown)row.At("reference")=Json::MakeNumber(sample.reference,false);
            if(sample.stockKnown)row.At("sdk_stock")=Json::MakeNumber(sample.stock,false);
            row.At("gameplay_status")=Json::MakeString("not_tested");
            reactions.items.push_back(std::move(row));
        }
        auto& samples=report.At("oxygenator");samples.kind=Json::Array;
        for(auto index:oxygenatorRows){
            const auto& f=fields[index];
            if(!basicScalar(f))continue;
            HfLiveValue value{};
            if(!readScalar(f,value)||value.now.type!=f.type||!std::isfinite(value.now.number))continue;
            Json row;row.kind=Json::Object;
            row.At("key")=Json::MakeString(f.key);
            row.At("observed")=Json::MakeNumber(value.now.number,false);
            if(f.native->hasBase)row.At("stock")=Json::MakeNumber(f.native->base,false);
            samples.items.push_back(std::move(row));
        }
        HfPassives p{};if(api->get_passives(owner,&p)&&p.players==1){
            report.At("worn_armor_passive")=Json::MakeNumber(p.kit_armor,true);
            report.At("applied_armor_passive")=Json::MakeNumber(p.armor,true);
            report.At("applied_second_passive")=Json::MakeNumber(p.second,true);
            report.At("requested_armor_passive")=Json::MakeNumber(p.want_armor,true);
            report.At("requested_second_passive")=Json::MakeNumber(p.want_second,true);
            report.At("passive_override_held")=Json::MakeBool(p.held!=0);
            const char* armorStates[]={"idle","waiting_for_slot","kit_and_slot_matched","unavailable_or_write_failed","other_slot_request_or_conflict","package_required"};
            report.At("armor_base_sync_status")=Json::MakeString(armorStates[std::min(armorPassiveSyncStatus(),5u)]);
        }
        report.At("armor_effect_profile")=armorEffectReport();
    }
    report.At("privacy_policy")=Json::MakeString("Local structured technical data only. No raw log tails, comments, account or player identifiers, paths, input capture, or mod-defined names. Values are observations, not proof of gameplay effects.");
    auto& applied=report.At("applied_values");applied.kind=Json::Object;
    for(const auto& e:edits){auto it=lookup.find(e.first);if(it!=lookup.end()&&researchField(fields[it->second])&&std::isfinite(e.second))applied.At(e.first)=Json::MakeNumber(e.second,false);}
    const bool saved=captureWrite(L"expansion-report.json",report);
    next=now+(saved?10000:5000);
    return saved;
}

static std::string desktopExportStatus=sandboxSession()?"Sandbox exports stay in the current session folder.":"Copy collected research to your Desktop.";
static bool ordinaryExportPath(const fs::path& p,bool directory){
    DWORD attrs=GetFileAttributesW(p.c_str());
    return attrs!=INVALID_FILE_ATTRIBUTES&&!(attrs&FILE_ATTRIBUTE_REPARSE_POINT)&&
           ((attrs&FILE_ATTRIBUTE_DIRECTORY)!=0)==directory;
}
// The editor lock also serializes capture writes. Export only the explicit
// structured report allowlist; never traverse the parent SDK session folder.
static void exportResearchDesktop(){
    if(!flushAudit()){desktopExportStatus="Research data could not be saved. Retry export.";return;}
    const bool active=sessionCapture.active();
    if(!hfecapture::readyForExport(active,pausedSnapshotFailed,
            []{return captureCheckpoint(true);},[]{return captureReport(true);})){
        desktopExportStatus=active?"Snapshot refresh failed. Retry export.":
            "Incomplete checkpoint. Resume Diagnostics and retry export.";
        return;
    }
    const bool sandbox=sandboxSession();
    const auto src=captureFolder(),destination=sandbox?sessionLogsRoot():desktopFolder();
    if(!sessionCapture.active()&&(src.empty()||!ordinaryExportPath(src,true))){
        desktopExportStatus="No research captured this session. Turn Diagnostics on to collect it.";return;
    }
    if(src.empty()||!destination.is_absolute()||!ordinaryExportPath(src,true)){
        desktopExportStatus="Export unavailable. Check the session and destination folders.";return;
    }
    if(!captureCatalogCheckpoint(true)){
        desktopExportStatus="Catalog could not be saved. Retry export.";return;
    }
    SYSTEMTIME now{};GetLocalTime(&now);
    wchar_t name[96]{};
    swprintf_s(name,L"HFE-Research-%04u%02u%02u-%02u%02u%02u-%llu",
        unsigned(now.wYear),unsigned(now.wMonth),unsigned(now.wDay),
        unsigned(now.wHour),unsigned(now.wMinute),unsigned(now.wSecond),
        static_cast<unsigned long long>(GetTickCount64()));
    auto dest=destination/name;
    std::error_code ec;
    if(!fs::create_directory(dest,ec)||ec){
        desktopExportStatus=ec?"Export folder error ("+folderError(ec)+").":
            "Export folder already exists. Retry export.";
        return;
    }
    size_t count=0;bool ok=true;
    const auto copyOne=[&](const fs::path& from,const fs::path& to){
        if(!ordinaryExportPath(from,false)){ok=false;return;}
        std::error_code error;
        if(!fs::copy_file(from,to,fs::copy_options::none,error)||error)ok=false;
        else ++count;
    };
    for(const char* n:{"session-events.json","expansion-report.json","discovery.json","catalog-inventory.json","research-values.jsonl"}){
        if(!hfecapture::desktopReportName(n))continue;
        auto from=src/n;
        ec.clear();
        if(fs::exists(from,ec))copyOne(from,dest/n);
        else if(ec||std::string_view(n)=="expansion-report.json"||std::string_view(n)=="session-events.json")ok=false;
    }
    const auto catalog=src/L"catalog",shards=catalog/L"categories";
    ec.clear();
    if(fs::exists(shards,ec)){
        if(!ordinaryExportPath(catalog,true)||!ordinaryExportPath(shards,true))ok=false;
        else{
            const auto out=dest/L"catalog"/L"categories";
            fs::create_directories(out,ec);
            if(ec)ok=false;
            else{
                fs::directory_iterator it(shards,ec),end;
                for(;!ec&&it!=end;it.increment(ec)){
                    const auto filename=it->path().filename();
                    if(hfecapture::desktopShardName(filename.string()))copyOne(it->path(),out/filename);
                }
                if(ec)ok=false;
            }
        }
    }else if(ec)ok=false;
    desktopExportStatus=(ok?"Exported ":"Partial export: ")+std::to_string(count)+
        (sandbox?" files to this session under game/HFE-Research-*.":" files to Desktop.");
}
