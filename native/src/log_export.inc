#include "catalog_inventory.h"
#include "session_privacy.h"
// Still used by the Helldiver health status panel, not the report.
std::string healthObservation();
// Retained exclusively to locate pre-existing presets for read-only migration.
// Diagnostic reporting has no Downloads destination.
static fs::path downloadsFolder(){
    using Folder=HRESULT(WINAPI*)(const GUID&,DWORD,HANDLE,wchar_t**);
    using Free=void(WINAPI*)(void*);
    static HMODULE shell=LoadLibraryExW(L"shell32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    static HMODULE ole=LoadLibraryExW(L"ole32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    static auto folder=shell?reinterpret_cast<Folder>(GetProcAddress(shell,"SHGetKnownFolderPath")):nullptr;
    static auto release=ole?reinterpret_cast<Free>(GetProcAddress(ole,"CoTaskMemFree")):nullptr;
    constexpr GUID downloads={0x374de290,0x123f,0x4565,{0x91,0x64,0x39,0xc4,0x92,0x5e,0x46,0x7b}};
    wchar_t* raw=nullptr;
    if(!folder||!release||FAILED(folder(downloads,0,nullptr,&raw))||!raw)return {};
    fs::path path(raw);release(raw);return path;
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
static Json catalogInventory(std::vector<logbundle::File>* files=nullptr,const Json* events=nullptr){
    hfecapture::CatalogInventory inventory(files);
    std::map<std::string,const Json*> samples;
    if(events)if(auto list=events->Find("events",Json::Array))
        for(const auto& e:list->items){
            auto kind=e.GetString("kind");
            if(kind=="pre_edit_readback"||kind=="tuner_readback"||kind=="reset_readback")
                samples[e.GetString("id")]=&e;
        }
    for(const auto& p:pages)for(int i=0;i<p.count;++i){
        const auto& field=fields[p.first+i];
        if(!researchField(field))continue;
        std::string category=p.category>=0&&p.category<(int)cats.size()&&cats[p.category]?cats[p.category]:"Uncategorized";
        // Imported fields use zero as storage when hasBase is false. Built-in
        // HFE preferences have explicit defaults; other built-in mappings do not.
        const bool known=std::isfinite(field.base)&&(field.native?field.native->hasBase:field.target&&!planetary(field));
        if(!files){inventory.add(category,known);continue;}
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
        auto sample=samples.find(id);
        if(sample!=samples.end()){
            const auto& e=*sample->second;
            item.At("sdk_baseline_status")=Json::MakeString(e.Find("sdk_effective_baseline")?"observed":"unavailable");
            for(auto key:{"seq","kind","observed_value","sdk_effective_baseline","sdk_baseline_source",
                          "first_pre_edit_status","first_pre_edit_effective","first_pre_edit_sdk_baseline","first_pre_edit_sdk_source"})
                if(auto value=e.Find(key))item.At(key)=*value;
        }
        item.At("choice_count")=Json::MakeNumber(field.count,true);
        item.At("has_help")=Json::MakeBool(field.help&&*field.help);
        if(field.native){item.At("unit")=Json::MakeString(field.native->unit);item.At("verified")=Json::MakeBool(field.native->verified);}
        inventory.add(category,known,std::move(item));
    }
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
static const char* captureStatus="Session logging: waiting for first checkpoint.";
static bool captureWrite(const wchar_t* name,const Json& data){
    auto folder=captureFolder();if(folder.empty()){captureStatus="Session logging: logs folder unavailable.";return false;}
    std::error_code ec;fs::create_directories(folder,ec);
    bool ok=!ec&&hfjson::WriteAtomically((folder/name).wstring(),hfjson::Write(data));
    captureStatus=ok?"Session logging: checkpoint saved.":"Session logging: checkpoint failed; will retry.";
    return ok;
}
static void captureCheckpoint(bool force=false){
    static uint64_t saved=0;static ULONGLONG next=0;
    auto now=GetTickCount64();if(!force&&now<next)return;next=now+10000;
    auto version=sessionCapture.version();
    if((force||version!=saved)&&captureWrite(L"session-events.json",privateEvents()))saved=version;
    if(research&&discoveryDirty&&captureWrite(L"discovery.json",discovery))discoveryDirty=false;
}
// Complete static mapping inventory once per loaded catalog. Individual files
// are bounded category shards; no ZIP, raw logs or live memory dumps.
static void captureCatalogCheckpoint(){
    static size_t written=0;static ULONGLONG retry=0;
    auto now=GetTickCount64();if(!research||!stockAttempted||fields.empty()||written==fields.size()||now<retry)return;
    retry=now+30000;
    std::vector<logbundle::File> shards;
    auto index=catalogInventory(&shards);
    auto root=captureFolder();if(root.empty())return;
    bool ok=true;std::error_code ec;
    for(const auto& shard:shards){
        auto dest=root/hfjson::Wide(shard.name);
        fs::create_directories(dest.parent_path(),ec);
        if(ec||!hfjson::WriteAtomically(dest.wstring(),shard.body)){ok=false;break;}
    }
    if(ok&&captureWrite(L"catalog-inventory.json",index))written=fields.size();
}
static size_t researchCursor=0,researchObserved=0,researchUnavailable=0;
static unsigned researchPass=0;
static void captureResearchValues(){
    if(!research||!stockAttempted||fields.empty())return;
    // Limit work to 24 typed reads and 128 inspected rows per one-second tick.
    // First pass prioritizes passive and Helldiver controls, second covers other
    // mapped scalars. Never write, resolve arbitrary memory, or inspect players.
    Json batch;batch.kind=Json::Object;
    batch.At("schema")=Json::MakeString("hfe.research.values.v1");
    auto& rows=batch.At("rows");rows.kind=Json::Array;
    size_t cursor=researchCursor,observed=0,unavailable=0;
    unsigned pass=researchPass;
    for(unsigned visited=0;visited<128&&rows.items.size()<24&&pass<2;++visited){
        if(cursor>=fields.size()){cursor=0;++pass;if(pass>=2)break;}
        const auto& f=fields[cursor++];
        if(!researchField(f)||!basicScalar(f)||!f.component||!*f.component)continue;
        const bool priority=f.native&&(f.native->category=="perks"||(f.native->object&&f.native->object->id=="helldiver/Helldiver"));
        if(priority!=(pass==0))continue;
        HfLiveValue live{};
        bool readable=readScalar(f,live);
        Json row;row.kind=Json::Object;
        row.At("id")=Json::MakeString(identity(f));
        bool valid=readable&&live.now.type==f.type&&std::isfinite(live.now.number);
        row.At("status")=Json::MakeString(valid?"observed":"unavailable");
        if(valid){row.At("observed_value")=Json::MakeNumber(live.now.number,false);++observed;}else ++unavailable;
        if(readable&&live.base.type==f.type&&std::isfinite(live.base.number)){
            row.At("sdk_effective_baseline")=Json::MakeNumber(live.base.number,false);
            row.At("sdk_baseline_source")=Json::MakeString(live.mod?"external_layer":"game_reported");
        }
        if(f.native&&f.native->hasBase&&std::isfinite(f.native->base))
            row.At("catalog_stock")=Json::MakeNumber(f.native->base,false);
        if(valid)rememberScalarBaseline(f,live);
        rows.items.push_back(std::move(row));
    }
    if(!rows.items.empty()){
        auto root=captureFolder();if(root.empty())return;
        std::error_code ec;fs::create_directories(root,ec);if(ec)return;
        // JSON lines are independently parseable; a crash can at most truncate
        // the last line. No other files or destinations are opened.
        std::ofstream stream(root/L"research-values.jsonl",std::ios::binary|std::ios::app);
        stream<<hfecapture::compactJson(hfjson::Write(batch))<<"\n";stream.flush();if(!stream)return;
    }
    researchCursor=cursor;researchPass=pass;researchObserved+=observed;researchUnavailable+=unavailable;
}
static void captureReport(bool force=false){
    static ULONGLONG next=0;auto now=GetTickCount64();if(!force&&now<next)return;
    Json report;report.kind=Json::Object;
    report.At("schema")=Json::MakeString("hfe.session.report.v3");
    report.At("build")=Json::MakeString(api->build_id());
    report.At("sdk")=Json::MakeNumber(api->version,true);
    report.At("profile")=Json::MakeString(hfecapture::profile);
    report.At("research_enabled")=Json::MakeBool(research);
    report.At("knockback_requested")=Json::MakeBool(knockbackOn());
    report.At("knockback_runtime_status")=Json::MakeString(knockbackStatus());
    report.At("god_mode_requested")=Json::MakeBool(godModeOn());
    report.At("mapped_record_groups")=Json::MakeNumber(consumers.size(),true);
    report.At("pending_count")=Json::MakeNumber(pending.size(),true);
    report.At("research_observed")=Json::MakeNumber(researchObserved,true);
    report.At("research_unavailable")=Json::MakeNumber(researchUnavailable,true);
    report.At("research_scan_complete")=Json::MakeBool(researchPass>=2);
    if(research){
        auto& samples=report.At("oxygenator");samples.kind=Json::Array;
        for(const auto& f:fields){
            if(!f.native||f.native->target!="Oxygenator"||!basicScalar(f))continue;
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
        }
    }
    report.At("privacy_policy")=Json::MakeString("Local structured technical data only. No raw log tails, comments, account or player identifiers, paths, input capture, or mod-defined names. Values are observations, not proof of gameplay effects.");
    auto& applied=report.At("applied_values");applied.kind=Json::Object;
    for(const auto& e:edits){auto it=lookup.find(e.first);if(it!=lookup.end()&&researchField(fields[it->second])&&std::isfinite(e.second))applied.At(e.first)=Json::MakeNumber(e.second,false);}
    next=now+(captureWrite(L"expansion-report.json",report)?10000:5000);
}
