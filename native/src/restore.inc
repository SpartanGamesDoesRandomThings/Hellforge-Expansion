#include "journal_merge.h"
// The journal lives in Expansion settings under the session LocalAppData.
static void prepareBrowser();
static std::map<std::string,double> desired,remaining;
static std::set<std::string> unsaved;
static bool journalRead=false,journalBlocked=false;
static fs::path journalPath(){return pref[0]?dataHome()/L"field-editor-v1.json":fs::path{};}
static void readJournal(){
    if(journalRead)return;journalRead=true;
    auto path=journalPath();if(path.empty()){journalBlocked=true;return;}
    std::error_code ec;if(!fs::exists(path,ec)&&!ec){
        if(planets::path.empty())return;
        auto old=planets::path.parent_path()/L"expansion-settings"/L"field-editor-v1.json";
        if(!fs::exists(old,ec))return;path=old;
    }
    Json doc;if(!readDoc(path,doc)||doc.GetNumber("version")!=1||doc.GetString("build")!=api->build_id()||!doc.Find("values",Json::Object)){
        journalBlocked=true;api->log(owner,"Saved settings unreadable or from another build. Existing file preserved.");return;
    }
    for(auto& e:doc.Find("values")->members)if(e.second.kind==Json::Number&&isfinite(e.second.AsNumber()))desired[e.first]=e.second.AsNumber();
    fpRequested=GetPrivateProfileIntW(L"screen",L"fpEnabled",desired.count("Camera and visuals|extended.camera.first_person") && desired.at("Camera and visuals|extended.camera.first_person")==1,pref)!=0;
    unrestrictedBeacons=GetPrivateProfileIntW(L"screen",L"freeBeacons",desired.count("Stratagem beacons|extended.beacon.global") && desired.at("Stratagem beacons|extended.beacon.global")==1,pref)!=0;
    auto oldTimer=desired.find("Mission timer|extended.timer.pause");
    if(oldTimer!=desired.end()){
        timerWanted=GetPrivateProfileIntW(L"screen",L"timerPause",oldTimer->second!=0,pref)!=0;
        if(WritePrivateProfileStringW(L"screen",L"timerPause",timerWanted?L"1":L"0",pref)){
            unsaved.insert(oldTimer->first);desired.erase(oldTimer);
        }
    }
    auto oldEye=desired.find("Camera and visuals|extended.camera.forward");
    int fallbackEye=oldEye==desired.end()?24:int(std::lround(std::clamp(oldEye->second,0.,0.6)*100));
    eyeCentimeters=std::clamp((int)GetPrivateProfileIntW(L"screen",L"fpEyeCm",fallbackEye,pref),-20,60);
    if(!desired.empty())prepareBrowser();
    for(const auto& group:oldKeys){
        for(const auto& alias:group.second){
            auto entry=desired.find(alias);
            if(entry!=desired.end()){desired.emplace(group.first,entry->second);desired.erase(entry);}
        }
    }
    // Remove retired local reaction and Helldiver passive settings from the active journal only.
    // Named historical presets remain intact and their obsolete rows are skipped.
    for(auto it=desired.begin();it!=desired.end();){
        const auto& key=it->first;
        if(diver_workspace::retiredPassiveSaved(key)||
           key.rfind("Helldiver|extended.diver.knock_",0)==0||
           key.rfind("Helldiver|extended.diver.massive_",0)==0||
           key.rfind("Helldiver|extended.diver.push_",0)==0){
            unsaved.insert(key);it=desired.erase(it);
        }else ++it;
    }
    remaining=desired;
}
static bool writeJournal(){
    readJournal();if(journalBlocked)return false;
    auto path=journalPath();std::error_code ec;fs::create_directories(path.parent_path(),ec);
    if(ec)return false;
    // Serialize cooperating sessions across the read/merge/replace sequence.
    auto lockPath=path.wstring()+L".lock";
    HANDLE lock=CreateFileW(lockPath.c_str(),GENERIC_WRITE|DELETE,0,nullptr,OPEN_ALWAYS,
                            FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,nullptr);
    if(lock==INVALID_HANDLE_VALUE)return false;
    Json doc;bool exists=fs::exists(path,ec);
    bool ok=!ec;
    if(ok&&exists)ok=readDoc(path,doc);
    if(ok)ok=mergeJournal(doc,exists,api->build_id(),desired,unsaved);
    if(ok)ok=hfjson::WriteAtomically(path.wstring(),hfjson::Write(doc));
    CloseHandle(lock);
    if(ok)unsaved.clear();
    return ok;
}
static std::recursive_mutex editorMutex;
static void prepareBrowser(){
    if(stockAttempted)return;
    stockAttempted=true;
    importStock(ownFolder+L"\\catalog");
    for(size_t i=0;i<pages.size();i++)if(!strcmp(pages[i].name,"All planets")){
        auto base=pages[i];const char* fronts[]={"Terminid planets","Automaton planets","Illuminate planets"};
        for(unsigned j=0;j<3;j++){
            pages.push_back({fronts[j],(int)fields.size(),base.count,base.category});
            for(int n=0;n<base.count;n++){auto f=fields[base.first+n];f.ref=planets::frontBase+j+2;fields.push_back(f);}
        }
        break;
    }
    combinePages();indexRoutes();filter();restoreNavigation();api->log(owner,"%s",stockStatus.c_str());
}
#include "coop.inc"
static void restoreTick(HfMod*,float,void*){
    auto scene=api->game_state(owner);if(scene!=HF_STATE_SHIP&&scene!=HF_STATE_MISSION)return;
    static ULONGLONG next=0;auto now=GetTickCount64();if(now<next)return;next=now+1500;
    std::lock_guard<std::recursive_mutex> lock(editorMutex);readJournal();
    HfSession session{};api->session(owner,&session);
    if(session.role!=HF_SESSION_SOLO&&!gripRecords.held.empty())gripRecords.release(api,owner);
    if(!coop::tick(session))return;
    // Retry only explicitly applied, still-identical grip drafts. Restaging or
    // discarding replaces the draft and removes permission to retry it.
    if(session.role==HF_SESSION_SOLO&&!pending.empty()){
        static std::string lastGrip;
        auto it=pending.upper_bound(lastGrip);
        for(size_t n=0;n<pending.size();++n){
            if(it==pending.end())it=pending.begin();
            const auto& draft=it->second;
            if(draft.waitForGrip){
                lastGrip=it->first;
                HfLiveValue sample{};
                if(readScalar(fields[draft.index],sample))applyPending(lastGrip);
                break;
            }
            ++it;
        }
    }
    if(remaining.empty())return;
    char saved[sizeof message];memcpy(saved,message,sizeof saved);
    static std::map<std::string,ULONGLONG> heldUntil;
    static std::map<std::string,std::string> reported;
    static std::string cursor;auto it=remaining.upper_bound(cursor);
    if(it==remaining.end())it=remaining.begin();
    for(unsigned count=0;count<24&&it!=remaining.end();count++){
        cursor=it->first;if(pending.count(cursor) || (heldUntil.count(cursor) && now<heldUntil[cursor])){++it;continue;}auto idx=lookup.find(it->first);
        if(idx==lookup.end()){++it;continue;} // preserve absent mod identities; never remap or delete them
        auto& f=fields[idx->second];double v=it->second;
        if(f.native&&mission_uses::supported(*f.native))v=mission_uses::display(v);
        const bool valid=!planetary(f)&&v>=f.low&&v<=f.high&&(f.type==HF_TYPE_F32||v==trunc(v))&&
            (!f.count||std::any_of(options.begin()+f.options,options.begin()+f.options+f.count,[&](auto& o){return o.value==v;}));
        bool unavailable=false;
        bool accepted=valid && applyValue(f,v,false,&unavailable);
        if(valid && !accepted && !unavailable){
            if(reported[cursor]!=message){
                reported[cursor]=message;outcome("Restore held: "+cursor+" - "+message);
                sessionCapture.record("restore",cursor,f.label,"held",v,false);
            }
            heldUntil[cursor]=now+15000;
            ++it;continue;
        }
        if(unavailable){if(sessionCapture.active()&&reported[cursor]!="record unavailable"){
            reported[cursor]="record unavailable";sessionCapture.record("restore",cursor,f.label,"unavailable",v,false);
        }++it;continue;}
        if(accepted && reported.count(cursor))outcome("Restore accepted: "+cursor);
        sessionCapture.record("restore",cursor,f.label,accepted?"accepted":"invalid",v,accepted);
        reported.erase(cursor);heldUntil.erase(cursor);it=remaining.erase(it);
    }
    memcpy(message,saved,sizeof saved);
}
