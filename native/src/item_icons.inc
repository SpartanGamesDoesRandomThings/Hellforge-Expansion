// Presentation only: exact item and faction names; no gameplay or catalog writes.
#include "icon_policy.h"
static const char* factionEmblemKey(const std::string& label){
    return icon_policy::factionKey(label);
}
static bool drawFactionEmblem(const HfDraw* d,const std::string& label,float x,float y){
    const char* key=factionEmblemKey(label);
    return key && picture(d,7,key,x,y,HF_RGBA(255,255,255,255));
}
template<class Item>
static bool drawLegacyItemIcon(const HfDraw* d,const Item& o,float x,float y){
    const int kind=icon_policy::itemKind(o.id);
    if(kind<0)return false;
    const auto found=artRecords.find(o.id);
    const std::string name=found!=artRecords.end() && found->second.item.kind==kind
        ? found->second.item.name : o.name;
    const auto white=HF_RGBA(255,255,255,255);
    if(picture(d,kind,name,x,y,white))return true;
    if(picture(d,11,name,x,y,white))return true;
    return name!=o.name && (picture(d,kind,o.name,x,y,white)||picture(d,11,o.name,x,y,white));
}
