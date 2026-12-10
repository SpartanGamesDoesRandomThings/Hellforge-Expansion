#pragma once
// Presentation and local profile data only. Never changes SDK field identity or game progression.
#include "json.h"
#include "catalog.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace weapon_workspace {
inline bool supported(const std::string& category) {
    return category=="primary" || category=="secondary" || category=="throwables";
}
inline bool supportedTab(const std::string& tab) {
    return tab=="Primary" || tab=="Secondary" || tab=="Throwables";
}
inline bool begins(const std::string& s,const std::string& prefix) {
    return s.compare(0,prefix.size(),prefix)==0;
}
// Channel ownership is presentation metadata; do not change the field key, record, or reset identity.
inline bool weaponCategory(const std::string& category) {
    return category=="primary" || category=="secondary" || category=="support" || category=="special";
}
inline bool underbarrelTarget(const std::string& target) {
    const std::string suffix=" / underbarrel";
    return target.size()>=suffix.size() && target.compare(target.size()-suffix.size(),suffix.size(),suffix)==0;
}
inline constexpr const char* mainSelection="Ammunition / Main selection";
inline constexpr const char* underbarrelSelection="Ammunition / Underbarrel selection";
inline const char* selectionSection(bool underbarrel) {
    return underbarrel?underbarrelSelection:mainSelection;
}
inline bool selectionReference(const std::string& key) {
    const std::string suffix=".projectile";
    return key=="attack.primary.projectile" || key=="attack.feed_primary.projectile" ||
        key=="function_ammo.projectile" ||
        ((begins(key,"ammunition.") || begins(key,"function_missile.")) &&
         key.size()>=suffix.size() && key.compare(key.size()-suffix.size(),suffix.size(),suffix)==0);
}
// Reload-menu side assignments are retired; projectile selection is independent.
inline bool retiredFunctionAlignment(const std::string& key) {
    return key=="extended.WeaponDataComponentData.weapon_function_left" ||
        key=="extended.WeaponDataComponentData.weapon_function_right" ||
        key=="extended.ammo.extendSide";
}
inline bool retiredFunctionAlignment(const std::string& key,const std::string& component,unsigned offset) {
    return retiredFunctionAlignment(key) ||
        (component=="WeaponDataComponentData" && (offset==184 || offset==188));
}
inline bool selectionControl(const std::string& key) {
    if(retiredFunctionAlignment(key))return false;
    return selectionReference(key) || (begins(key,"extended.ammo.") && key!="extended.ammo.supply") ||
        key.find("weapon_function")!=std::string::npos;
}
inline bool factoryAlternate(const catalog::Object& o) {
    if(o.mappedFunctionRound)return true;
    for(const auto* row:o.rows)
        if(begins(row->key,"projectile.programmable.") || begins(row->key,"damage.programmable.") ||
           begins(row->key,"projectile.alternate.") || begins(row->key,"damage.alternate.") ||
           begins(row->key,"function_missile.") || row->key=="ammunition.stun_alternate.projectile")return true;
    return false;
}
inline bool alternateKey(const std::string& key) {
    return key=="function_ammo.projectile" || key.find("alternate")!=std::string::npos ||
        key.find(".programmable.")!=std::string::npos || begins(key,"function_missile.");
}
inline std::string roundFamily(const catalog::Object& o,bool alternate) {
    if(o.name=="AC-8 Autocannon")return alternate?"Flak":"APHET";
    if(o.name=="GR-8 Recoilless Rifle")return alternate?"High explosive":"HEAT";
    if(o.name=="SG-20 Halt")return alternate?"Stun":"Flechette";
    return alternate?"Factory alternate":"Factory ammunition";
}
inline std::string ammoSection(const catalog::Object& o,bool underbarrel,bool alternate=false) {
    if(underbarrel)return "Ammunition / Underbarrel";
    if(alternate)return "Ammunition / "+roundFamily(o,true);
    // Capacity, reload and supplies mapped to one common record must not be duplicated per round.
    return factoryAlternate(o)?"Ammunition / Shared feed":"Ammunition / Main weapon";
}
inline std::string handlingSection(bool underbarrel) {
    return underbarrel?"Handling / Underbarrel":"Handling / Main weapon";
}
inline std::string nativeChannelSection(const catalog::Row& row,const std::string& raw) {
    if(!row.object || !weaponCategory(row.object->category) || begins(row.key,"attachment."))return {};
    const auto& o=*row.object;
    const bool under=underbarrelTarget(row.target);
    // Keep native selection references beside the optional selection controls. Flight,
    // damage, heat/charge, magazine patterns and attachment stats retain their own sections.
    if(selectionReference(row.key) && !begins(raw,"Ammunition types"))
        return selectionSection(under);
    if(begins(raw,"Handling / Fire") || raw=="Handling" || raw=="Fire" || raw=="Fire mode")
        return handlingSection(under);
    if(begins(raw,"Ammunition") && !begins(raw,"Ammunition types"))
        return ammoSection(o,under,alternateKey(row.key));
    auto slash=raw.find(" / ");
    std::string detail=slash==std::string::npos?raw:raw.substr(slash+3);
    if(under) {
        const std::string prefix="Underbarrel · ";
        if(begins(detail,prefix))detail.erase(0,prefix.size());
        return "Underbarrel / "+detail;
    }
    if(begins(raw,"Projectile") || (factoryAlternate(o) && begins(raw,"Explosion"))) {
        const bool alt=alternateKey(row.key) || detail.find("Programmable")!=std::string::npos ||
            detail.find("Alternate")!=std::string::npos || detail.find("alternate")!=std::string::npos;
        for(const char* suffix:{" · Programmable ammo"," · Programmable"," · Stun alternate"," · Alternate"}) {
            const std::string s=suffix;
            if(detail.size()>=s.size() && detail.compare(detail.size()-s.size(),s.size(),s)==0) {
                detail.resize(detail.size()-s.size());break;
            }
        }
        // Preserve the impact/expiry distinction, only remove the redundant round qualifier.
        auto qualifier=detail.find("Programmable ");
        if(qualifier!=std::string::npos) {
            detail.erase(qualifier,13);
            if(qualifier<detail.size() && detail[qualifier]>='a' && detail[qualifier]<='z')
                detail[qualifier]=char(detail[qualifier]-'a'+'A');
        }
        return roundFamily(o,alt)+" / "+detail;
    }
    return {};
}
// Extended tuners have no native Row. Resolve their entity against the same page's
// actual component records, not a weapon name, a damage ID, or a guessed offset.
inline std::string legacyChannelSection(const catalog::Object& o,uint64_t ref,
        const std::string& component,const std::string& key,const std::string& label,
        const std::string& target) {
    if(!weaponCategory(o.category) || retiredFunctionAlignment(key))return {};
    if(key=="extended.ammo.supply" && target==o.name)return ammoSection(o,false);
    if(!ref || component.find("ComponentData")==std::string::npos ||
       key.find("programmable")!=std::string::npos || begins(key,"extended.ammo."))return {};
    bool main=false,under=false;
    for(const auto* row:o.rows) {
        if(row->ref!=ref || row->component.find("ComponentData")==std::string::npos)continue;
        if(underbarrelTarget(row->target))under=true;
        else if(row->target==o.name)main=true;
    }
    if(main==under)return {}; // unknown or ambiguous: do not invent ownership
    if(selectionControl(key))return selectionSection(under);
    if(begins(label,"underbarrel / ")&&!under)return {};
    if(key.find("alternate_projectile")!=std::string::npos && factoryAlternate(o) && !under)
        return roundFamily(o,true)+" / Swap";
    if(component=="WeaponMagazineComponentData" || component=="WeaponRoundsComponentData" ||
       component=="WeaponReloadComponentData" || key.find("infinite_ammo")!=std::string::npos)
        return ammoSection(o,under);
    if(component=="WeaponDataComponentData" || component=="ProjectileWeaponComponentData" ||
       component=="SprayWeaponComponentData" || component=="BeamWeaponComponentData" ||
       component=="ArcWeaponComponentData")
        return handlingSection(under);
    return {};
}
inline int groupRank(const std::string& tab,const std::string& group) {
    if(tab=="Primary") {
        const char* order[]={"Assault Rifle","Submachine Gun","Shotgun","Marksman Rifle","Energy-Based","Explosive","Special"};
        for(int i=0;i<7;++i)if(group==order[i])return i;
    } else if(tab=="Secondary") {
        if(group=="Pistol")return 0;
        if(group=="Melee")return 1;
        if(group=="Special")return 2;
    } else if(tab=="Throwables") {
        if(group=="Standard")return 0;
        if(group=="Special")return 1;
    }
    return 100;
}
inline std::string section(const std::string& raw,const std::string& key,const std::string& pick) {
    if(begins(key,"attachment.") || begins(raw,"Muzzles") || begins(raw,"Optics") ||
       begins(raw,"Underbarrels") || begins(raw,"Magazines") || begins(raw,"Ammunition types") ||
       begins(raw,"Patterns"))return "Attachments / "+raw;
    if(pick=="status" || key.find(".status_")!=std::string::npos || begins(key,"status.") ||
       begins(key,"status_")) {
        if(begins(raw,"Underbarrel / "))return raw+" · Status effects";
        return begins(raw,"Status effects / ")?raw:"Status effects / "+raw;
    }
    if(begins(key,"presentation.") || raw=="Armory" || begins(raw,"Armory / "))
        return "Armory presentation";
    return raw;
}
inline int sectionRank(const std::string& s) {
    if(s=="Armory presentation")return 0;
    if(begins(s,"Handling") || begins(s,"Fire") || begins(s,"Heat") || begins(s,"Charge") ||
       begins(s,"Throwable"))return 1;
    if(s=="Ammunition" || begins(s,"Ammunition / ") || s=="Programmable ammunition")return 2;
    if(begins(s,"Attachments / "))return 3;
    if(begins(s,"Status effects / "))return 5;
    return 4;
}
inline void orderSections(std::vector<std::string>& sections,size_t firstSection=1) {
    if(sections.size()<=firstSection+1)return;
    auto family=[](const std::string& s){return s.substr(0,s.find(" / "));};
    std::map<std::string,size_t> first;
    for(size_t i=firstSection;i<sections.size();++i)first.emplace(family(sections[i]),i);
    std::stable_sort(sections.begin()+firstSection,sections.end(),[&](const auto& a,const auto& b){
        return std::make_pair(sectionRank(a),first.at(family(a)))<
               std::make_pair(sectionRank(b),first.at(family(b)));
    });
}
struct Profile {
    std::string title, description;
    int level=0, status=0; // 0 = untracked; status is an HFE-local workflow label.
};
inline int bounded(const hfjson::Value& v,const char* key,int max) {
    double n=v.GetNumber(key);
    return std::isfinite(n) && n>=0 && n<=max && std::floor(n)==n?int(n):0;
}
inline Profile decode(const hfjson::Value& v) {
    Profile p;
    p.title=v.GetString("title").substr(0,80);
    p.description=v.GetString("description").substr(0,240);
    p.level=bounded(v,"level",25);
    p.status=bounded(v,"status",3);
    return p;
}
inline hfjson::Value encode(const Profile& p) {
    hfjson::Value v;v.kind=hfjson::Value::Object;
    v.At("title")=hfjson::Value::MakeString(p.title.substr(0,80));
    v.At("description")=hfjson::Value::MakeString(p.description.substr(0,240));
    v.At("level")=hfjson::Value::MakeNumber(std::clamp(p.level,0,25),true);
    v.At("status")=hfjson::Value::MakeNumber(std::clamp(p.status,0,3),true);
    return v;
}
inline bool validDocument(const hfjson::Value& v) {
    return v.kind==hfjson::Value::Object && v.GetNumber("version")==1 &&
        v.Find("weapons",hfjson::Value::Object);
}
inline hfjson::Value emptyDocument() {
    hfjson::Value v;v.kind=hfjson::Value::Object;
    v.At("version")=hfjson::Value::MakeNumber(1,true);
    v.At("weapons").kind=hfjson::Value::Object;
    return v;
}
inline Profile profileFor(const hfjson::Value& doc,const std::string& id) {
    const auto* weapons=doc.Find("weapons",hfjson::Value::Object);
    const auto* entry=weapons?weapons->Find(id,hfjson::Value::Object):nullptr;
    return entry?decode(*entry):Profile{};
}
inline bool setProfile(hfjson::Value& doc,const std::string& id,const Profile& p,bool reset=false) {
    if(!validDocument(doc)||id.empty())return false;
    auto& weapons=doc.At("weapons");
    if(reset)weapons.Erase(id);
    else {
        // Preserve future/unknown metadata on this profile as well as other weapons.
        auto& entry=weapons.At(id);
        if(entry.kind!=hfjson::Value::Object){entry={};entry.kind=hfjson::Value::Object;}
        auto encoded=encode(p);
        for(auto& pair:encoded.members)entry.At(pair.first)=pair.second;
    }
    return true;
}
}
