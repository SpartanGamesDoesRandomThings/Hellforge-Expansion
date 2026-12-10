#pragma once
#include "catalog.h"
#include <algorithm>
#include <cctype>
#include <set>
#include <string>
#include <vector>

namespace section_notes {
struct Note {
    std::set<std::string> shared, conditional;
    bool unmappedShared=false, statusSlots=false;
    std::string purpose;
};
inline bool recordPage(const catalog::Object& object){
    return object.category=="projectiles"||object.category=="explosions"||
           object.category=="statuses"||object.category=="damage";
}
inline void collect(Note& n,const catalog::Row& row,const catalog::Catalog& data,const std::string& pageName){
    auto add=[&](std::set<std::string>& names,const std::string& name){
        if(!name.empty()&&name!=pageName&&(!row.object||name!=row.object->name))names.insert(name);
    };
    for(const auto& name:row.also)add(n.shared,name);
    for(const auto& name:row.alsoIf)add(n.conditional,name);
    // A common name is not evidence of sharing: require a nonempty catalog link
    // and the same actual field address. A remapped private mod row stays private.
    if(!row.link.empty()){
        auto it=data.byLink.find(row.link);
        if(it!=data.byLink.end())for(const auto* sibling:it->second){
            if(!sibling||sibling==&row||!sibling->object||recordPage(*sibling->object))continue;
            if(row.component.empty()||sibling->component!=row.component||sibling->ref!=row.ref||
               sibling->offset!=row.offset||sibling->type!=row.type)continue;
            add(n.shared,sibling->object->name);
        }
    }
    n.unmappedShared=n.unmappedShared||row.shared;
    n.statusSlots=n.statusSlots||row.pick=="status"||(row.slot>0&&row.key.find("status")!=std::string::npos);
}
inline std::string purpose(const std::string& title,bool statusSlots){
    std::string s=title;
    for(auto& ch:s)ch=char(std::tolower(static_cast<unsigned char>(ch)));
    auto has=[&](const char* token){return s.find(token)!=std::string::npos;};
    if(statusSlots)return "Effects applied by attacks; numbered slots";
    if(has("status effects")||has("status effect"))return "Status effect settings and behavior";
    if(has("burning"))return "Burning damage and effect settings";
    if(has("gas"))return "Gas effect settings";
    if(has("programmable")||has("ammunition selection"))return "Selectable ammunition and weapon-function settings";
    if(has("underbarrel")&&has("ammunition"))return "Underbarrel ammunition settings";
    if(has("ammunition")&&!has("projectile")&&!has("damage")&&!has("explosion"))return "Ammunition and capacity settings";
    if(has("projectile")&&has("swap"))return "Projectile selection";
    if(has("explosion"))return "Explosion and area-effect settings";
    if(has("projectile"))return "Projectile flight and impact settings";
    if(has("penetration"))return "Armor penetration settings";
    if(has("damage"))return "Damage and impact settings";
    if(has("handling"))return "Weapon handling and firing behavior";
    if(has("reload"))return "Reload behavior";
    if(has("heat"))return "Heat and cooling behavior";
    if(has("stamina"))return "Stamina and recovery settings";
    if(has("movement"))return "Movement behavior";
    if(has("health"))return "Health settings";
    if(has("armor passive"))return "Armor passive settings";
    if(has("cooldown"))return "Availability and recharge settings";
    if(has("camera"))return "Camera and view settings";
    return {};
}
inline std::set<std::string> conditionalOnly(const Note& n){
    auto names=n.conditional;
    for(const auto& name:n.shared)names.erase(name);
    return names;
}
inline std::string join(const std::set<std::string>& names,size_t count){
    std::string out;size_t i=0;
    for(const auto& name:names){if(i++>=count)break;if(!out.empty())out+=", ";out+=name;}
    if(count<names.size()){if(!out.empty())out+=" ";out+="+"+std::to_string(names.size()-count);}
    return out;
}
inline void append(std::string& out,const std::string& value){
    if(value.empty())return;if(!out.empty())out+="  |  ";out+=value;
}
inline std::string detail(const Note& n){
    std::string out;const auto conditional=conditionalOnly(n);
    if(!n.shared.empty())append(out,"Catalog shared fields: "+join(n.shared,n.shared.size()));
    if(!conditional.empty())append(out,"If using the same ammunition: "+join(conditional,conditional.size()));
    if(n.shared.empty()&&n.unmappedShared)append(out,"Shared record; other consumers not mapped");
    append(out,n.purpose);return out;
}
// Keep whole names and an accurate remaining count in the available header width.
template<class Fits> inline std::string compact(const Note& n,Fits fits){
    std::string out;const auto conditional=conditionalOnly(n);
    auto add=[&](const std::string& part){
        auto candidate=out;append(candidate,part);
        if(fits(candidate)){out=std::move(candidate);return true;}return false;
    };
    auto names=[&](const char* prefix,const std::set<std::string>& values){
        if(values.empty())return;
        for(size_t count=std::min<size_t>(3,values.size());count>0;--count)
            if(add(std::string(prefix)+join(values,count)))return;
        add(std::string(prefix)+std::to_string(values.size())+" items");
    };
    // A short count for conditional users is preferable to losing that distinction.
    if(!n.shared.empty()&&!conditional.empty()){
        const std::string both="Shared fields: "+std::to_string(n.shared.size())+
            " | Same ammo: "+std::to_string(conditional.size());
        if(!add(both))names("Shared fields: ",n.shared);
    }else{
        names("Shared fields: ",n.shared);
        names("Same ammo: ",conditional);
    }
    if(n.shared.empty()&&n.unmappedShared)add("Shared record");
    add(n.purpose);
    if(out.empty()&&(!n.shared.empty()||n.unmappedShared))add("Shared");
    if(out.empty()&&!conditional.empty())add("Same ammo");
    return out;
}
} // namespace section_notes
