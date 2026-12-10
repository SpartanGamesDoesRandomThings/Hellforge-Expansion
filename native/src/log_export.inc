#include "log_bundle.h"
#include "catalog_inventory.h"
#include "session_log_windows.h"
// Resolve the user's redirected Downloads location without adding loader link dependencies.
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
// Retain known diagnostic phrases only. Free-form payloads can contain IDs, paths or credentials.
static std::string diagnosticLines(const std::string& raw){
    const char* terms[]={"Expansion camera","hfe.field-console","unavailable","could not","failed","error",
        "refused","warning","conflict","loaded","register","session","mission","respawn","shutdown"};
    std::string out;
    size_t start=raw.size()>262144?raw.size()-262144:0;
    if(start){start=raw.find('\n',start);if(start==std::string::npos)return "No complete log lines in tail.\n";++start;}
    unsigned lineNo=0;
    while(start<raw.size()){
        auto end=raw.find('\n',start);std::string line=raw.substr(start,end-start);
        std::transform(line.begin(),line.end(),line.begin(),[](unsigned char c){return (char)tolower(c);});
        std::string tags;
        for(auto term:terms){std::string lower=term;std::transform(lower.begin(),lower.end(),lower.begin(),::tolower);
            if(line.find(lower)!=std::string::npos){if(!tags.empty())tags+=" | ";tags+=term;}}
        ++lineNo;if(!tags.empty())out+=std::to_string(lineNo)+"  "+tags+"\n";
        if(end==std::string::npos)break;start=end+1;
    }
    return out.empty()?"No recognized events in log tail.\n":out;
}
// Catalog metadata only; never scan every live record to construct an export.
// Manual ZIPs contain complete category shards. Recovery ZIPs/checkpoints contain counts.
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
static bool rawSessionLogs=false;
static fs::path captureFolder(){
    static fs::path path;
    if(path.empty()){
        auto root=sessionLogsRoot();if(!root.empty())path=root/L"hfe-capture"/(std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    }
    return path;
}
static const char* captureStatus="Session capture: waiting for first checkpoint.";
static bool captureWrite(const wchar_t* name,const Json& data){
    auto folder=captureFolder();if(folder.empty()){captureStatus="Session capture: logs folder unavailable.";return false;}
    std::error_code ec;fs::create_directories(folder,ec);
    bool ok=!ec&&hfjson::WriteAtomically((folder/name).wstring(),hfjson::Write(data));
    captureStatus=ok?"Session capture: local checkpoint saved.":"Session capture: checkpoint failed; retry scheduled.";
    return ok;
}
static void captureCatalogCheckpoint(){
    static bool written=false;static ULONGLONG retry=0;
    auto now=GetTickCount64();
    if(!written&&stockAttempted&&now>=retry){retry=now+30000;written=captureWrite(L"catalog-inventory.json",catalogInventory());}
}
static void captureCheckpoint(bool force=false){
    static uint64_t saved=0;static ULONGLONG next=0;
    if(!sessionCapture.active()&&!force)return;
    auto now=GetTickCount64();if(!force&&now<next)return;next=now+10000;
    auto version=sessionCapture.version();
    if(version!=saved&&captureWrite(L"session-events.json",sessionCapture.snapshot())){
        saved=version;api->log(owner,"HFE session checkpoint saved (%s, event revision %llu).",hfecapture::profile,(unsigned long long)version);
    }
    if(research&&discoveryDirty&&captureWrite(L"discovery.json",discovery))discoveryDirty=false;
}
std::string healthObservation();
std::string exportShipActionTrace();
// Only SDK-described top-level session log files, never arbitrary session files or recursive ZIPs.
static void collectSessionLogs(std::vector<logbundle::File>& files,Json& manifest){
    auto root=sessionLogsRoot();std::set<std::string> names={"modloader.log","mod-hfe.field-console.log"};
    std::error_code ec;size_t skipped=0;
    if(!root.empty()){
        fs::directory_iterator it(root,ec),last;
        for(;!ec&&it!=last;it.increment(ec)){
            auto name=it->path().filename().u8string();
            if(!hfecapture::sessionLogName(name)||names.count(name))continue;
            if(names.size()<hfecapture::maxLogs)names.insert(name);else ++skipped;
        }
    }
    manifest.At("enumeration_incomplete")=Json::MakeBool(root.empty()||bool(ec));
    manifest.At("logs_omitted_by_count_limit")=Json::MakeNumber(skipped,true);
    auto& list=manifest.At("session_logs");list.kind=Json::Array;
    size_t remaining=hfecapture::totalTailBytes;
    // Spend the shared read budget on the loader and HFE logs first.
    std::vector<std::string> ordered{"modloader.log", "mod-hfe.field-console.log"};
    for (const auto& name : names)
        if (name != ordered[0] && name != ordered[1]) ordered.push_back(name);
    for(const auto& name:ordered){
        std::string raw;bool truncated=false;
        size_t bytesRead = 0;
        bool ok=!root.empty()&&remaining>1&&hfecapture::readLogTail((root/hfjson::Wide(name)).wstring(),
            std::min(remaining-1,hfecapture::tailBytes),raw,truncated,&bytesRead);
        remaining -= bytesRead;
        Json row;row.kind=Json::Object;row.At("name")=Json::MakeString(name);
        row.At("available")=Json::MakeBool(ok);row.At("truncated")=Json::MakeBool(truncated);
        row.At("bytes_read")=Json::MakeNumber(bytesRead,true);
        row.At("tail_bytes")=Json::MakeNumber(raw.size(),true);
        // Preserve the two historical ZIP member names for existing report consumers.
        auto member=(name=="modloader.log"||name=="mod-hfe.field-console.log")?name:"hellforge-session/"+name;
        row.At("archive_member")=Json::MakeString(member);
        list.items.push_back(std::move(row));
        if(ok){
            files.push_back({member,rawSessionLogs?std::move(raw):diagnosticLines(raw)});
        }else files.push_back({member,"Source unavailable or session log budget exhausted.\n"});
    }
}
static std::string buildSessionArchive(bool manual=false){
    std::vector<logbundle::File> files;
    Json manifest;manifest.kind=Json::Object;manifest.At("schema")=Json::MakeString("hfe.session.bundle.v2");
    manifest.At("profile")=Json::MakeString(hfecapture::profile);
    manifest.At("raw_log_tails")=Json::MakeBool(rawSessionLogs);
    collectSessionLogs(files,manifest);
    files.push_back({"session-manifest.json",hfjson::Write(manifest)});
    auto events=sessionCapture.snapshot();
    files.push_back({"session-events.json",hfjson::Write(events)});
    files.push_back({"expansion-dev-design-v4.txt",devSerialize()});
    // Only generated, bounded numeric observations and fixed labels; no raw log payloads.
    auto shipTrace=exportShipActionTrace();
    if(!shipTrace.empty())files.push_back({"ship-movement-trace.csv",shipTrace});
    Json report;report.kind=Json::Object;report.At("version")=Json::MakeString("0.9.3");
    report.At("build")=Json::MakeString(api->build_id());report.At("sdk")=Json::MakeNumber(api->version,true);
    report.At("eye_height_cm")=Json::MakeNumber(heightCentimeters.load(),true);
    report.At("eye_forward_cm")=Json::MakeNumber(eyeCentimeters.load(),true);
    report.At("body_follows_camera")=Json::MakeBool(faceCamera.load());
    report.At("vehicle_view_mask")=Json::MakeNumber(vehicleViews.load(),true);
    report.At("camera_status")=Json::MakeString(cameraStatus());
    report.At("first_person_shortcut_vk")=Json::MakeNumber(fpKey.load(),true);
    report.At("first_person_requested")=Json::MakeNumber(fpRequested.load(),true);
    report.At("unrestricted_beacons_requested")=Json::MakeNumber(unrestrictedBeacons.load(),true);
    report.At("selected_override_projectile")=Json::MakeNumber(ammo_selected_projectile(),true);
    report.At("last_resolved_override_projectile")=Json::MakeNumber(ammo_last_override(),true);
    report.At("live_solo_health")=Json::MakeString(healthObservation());
    report.At("session_research_enabled")=Json::MakeNumber(research?1:0,true);
    report.At("capture_profile")=Json::MakeString(hfecapture::profile);
    report.At("catalog_status")=Json::MakeString(stockStatus);
    report.At("god_mode_requested")=Json::MakeBool(godModeOn());
    auto& applied=report.At("applied_values");applied.kind=Json::Object;
    for(const auto& e:edits)if(std::isfinite(e.second))applied.At(e.first)=Json::MakeNumber(e.second,false);
    if(research){
        report.At("discovery")=discovery;
        files.push_back({"discovery.json",hfjson::Write(discovery)});
        // Automatic checkpoints need counts, not tens of megabytes of repeated rows.
        // Manual exports generate a fresh, complete category index and bounded shards.
        auto inventory=catalogInventory(manual?&files:nullptr,&events);
        report.At("catalog_coverage")=inventory;
        files.push_back({"catalog-inventory.json",hfjson::Write(inventory)});
    }
    readExternalValues(true);
    const std::string infusion="F8|boosters|Experimental Infusion|status.incoming_damage_scale";
    Json& audit=report.At("experimental_infusion");audit.kind=Json::Object;
    if(auto value=journalValue(infusion))audit.At("saved_hfe")=Json::MakeNumber(*value,false);
    if(externalValues.count(infusion))audit.At("saved_local_stats")=Json::MakeNumber(externalValues.at(infusion),false);
    auto infusionRow=lookup.find(infusion);
    if(infusionRow!=lookup.end())audit.At("live_record")=Json::MakeString(scalarSummary(fields[infusionRow->second]));
    auto& inventory=report.At("mod_log_inventory");inventory.kind=Json::Array;
    for(const auto& row:manifest.At("session_logs").items){
        const auto name=row.GetString("name");
        if(name.rfind("mod-",0)==0)inventory.items.push_back(Json::MakeString(name));
    }
    report.At("mod_log_inventory_note")=Json::MakeString("Recognized local mod log basenames only; logs may be stale and do not prove active mods, load order or stat ownership.");
    auto& sources=report.At("external_saved_sources");sources.kind=Json::Object;
    for(const auto& item:externalSources)if(lookup.count(item.first))sources.At(item.first)=Json::MakeString(item.second);
    report.At("mapped_record_groups")=Json::MakeNumber(consumers.size(),true);
    report.At("pending")=Json::MakeNumber(pending.size(),true);
    auto& lines=report.At("apply_and_restore");lines.kind=Json::Array;
    for(auto& s:outcomes)lines.items.push_back(Json::MakeString(s));
    report.At("log_policy")=Json::MakeString(rawSessionLogs?"Raw bounded local session log tails; review for private information before sharing.":"Filtered bounded session log tails; free-form payloads omitted.");
    files.push_back({"expansion-report.json",hfjson::Write(report)});
    return logbundle::archive(files);
}
static bool writeSessionZip(const fs::path& path,const std::string& bytes){
    return !path.empty()&&hfjson::WriteAtomically(path.wstring(),bytes);
}
static void captureArchive(bool force){
    static ULONGLONG next=0;
    auto now=GetTickCount64();if(!force&&now<next)return;
    auto root=sessionLogsRoot();
    if(root.empty()){next=now+10000;return;}
    auto bytes=buildSessionArchive();
    bool ok=writeSessionZip(root/L"hfe-session-latest.zip",bytes);
    next=now+(ok?hfecapture::archiveIntervalMs:10000);
    captureStatus=ok?"Session capture: recovery ZIP saved in HellForge.":"Session capture: recovery ZIP failed; retry scheduled.";
    api->log(owner,"HFE recovery ZIP %s (%s).",ok?"saved":"failed",hfecapture::profile);
}
static void exportLogs(){
    sessionCapture.record("export","","","ZIP requested");captureCheckpoint(true);
    if(research){HfSession context{};api->session(owner,&context);if(context.role==HF_SESSION_SOLO)discover();}
    captureCheckpoint(true);
    auto bytes=buildSessionArchive(true);auto root=sessionLogsRoot();
    auto name=L"HellForge-Expansion-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L".zip";
    auto result=hfecapture::writeCopies(root,downloadsFolder(),fs::path(name),bytes,writeSessionZip);
    // The recovery ZIP is the same bytes as both manual export copies.
    bool latest=!root.empty()&&writeSessionZip(root/L"hfe-session-latest.zip",bytes);
    if(result.session&&result.downloads)strcpy(message,"Saved identical ZIPs in Downloads and HellForge session logs.");
    else if(result.session)strcpy(message,"Saved session ZIP; Downloads copy failed.");
    else if(result.downloads)strcpy(message,"Saved Downloads ZIP; HellForge session copy failed.");
    else strcpy(message,"Could not save either export ZIP.");
    captureStatus=latest?"Session capture: recovery ZIP saved in HellForge.":"Session capture: recovery ZIP write failed.";
    api->log(owner,"HFE manual ZIP export: session %s, Downloads %s, recovery %s.",
        result.session?"saved":"failed",result.downloads?"saved":"failed",latest?"saved":"failed");
}
