#pragma once
#include <string>
namespace icon_policy {
inline int itemKind(const std::string& id){
    if(id.rfind("weapons/",0)==0)return 0;
    if(id.rfind("throwables/",0)==0)return 1;
    return -1; // Never replace a stratagem with a weapon portrait.
}
inline const char* factionKey(const std::string& label){
    if(label=="Terminids"||label=="terminids")return "terminids";
    if(label=="Automatons"||label=="automatons")return "automatons";
    if(label=="Illuminate"||label=="illuminate")return "illuminate";
    if(label=="Super Earth"||label=="super_earth")return "super_earth";
    return nullptr;
}
}
