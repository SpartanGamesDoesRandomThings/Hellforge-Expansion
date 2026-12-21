// External transfer is separate from active gameplay and from the normal preset staging queue.
#include "shodan_transfer_catalog.h"
static bool transferOpen=false;
enum class TransferView { Presets, Slots, Individual, Enemies };
static TransferView transferView=TransferView::Presets;
static int transferTop=0;
static std::string transferSelected;
static Json externalTransfers;
static std::set<std::string> importedTransfers;
static std::vector<std::string> transferIds;
static std::map<uint64_t,std::set<std::string>> transferWeaponNames;
static std::string transferPreviewId,transferPreviewSummary;
static int previewMapped=0,previewUnmapped=0,previewPreferences=0;
static void closeExternalTransfers(){
    transferView=TransferView::Presets;transferOpen=false;transferTop=0;transferSelected.clear();transferPreviewId.clear();
    externalTransfers=Json{};importedTransfers.clear();transferIds.clear();transferWeaponNames.clear();
}
static fs::path transferLocalAppData(){
    using Folder=HRESULT(WINAPI*)(const GUID&,DWORD,HANDLE,wchar_t**);
    using Free=void(WINAPI*)(void*);
    static HMODULE shell=LoadLibraryExW(L"shell32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    static HMODULE ole=LoadLibraryExW(L"ole32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    static auto get=shell?reinterpret_cast<Folder>(GetProcAddress(shell,"SHGetKnownFolderPath")):nullptr;
    static auto release=ole?reinterpret_cast<Free>(GetProcAddress(ole,"CoTaskMemFree")):nullptr;
    constexpr GUID local={0xf1b32785,0x6fba,0x4fcf,{0x9d,0x55,0x7b,0x8e,0x7f,0x15,0x70,0x91}};
    wchar_t* raw=nullptr;if(!get||!release||FAILED(get(local,0,nullptr,&raw))||!raw)return {};
    fs::path out(raw);release(raw);return out;
}
static Json externalSnapshot(const shodan_transfer::Candidate& c){
    Json out;out.kind=Json::Object;
    out.At("kind")=Json::MakeString(c.kind);
    out.At("name")=Json::MakeString(c.name);out.At("description")=Json::MakeString(c.description);
    out.At("body")=Json::MakeString(c.body);out.At("source")=Json::MakeString(c.source);
    return out;
}
static bool weaponTarget(const Row& r);
static bool weaponAnchor(const Row& r);
static std::string externalDisplayName(const Json& item);
static void scanExternalTransfers(){
    // Scan is read-only; do not persist unselected or cancelled candidates.
    auto previous=transferSelected;transferTop=0;transferSelected.clear();transferPreviewId.clear();
    transferIds.clear();importedTransfers.clear();transferWeaponNames.clear();
    externalTransfers=Json{};externalTransfers.kind=Json::Object;
    scanFiles();
    for(const auto& path:presetFiles){
        if(path.parent_path()!=presetHome())continue;
        Json root;if(!readDoc(path,root)||!standard(root))continue;
        auto meta=root.Find("shodanTransfer",Json::Object);if(!meta)continue;
        auto id=meta->GetString("id");if(id.size()==16)importedTransfers.insert(id);
    }
    for(const auto& r:nativeCatalog.rows)if(weaponTarget(r)&&weaponAnchor(r))
        transferWeaponNames[r.ref].insert(r.target);
    auto& items=externalTransfers;
    std::set<fs::path> roots;
    for(auto home:{legacyHome(),transferLocalAppData()}){
        if(home.empty()||!home.is_absolute())continue;
        roots.insert(home/L"SHODAN"/L"StatEditor");
        roots.insert(home/L"CowboyBingus"/L"Helldivers2"/L"StatEditor");
    }
    auto add=[&](const shodan_transfer::Candidate& c){
        auto id=shodan_transfer::fingerprint(c);
        if(!items.Find(id))items.At(id)=externalSnapshot(c);
    };
    for(const auto& dir:roots){
        const std::string source=dir.parent_path().filename()==L"SHODAN"?"Shodan Offline":"Shodan Live";
        auto read=[&](const std::string& file,std::string& raw){
            auto path=dir/hfjson::Wide(file);std::error_code err;
            auto size=fs::file_size(path,err);
            return !err&&size<=4*1024*1024&&hfjson::ReadFile(path.wstring(),&raw)&&raw.size()<=4*1024*1024;
        };
        std::string raw;shodan_transfer::Candidate c;
        if(transferView==TransferView::Slots||transferView==TransferView::Individual){
            if(read("weapon_presets.txt",raw)){
                for(const auto& w:shodan_transfer::weaponSlots(raw,source+" / weapon_presets.txt",transferView==TransferView::Individual))add(w);
            }
            continue;
        }
        if(transferView==TransferView::Presets&&read("config.txt",raw)&&shodan_transfer::full(raw,"config",source+" current config",source+" / config.txt",c)){
            // Same actual config in both editors: source label is metadata, not its identity.
            c.name="Shodan current config";add(c);
        }
        const bool enemy=transferView==TransferView::Enemies;
        for(int n=1;n<=50;n++){
            char file[48];snprintf(file,sizeof file,"%s%02d.txt",enemy?"enemy_preset_":"preset_",n);
            if(read(file,raw)&&shodan_transfer::full(raw,enemy?"enemy":"full","Shodan preset "+std::to_string(n),source+" / "+file,c))add(c);
        }
    }
    for(const auto& e:items.members)transferIds.push_back(e.first);
    std::sort(transferIds.begin(),transferIds.end(),[&](const std::string& a,const std::string& b){
        const auto& lhs=*items.Find(a);const auto& rhs=*items.Find(b);
        auto an=externalDisplayName(lhs),bn=externalDisplayName(rhs);
        return an==bn?a<b:an<bn;
    });
    if(items.Find(previous)){
        transferSelected=previous;
        auto i=std::find(transferIds.begin(),transferIds.end(),previous);
        transferTop=limit((int)(i-transferIds.begin())-3,(int)transferIds.size()-7);
    }
    snprintf(message,sizeof message,"Found %zu external Shodan presets and configurations.",transferIds.size());
}
static std::string externalSafeName(std::string name){
    for(char& c:name)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c==' '||c=='-'||c=='_'))c='_';
    name=shodan_transfer::trim(name.substr(0,56));
    if(!validPresetName(name))name="Shodan imported preset";
    return name;
}
// Match the entity hash to a unique native target, not a translated or user-edited label.
static bool weaponTarget(const Row& r){
    if(!r.object)return false;
    const auto& c=r.object->category;
    return c=="primary"||c=="secondary"||c=="support";
}
static bool weaponAnchor(const Row& r){
    const auto& c=r.component;
    return c=="BeamWeaponComponentData"||c=="ArcWeaponComponentData"||c=="WeaponChargeComponentData"||
        shodan_weapon_options::grip(r)||c=="ProjectileWeaponComponentData"||c=="WeaponRoundsComponentData"||c=="WeaponMagazineComponentData"||
        c=="WeaponReloadComponentData"||c=="WeaponHeatComponentData";
}
static std::string externalDisplayName(const Json& item){
    auto name=item.GetString("name");
    if(item.GetString("kind")!="weapon"||name.size()<29)return name;
    uint64_t hash=0;
    if(!shodan_transfer::hashValue(name.substr(7,16),hash))return name;
    auto names=transferWeaponNames.find(hash);
    if(names!=transferWeaponNames.end()&&names->second.size()==1)return "Shodan "+*names->second.begin()+name.substr(23);
    return name;
}
struct TransferConversion {Json values;int mapped=0,unmapped=0,preferences=0;std::map<std::string,int> statGroups;std::set<std::string> affected;};
static TransferConversion convertExternal(const Json& item){
    TransferConversion result;result.values.kind=Json::Object;
    // Index the exact category/target that owns each weapon entity. This distinguishes e.g. an underbarrel from its rifle.
    using Target=std::pair<std::string,std::string>;
    std::map<uint64_t,std::set<Target>> targets;
    for(const auto& r:nativeCatalog.rows)if(weaponTarget(r)&&weaponAnchor(r))targets[r.ref].insert({r.category,r.target});
    struct Match {std::string identity;double value;int count;bool conflict;std::string group,target;};
    std::map<std::string,Match> matched;
    std::istringstream ss(item.GetString("body"));std::string line;
    while(std::getline(ss,line)){
        if(line.empty())continue;
        if(item.GetString("kind")=="config"&&shodan_transfer::configPreference(line)){++result.preferences;continue;}
        shodan_transfer::Value v;
        if(!shodan_transfer::parseValue(line,v)){++result.unmapped;continue;}
        auto rule=shodan_transfer::savedRule(v.stat);auto t=targets.find(v.hash);
        if(!rule||t==targets.end()||t->second.size()!=1){++result.unmapped;continue;}
        const auto& target=*t->second.begin();
        auto r=shodan_transfer::resolve(nativeCatalog,target.first,target.second,*rule,v);
        if(!r){++result.unmapped;continue;}
        auto id="F8|"+r->category+"|"+r->target+"|"+r->key;
        auto f=lookup.find(id);
        if(f==lookup.end()||!validStageField(f->second,v.number)){++result.unmapped;continue;}
        // Multiple preset entries can name a shared record. Conflicting values are never silently chosen.
        auto address=r->component+"|"+std::to_string(r->ref)+"|"+std::to_string(r->offset);
        auto it=matched.find(address);
        std::string group=v.stat.rfind("blast_arc_",0)==0?"Impact arc":
            v.stat.rfind("blast_",0)==0?"Impact explosion":
            v.stat.rfind("expiry_",0)==0?"Expiry explosion":
            r->component=="DamageInfo"?"Damage / armor penetration":
            r->component=="WeaponChargeComponentData"?"Charge":
            r->component=="BeamWeaponComponentData"||r->component=="BeamSettings"?"Beam":
            r->component=="ArcWeaponComponentData"||r->component=="ArcSettings"?"Arc":
            r->component=="ProjectileSettings"?"Projectile":
            r->component=="ProjectileWeaponComponentData"?"Fire rate":
            r->component=="WeaponHeatComponentData"?"Heat / heatsinks":
            r->component=="WeaponDataComponentData"||r->component=="EquipmentComponentData"?"Handling":
            r->component=="SensorEyeComponentData"?"Target lock":
            r->component=="WeaponWindUpComponentData"?"Wind-up":
            r->component=="WeaponReloadComponentData"?"Reload":"Ammunition";
        if(it==matched.end())matched.emplace(address,Match{id,v.number,1,false,group,r->target});
        else{++it->second.count;if(it->second.value!=v.number)it->second.conflict=true;}
    }
    for(const auto& e:matched){
        const auto& m=e.second;if(m.conflict){result.unmapped+=m.count;continue;}
        result.values.At(m.identity)=Json::MakeNumber(m.value,false);result.mapped+=m.count;
        result.statGroups[m.group]+=m.count;result.affected.insert(m.target);
    }
    return result;
}
// Replay the archived source against the current catalog. Only add newly
// recognized keys. Previously mapped keys may have been edited or reset.
static void refreshConversion(Json& root){
    auto meta=root.Find("shodanTransfer",Json::Object);
    if(!meta||!meta->Find("body",Json::String)||!root.Find("hellforgeExpansion",Json::Object))return;
    auto conversion=convertExternal(*meta);
    preset_share::addNewMappings(root,conversion.values,[&](const std::string& id){
        auto field=lookup.find(id);
        if(field==lookup.end())return true;
        auto row=fields[field->second].native;
        if(row)for(const auto& f:root.Find("fields")->items)
            if(std::find(row->hd2r.begin(),row->hd2r.end(),f.GetString("key"))!=row->hd2r.end())return true;
        return false;
    });
}
static bool finishExternal(const std::string& id){
    auto item=externalTransfers.Find(id,Json::Object);
    if(!item||importedTransfers.count(id))return false;
    scanFiles();
    if(presetScanFailed||presetMigrationFailed){strcpy(message,"Preset library unavailable. Transfer cancelled.");return false;}
    for(const auto& path:presetFiles)if(path.parent_path()==presetHome()){
        Json existing;if(!readDoc(path,existing)||!standard(existing))continue;
        auto meta=existing.Find("shodanTransfer",Json::Object);
        if(meta&&meta->GetString("id")==id){importedTransfers.insert(id);strcpy(message,"This preset is already in HFE.");return false;}
    }
    fs::path dest;
    auto converted=convertExternal(*item);int mapped=converted.mapped,unmapped=converted.unmapped;
    {
        // Unsupported data stays in the imported native preset's metadata, including original name and description.
        Json root;root.kind=Json::Object;root.At("format")=Json::MakeString("hd2r-editor-preset");
        root.At("version")=Json::MakeNumber(1,true);root.At("fields").kind=Json::Array;
        root.At("hellforgeExpansion")=converted.values;
        root.At("shodanTransfer")=*item;auto& meta=root.At("shodanTransfer");
        meta.At("mappedKeys").kind=Json::Object;
        for(const auto& entry:converted.values.members)meta.At("mappedKeys").At(entry.first)=Json::MakeBool(true);
        meta.At("id")=Json::MakeString(id);meta.At("mapped")=Json::MakeNumber(mapped,true);
        meta.At("unmapped")=Json::MakeNumber(unmapped,true);meta.At("preferences")=Json::MakeNumber(converted.preferences,true);
        auto base=externalSafeName(externalDisplayName(*item));
        root.At("description")=Json::MakeString("Imported from "+item->GetString("source")+"; "+std::to_string(mapped)+" mapped, "+
            std::to_string(unmapped)+" unsupported. "+item->GetString("description"));
        std::error_code ec;fs::create_directories(presetHome(),ec);
        if(presetFolderError(ec))return false;
        std::string name;
        for(int n=1;n<=10000;n++){
            name=n==1?base:base+" "+std::to_string(n);
            dest=presetHome()/(hfjson::Wide(name)+L".hd2rpreset.json");
            ec.clear();bool exists=fs::exists(dest,ec);
            if(ec){strcpy(message,"Could not check preset name. Source untouched.");return false;}
            if(!exists)break;
            dest.clear();
        }
        if(dest.empty()){strcpy(message,"No available preset name. Source untouched.");return false;}
        root.At("name")=Json::MakeString(name);
        auto tmp=dest;tmp+=L"."+std::to_wstring(GetCurrentProcessId())+L".transfer.tmp";
        if(!hfjson::WriteAtomically(tmp.wstring(),hfjson::Write(root))||
           !MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_WRITE_THROUGH)){
            fs::remove(tmp,ec);strcpy(message,"Transfer could not be saved. Original untouched.");return false;
        }
        Json verify;if(!readDoc(dest,verify)||!standard(verify)){
            strcpy(message,"Could not verify transferred preset. Original untouched.");return false;
        }
    }
    scanFiles();selectPreset(dest);
    closeExternalTransfers();
    snprintf(message,sizeof message,"Transferred: %d mapped, %d unsupported preserved. Not activated.",mapped,unmapped);
    return true;
}
static std::string externalKind(const Json& item){
    auto kind=item.GetString("kind");
    return kind=="slot"?"Combined slot":kind=="config"?"Current configuration":kind=="weapon"?"Weapon preset":kind=="enemy"?"Enemy difficulty":"Full preset";
}
static std::string fitExternalText(const HfDraw* d,std::string text,float width){
    if(d->text_width(text.c_str(),18,0)<=width)return text;
    while(!text.empty()&&d->text_width((text+"...").c_str(),18,0)>width){
        size_t n=text.size()-1;while(n>0&&((unsigned char)text[n]&0xc0)==0x80)--n;text.resize(n);
    }
    return text+"...";
}
static bool showDownloads=false,downloadsReadable=false;
static std::vector<fs::path> downloadPresets;
static void openDownloads(){
    transferOpen=showDownloads=true;typingName=typingDescription=false;transferTop=0;
    downloadPresets.clear();
    downloadsReadable=preset_library::scan(downloadsFolder(),downloadPresets);
}
static void externalTransferPanel(const HfDraw* d,const HfInput* in,float x){
    for(unsigned i=0;i<in->key_count;i++)if(in->keys[i]==VK_ESCAPE){closeExternalTransfers();return;}
    if(button(d,in,x,150,220,"SHODAN (non-HFE)",!showDownloads)){showDownloads=false;transferView=TransferView::Presets;scanExternalTransfers();return;}
    if(button(d,in,x+230,150,220,"Downloads",showDownloads)){openDownloads();return;}
    if(button(d,in,x+460,150,215,"Paste HFE code",0)){closeExternalTransfers();importNamedCode();return;}
    if(button(d,in,x+690,150,170,"Refresh scan",0)){if(showDownloads)openDownloads();else scanExternalTransfers();return;}
    if(button(d,in,x+870,150,180,"Back to presets",0)){closeExternalTransfers();return;}
    if(showDownloads){
        d->text(x,220,!downloadsReadable?"Cannot read Downloads.":downloadPresets.empty()?"No .hd2rpreset.json files in Downloads.":"Choose a file to import a copy. Stage and Apply separately. Scroll for more.",17,0,0,PAPER);
        if(in->wheel)transferTop=limit(transferTop+(in->wheel>0?-3:3),(int)downloadPresets.size()-11);
        for(int j=0;j<11&&j+transferTop<(int)downloadPresets.size();++j){
            auto file=downloadPresets[j+transferTop];
            auto label=fitExternalText(d,filename(file),970);
            if(button(d,in,x,250+j*51,1010,label.c_str(),0,"preset/import/"+filename(file))){
                closeExternalTransfers();copyPreset(false,file);return;
            }
        }
        return;
    }
    auto changeView=[&](TransferView view){
        transferView=view;scanExternalTransfers();
    };
    if(button(d,in,x+870,331,205,"Full presets",transferView==TransferView::Presets)){changeView(TransferView::Presets);return;}
    if(button(d,in,x+870,381,205,"Combined slots",transferView==TransferView::Slots)){changeView(TransferView::Slots);return;}
    if(button(d,in,x+870,431,205,"Single weapons",transferView==TransferView::Individual)){changeView(TransferView::Individual);return;}
    if(button(d,in,x+870,481,205,"Enemy presets",transferView==TransferView::Enemies)){changeView(TransferView::Enemies);return;}
    const char* heading=transferView==TransferView::Enemies?"SHODAN enemy files (usage unknown)":transferView==TransferView::Presets?"SHODAN presets and configs":transferView==TransferView::Slots?"All weapons grouped by slot number":"Individual weapon slots";
    d->text(x,210,(std::string(heading)+" ("+std::to_string(transferIds.size())+")").c_str(),17,0,0,PAPER);
    if(transferIds.empty()){
        d->text(x,260,"No entries in this view. Check the other lists on the right.",19,0,0,PAPER);
        d->text(x,293,"Refresh after restoring or adding the original files.",17,0,0,PAPER);return;
    }
    constexpr int visible=7;
    if(in->wheel)transferTop=limit(transferTop+(in->wheel>0?-3:3),(int)transferIds.size()-visible);
    if(button(d,in,x+870,218,180,"Previous page",transferTop==0?-1:0))transferTop=limit(transferTop-visible,(int)transferIds.size()-visible);
    if(button(d,in,x+870,268,180,"Next page",transferTop+visible>=(int)transferIds.size()?-1:0))transferTop=limit(transferTop+visible,(int)transferIds.size()-visible);
    for(int j=0;j<visible&&j+transferTop<(int)transferIds.size();j++){
        const auto& id=transferIds[j+transferTop];const auto& item=*externalTransfers.Find(id);
        auto name=fitExternalText(d,"[Non-HFE] "+externalDisplayName(item),520);
        if(button(d,in,x,228+48*j,550,name.c_str(),id==transferSelected)){transferSelected=id;}
        auto type=externalKind(item);
        if(importedTransfers.count(id))type+=" / Imported";
        d->text(x+570,252+48*j,fitExternalText(d,type,285).c_str(),17,0,0,importedTransfers.count(id)?ACCENT:PAPER);
    }
    d->text(x,590,("Showing "+std::to_string(transferTop+1)+"-"+std::to_string(std::min(transferTop+visible,(int)transferIds.size()))+" of "+std::to_string(transferIds.size())).c_str(),16,0,0,PAPER);
    d->text(x,624,"SELECTED PRESET DETAILS",20,HF_FACE_TITLE,0,ACCENT);
    const auto* item=externalTransfers.Find(transferSelected,Json::Object);
    if(!item){
        d->text(x,659,"Select an external preset above to preview its description and compatibility.",17,0,0,PAPER);return;
    }
    if(transferPreviewId!=transferSelected){
        auto conversion=convertExternal(*item);
        previewMapped=conversion.mapped;previewUnmapped=conversion.unmapped;previewPreferences=conversion.preferences;
        transferPreviewSummary="Changes: ";
        for(const auto& e:conversion.statGroups){
            if(transferPreviewSummary!="Changes: ")transferPreviewSummary+=", ";
            transferPreviewSummary+=e.first+" ("+std::to_string(e.second)+")";
        }
        if(conversion.statGroups.empty())transferPreviewSummary+="No mapped gameplay settings";
        else transferPreviewSummary+="; "+std::to_string(conversion.affected.size())+" mapped target(s).";
        transferPreviewId=transferSelected;
    }
    d->text(x,654,fitExternalText(d,item->GetString("source")+" | "+externalDisplayName(*item),1000).c_str(),18,0,0,PAPER);
    auto desc=item->GetString("description");
    if(desc.empty())desc="No description saved in Shodan. See detected changes below.";
    // Limit rendered text without modifying the source description stored in the imported copy.
    helpText(d,x,680,1040,desc.c_str());
    helpText(d,x,751,1040,transferPreviewSummary.c_str());
    d->text(x,805,(std::to_string(previewMapped)+" mapped / "+std::to_string(previewUnmapped)+" unsupported / "+std::to_string(previewPreferences)+" preferences").c_str(),17,0,0,PAPER);
    if(!previewMapped)d->text(x,829,"No compatible values yet: this transfer is archive-only.",16,0,0,ACCENT);
    bool imported=importedTransfers.count(transferSelected)!=0;
    if(button(d,in,x,858,250,imported?"Already imported":"Convert to HFE preset",imported?-1:0)){
        auto id=transferSelected;finishExternal(id);return;
    }
    if(button(d,in,x+260,858,160,"Cancel",0)){closeExternalTransfers();return;}
    d->text(x,919,"Copies only. Original Shodan files stay on your computer. Nothing is activated.",16,0,0,PAPER);
}
