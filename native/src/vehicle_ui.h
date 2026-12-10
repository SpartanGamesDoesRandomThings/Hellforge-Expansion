#pragma once
#include <string>
#include <algorithm>
#include <cctype>

namespace vehicle_ui {
inline bool starts(const std::string& s,const std::string& prefix){return s.rfind(prefix,0)==0;}
inline std::string lower(std::string s){
    for(auto& c:s)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
inline std::string family(const std::string& name){
    const auto n=lower(name);
    if(starts(n,"exo-")||n.find("exosuit")!=std::string::npos||n.find("mech")!=std::string::npos)return "Mechs";
    if(n.find("frv")!=std::string::npos)return "FRVs";
    if(starts(n,"td-")||n.find("tank")!=std::string::npos)return "Tanks";
    return "Other vehicles";
}
inline int familyRank(const std::string& group){
    return group=="Mechs"?0:group=="Tanks"?1:group=="FRVs"?2:3;
}
inline const char* badge(const std::string& group){
    return group=="Mechs"?"MX":group=="Tanks"?"TK":group=="FRVs"?"FR":"VH";
}
inline std::string zoneFamily(const std::string& part){
    const auto n=lower(part);
    if(n.find("wheel")!=std::string::npos||n.find("track")!=std::string::npos||n.find("leg")!=std::string::npos||n=="hips")return "Mobility";
    if(n.find("light")!=std::string::npos||n.find("mirror")!=std::string::npos||n=="radar"||n=="antenna")return "External systems";
    if(n.find("door")!=std::string::npos||n.find("hatch")!=std::string::npos||n.find("cockpit")!=std::string::npos)return "Cabin and access";
    return "Hull and panels";
}
// Presentation only: never change the row's preset identity or live record address.
inline std::string section(const std::string& raw,const std::string& key,const std::string& component){
    if(key=="stratagem.rearm_pool"||key=="extended.StratagemDefinition.linked_type")return "Loadout companions";
    if(starts(raw,"Hellpod / Call-in"))return "Call-in";
    if(raw=="Mounted Weapons")return "Mount selection";
    if(starts(raw,"Damage Zones / "))return "Armor zones / "+zoneFamily(raw.substr(15));
    if(raw=="Health & Armor"){
        if(component=="VehicleMotionComponentData"||component=="RotationComponentData")return "Mobility and handling";
        return "Health & Armor";
    }
    if(starts(raw,"Weapon · ")||starts(raw,"Shield · ")){
        const auto split=raw.find(" / ");
        if(split==std::string::npos)return raw;
        auto mount=raw.substr(0,split);
        if(mount=="Weapon · Left gun")mount="Left arm";
        else if(mount=="Weapon · Right gun")mount="Right arm";
        else if(mount=="Shield · Left gun")mount="Shield arm";
        else if(starts(mount,"Weapon · "))mount=mount.substr(std::string("Weapon · ").size());
        auto detail=raw.substr(split+3);
        if(key=="function_ammo.projectile"||detail=="Swap · Programmable ammo")detail="Factory alternate";
        else if(detail=="Swap")detail="Factory ammunition";
        else if(detail=="Damage zones")detail="Armor zones";
        else if(detail=="Flight")detail="Projectile flight";
        return mount+" / "+detail;
    }
    return raw;
}
inline int sectionRank(const std::string& name){
    if(name=="Call-in")return 0;
    if(name=="Loadout companions")return 1;
    if(name=="Health & Armor")return 2;
    if(name=="Mobility and handling")return 3;
    if(name=="Mount selection")return 4;
    if(starts(name,"Armor zones / "))return 6;
    return 5;
}
}
