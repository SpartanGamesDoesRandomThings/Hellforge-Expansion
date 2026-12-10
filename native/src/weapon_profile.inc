// HFE-only weapon notes, deliberately separate from numeric field presets and game saves.
static weapon_workspace::Profile weaponDraft;
static std::string weaponProfileKey,weaponProfileName,weaponProfileGroup,weaponProfileNotice;
static int weaponProfileFocus=-1;
static bool weaponProfileDirty=false,weaponProfileReadable=false;
static fs::path weaponProfilePath(){return pref[0]?dataHome()/L"weapon-profiles-v1.json":fs::path{};}
static bool readWeaponProfiles(const fs::path& path,Json& doc){
    std::error_code ec;
    if(path.empty())return false;
    if(!fs::exists(path,ec)){
        if(ec)return false;
        doc=weapon_workspace::emptyDocument();return true;
    }
    std::string raw,why;
    return hfjson::ReadFile(path.wstring(),&raw)&&hfjson::Parse(raw,&doc,&why)&&weapon_workspace::validDocument(doc);
}
static bool saveWeaponProfile(bool reset){
    auto path=weaponProfilePath();if(path.empty())return false;
    std::error_code ec;fs::create_directories(path.parent_path(),ec);if(ec)return false;
    auto lockPath=path.wstring()+L".lock";
    HANDLE lock=CreateFileW(lockPath.c_str(),GENERIC_WRITE|DELETE,0,nullptr,OPEN_ALWAYS,
        FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,nullptr);
    if(lock==INVALID_HANDLE_VALUE)return false;
    Json doc;
    bool ok=readWeaponProfiles(path,doc)&&weapon_workspace::setProfile(doc,weaponProfileKey,weaponDraft,reset)
        &&hfjson::WriteAtomically(path.wstring(),hfjson::Write(doc));
    CloseHandle(lock);
    if(ok){if(reset)weaponDraft={};weaponProfileDirty=false;}
    return ok;
}
static bool openWeaponProfile(int pg){
    if(pg<0||pg>=(int)pageRoutes.size()||pageRoutes[pg].area!=1||
       !weapon_workspace::supportedTab(pageRoutes[pg].sub))return false;
    auto found=pageObjects.find(pg);
    weaponProfileKey=found==pageObjects.end()?"legacy/"+pageRoutes[pg].sub+"/"+pages[pg].name:found->second->id;
    weaponProfileName=pages[pg].name;weaponProfileGroup=pageRoutes[pg].group;
    Json doc;weaponProfileReadable=readWeaponProfiles(weaponProfilePath(),doc);
    weaponDraft=weaponProfileReadable?weapon_workspace::profileFor(doc,weaponProfileKey):weapon_workspace::Profile{};
    weaponProfileFocus=-1;weaponProfileDirty=false;
    weaponProfileNotice=weaponProfileReadable?"":"Profile file unavailable or invalid. Existing data is preserved.";
    return true;
}
static void drawWeaponProfile(const HfDraw* d,const HfInput* in,float x){
    const float width=d->width-2*x;
    d->text(x,112,weaponProfileName.c_str(),30,HF_FACE_TITLE,0,ACCENT);
    d->text(x,148,(weaponProfileGroup+"  |  HFE local profile").c_str(),20,0,0,PAPER);
    d->text(x,185,"Local title, description, tracking level and review status. Does not modify game XP or localization.",18,0,0,PAPER);
    d->text(x,213,"Weapon stat edits, attachments and combat status effects are on the normal weapon page.",18,0,0,PAPER);
    if(!weaponProfileReadable){
        helpText(d,x,260,width,weaponProfileNotice.c_str());return;
    }
    auto edit=[&](int id,float y,const char* label,std::string& value,size_t max){
        d->text(x,y-17,label,19,HF_FACE_TITLE,0,PAPER);
        bool active=weaponProfileFocus==id;auto before=value;
        textKeys(in,value,max,active);
        if(weaponProfileFocus==id&&!active)weaponProfileFocus=-1;
        if(before!=value)weaponProfileDirty=true;
        std::string display=value.empty()?"Click to enter":value;
        if(active)display+="|";
        if(namedButton(d,in,x,y,width,display.c_str(),active,"weapon/profile/input/"+std::to_string(id),"search"))
            weaponProfileFocus=id;
    };
    edit(0,268,"Custom title (HFE only)",weaponDraft.title,80);
    edit(1,358,"Custom description (HFE only)",weaponDraft.description,240);
    if(!weaponDraft.description.empty())helpText(d,x,410,width,weaponDraft.description.c_str());
    d->text(x,510,"Tracked weapon level (0 = untracked; manual, not game XP)",19,HF_FACE_TITLE,0,PAPER);
    if(namedButton(d,in,x,530,56,"-",weaponDraft.level>0?0:-1,"weapon/profile/level/down")&&weaponDraft.level>0){
        --weaponDraft.level;weaponProfileDirty=true;weaponProfileFocus=-1;
    }
    d->text(x+75,550,(weaponDraft.level?std::to_string(weaponDraft.level)+" / 25":"Untracked").c_str(),20,0,0,PAPER);
    if(namedButton(d,in,x+240,530,56,"+",weaponDraft.level<25?0:-1,"weapon/profile/level/up")&&weaponDraft.level<25){
        ++weaponDraft.level;weaponProfileDirty=true;weaponProfileFocus=-1;
    }
    d->text(x,612,"Review status (HFE only)",19,HF_FACE_TITLE,0,PAPER);
    const char* labels[]={"Unreviewed","Testing","Ready","Needs work"};
    float w=std::min(180.f,width/4-4);
    for(int i=0;i<4;++i)if(namedButton(d,in,x+i*(w+4),632,w,labels[i],weaponDraft.status==i,"weapon/profile/status/"+std::to_string(i))){
        weaponDraft.status=i;weaponProfileDirty=true;weaponProfileFocus=-1;
    }
    if(namedButton(d,in,x,730,180,weaponProfileDirty?"Save profile *":"Save profile",weaponProfileDirty?2:0,"weapon/profile/save")){
        weaponProfileFocus=-1;weaponProfileNotice=saveWeaponProfile(false)?"Local profile saved.":"Save failed; existing file preserved.";
    }
    // Reset is staged and only writes on Save, just like editing a title.
    if(namedButton(d,in,x+192,730,180,"Clear draft",0,"weapon/profile/clear")){
        weaponDraft={};weaponProfileDirty=true;weaponProfileFocus=-1;weaponProfileNotice="Draft cleared. Save to retain the cleared profile.";
    }
    d->text(x,802,"Back discards unsaved profile changes. Gameplay presets are unaffected.",18,0,0,PAPER);
    if(!weaponProfileNotice.empty())helpText(d,x,844,width,weaponProfileNotice.c_str());
}
