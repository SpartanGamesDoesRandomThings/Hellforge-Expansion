// Content metadata is optional and read-only. Registration, record mapping and write permissions remain SDK-owned.
#include "mod_metadata.h"
static std::map<std::string,hfjson::Value> modMetadataCache;
static std::string safeRegisteredText(const char* value,size_t max){
    return value?hfe::boundedText(value,max):std::string();
}
static bool localRegularFile(const std::filesystem::path& p,uintmax_t max){
    std::error_code ec;auto status=std::filesystem::symlink_status(p,ec);
    if(ec||!std::filesystem::is_regular_file(status))return false;
    auto size=std::filesystem::file_size(p,ec);return !ec&&size<=max;
}
static void attachModMetadata(Object& o,const HfContent& c){
    o.modOwner=safeRegisteredText(c.mod,256);
    o.modIconResource=safeRegisteredText(c.icon,256);
    o.detail=o.modOwner.empty()?"Registered mod content":"Added by "+o.modOwner;
    if(o.modOwner.empty()||!c.folder||!*c.folder||!c.name)return;
    auto root=std::filesystem::path(hfjson::Wide(c.folder));
    auto found=modMetadataCache.find(o.modOwner);
    if(found==modMetadataCache.end()){
        hfjson::Value doc;std::string raw,why;
        auto file=root/L"hfe-content.json";
        if(localRegularFile(file,1024*1024)&&hfjson::ReadFile(file.wstring(),&raw)&&!hfjson::Parse(raw,&doc,&why))doc={};
        found=modMetadataCache.emplace(o.modOwner,std::move(doc)).first;
    }
    hfe::ModMetadata metadata;
    if(!hfe::readModMetadata(found->second,o.modOwner,api->build_id(),c.name,metadata))return;
    o.modDescription=metadata.description;
    if(!metadata.icon.empty()){
        auto icon=root/hfjson::Wide(metadata.icon);
        std::string pixels;
        if(localRegularFile(icon,48*48*4)&&hfjson::ReadFile(icon.wstring(),&pixels)&&pixels.size()==48*48*4)
            o.modIconPixels=std::move(pixels);
    }
    for(auto* row:o.rows){
        auto def=metadata.defaults.find(row->key);
        // Only mapped private scalar rows; never import addresses, keys for other mods, or shared donor values.
        if(def==metadata.defaults.end()||!row->Live()||row->Stat()||!row->choice.empty()||row->type==HF_TYPE_U64||row->shared||row->hasBase)continue;
        if(!hfe::validModDefault(def->second,true,row->Whole(),row->hasMin,row->min,row->hasMax,row->max))continue;
        if(row->type==HF_TYPE_F32&&(!std::isfinite(static_cast<float>(def->second))))continue;
        if(row->type==HF_TYPE_U8&&(def->second<0||def->second>255))continue;
        if(row->type==HF_TYPE_U16&&(def->second<0||def->second>65535))continue;
        if(row->type==HF_TYPE_U32&&(def->second<0||def->second>4294967295.))continue;
        if(row->type==HF_TYPE_I32&&(def->second<-2147483648.||def->second>2147483647.))continue;
        row->hasModDefault=true;row->modDefault=def->second;
    }
}
// Snapshot the loader's active mod list and registered content as copied strings, not borrowed SDK pointers.
struct ModInventoryEntry {std::string mod,title,identity,kind,status;};
static std::vector<ModInventoryEntry> modInventory;
static const char* registeredKind(uint32_t kind){
    switch(kind){
        case HF_KIND_ITEM:return "Weapon";
        case HF_KIND_STRATAGEM:return "Stratagem";
        case HF_KIND_ENTITY:return "Entity";
        case HF_KIND_PROJECTILE:return "Projectile";
        case HF_KIND_DAMAGE:return "Damage";
        case HF_KIND_EXPLOSION:return "Explosion";
        case HF_KIND_WEAPON_BEAM:return "Beam";
        case HF_KIND_ARC:return "Arc";
        default:return "Other registered content";
    }
}
static void refreshModInventory(){
    modInventory.clear();
    if(api->size>=offsetof(HfApi,mods)+sizeof(api->mods)&&api->mods){
        for(uint32_t i=0;i<4096;++i){
            HfModInfo m{};m.size=sizeof m;if(!api->mods(owner,i,&m))break;
            auto id=safeRegisteredText(m.id,256);if(id.empty())continue;
            auto name=safeRegisteredText(m.name,256);
            modInventory.push_back({id,name.empty()?id:name,id,"Mod / SDK index "+std::to_string(i),m.loaded?"Loaded":"Not loaded"});
        }
    }
    std::map<std::string,const Object*> mapped;
    for(const auto& o:nativeCatalog.objects)if(o->id.rfind("mod/",0)==0)mapped.emplace(o->id.substr(4),o.get());
    for(const auto& c:AllContent(api)){
        auto name=safeRegisteredText(c.name,256);if(name.empty())continue;
        auto title=safeRegisteredText(c.title,256);auto mod=safeRegisteredText(c.mod,256);
        auto hit=mapped.find(name);
        modInventory.push_back({mod,hit!=mapped.end()?hit->second->name:title.empty()?name:title,name,registeredKind(c.kind),
            hit!=mapped.end()?"Mapped tuner page":"Registered / no mapped page"});
    }
}
