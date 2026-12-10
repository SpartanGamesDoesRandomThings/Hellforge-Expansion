#pragma once
#include "catalog.h"
#include <string>

namespace support_equipment {
struct Profile { const char* name; const char* group; const char* description; };
inline constexpr Profile profiles[] = {
    {"40-K Meltagun","Energy and chemical","Short-range thermal beam support weapon."},
    {"AC-8 Autocannon","Backpack-fed weapons","Autocannon with a separate ammunition pack and programmable rounds."},
    {"APW-1 Anti-Materiel Rifle","Conventional firearms","Precision support rifle."},
    {"ARC-3 Arc Thrower","Energy and chemical","Charged electrical arc weapon."},
    {"B/FLAM-80 Cremator","Backpack-fed weapons","Flame projector fed by a separate fuel pack."},
    {"B/MD C4 Pack","Special equipment","Pack of deployable demolition charges."},
    {"CQC-1 One True Flag","Melee","Flagpole carried as a melee weapon."},
    {"CQC-20 Breaching Hammer","Melee","Heavy melee tool with a powered impact."},
    {"CQC-9 Defoliation Tool","Melee","Powered cutting tool for close combat."},
    {"EAT-17 Expendable Anti-Tank","Expendables","Disposable launcher."},
    {"EAT-411 Leveller","Expendables","Disposable heavy launcher."},
    {"EAT-700 Expendable Napalm","Expendables","Disposable incendiary launcher."},
    {"FAF-14 Spear","Backpack-fed weapons","Guided launcher with a separate ammunition pack."},
    {"FLAM-40 Flamethrower","Energy and chemical","Portable flame projector."},
    {"GL-21 Grenade Launcher","Conventional firearms","Magazine-fed grenade launcher."},
    {"GL-28 Belt-Fed Grenade Launcher","Backpack-fed weapons","Grenade launcher with a separate feed pack."},
    {"GL-52 De-Escalator","Energy and chemical","Electrical grenade launcher."},
    {"GR-8 Recoilless Rifle","Backpack-fed weapons","Recoilless launcher with an ammunition pack and programmable rounds."},
    {"LAS-98 Laser Cannon","Energy and chemical","Sustained laser beam weapon."},
    {"LAS-99 Quasar Cannon","Energy and chemical","Charge-based energy cannon."},
    {"M-1000 Maxigun","Backpack-fed weapons","Rotary gun supplied by a separate ammunition pack."},
    {"M-105 Stalwart","Conventional firearms","Light machine gun."},
    {"MG-206 Heavy Machine Gun","Conventional firearms","Heavy machine gun."},
    {"MG-43 Machine Gun","Conventional firearms","General-purpose machine gun."},
    {"MGX-42 Bullet Storm","Expendables","Disposable multi-barrel gun."},
    {"MLS-4X Commando","Expendables","Disposable multi-shot launcher."},
    {"MS-11 Solo Silo","Expendables","Deployable remotely controlled missile silo."},
    {"PLAS-45 Epoch","Energy and chemical","Charge-based plasma support weapon."},
    {"RL-77 Airburst Rocket Launcher","Backpack-fed weapons","Airburst launcher with separate ammunition pack."},
    {"RS-422 Railgun","Energy and chemical","Charge-based electromagnetic rifle."},
    {"S-11 Speargun","Conventional firearms","Projectile-based speargun."},
    {"StA-X3 W.A.S.P. Launcher","Backpack-fed weapons","Guided launcher with separate ammunition pack."},
    {"TX-41 Sterilizer","Energy and chemical","Chemical gas projector."},
    {"AX/AR-23 Guard Dog","Guard Dogs","Autonomous drone carrying a ballistic gun."},
    {"AX/ARC-3 K-9","Guard Dogs","Autonomous drone carrying an electrical weapon."},
    {"AX/FLAM-75 Hot Dog","Guard Dogs","Autonomous drone carrying a flame projector."},
    {"AX/LAS-5 Rover","Guard Dogs","Autonomous drone carrying a laser weapon."},
    {"AX/TX-13 Dog Breath","Guard Dogs","Autonomous drone carrying a gas projector."},
    {"B-1 Supply Pack","Supply and utility","Portable resupply pack with stored charges."},
    {"B-100 Portable Hellbomb","Supply and utility","Portable demolition device."},
    {"LIFT-182 Warp Pack","Mobility","Short-range displacement pack."},
    {"LIFT-850 Jump Pack","Mobility","Rechargeable jump-assist pack."},
    {"LIFT-860 Hover Pack","Mobility","Rechargeable hovering pack."},
    {"SH-20 Ballistic Shield Backpack","Shields","Physical ballistic shield."},
    {"SH-32 Shield Generator Pack","Shields","Personal energy shield generator."},
    {"SH-51 Directional Shield","Shields","Directional energy shield."}
};
inline bool isCallIn(const catalog::Object& o) {
    return (o.category=="support" || o.category=="backpacks") &&
        (o.registeredCallIn || o.id.rfind("stratagems/",0)==0);
}
inline const Profile* profile(const std::string& name) {
    for(const auto& p:profiles) if(name==p.name) return &p;
    return nullptr;
}
inline std::string group(const catalog::Object& o) {
    if(!isCallIn(o)) return {};
    if(!o.group.empty()) return o.group;
    if(auto p=profile(o.name)) return p->group;
    return o.category=="backpacks"?"Other backpacks":"Other support weapons";
}
inline std::string description(const catalog::Object& o) {
    if(!isCallIn(o)) return {};
    if(auto p=profile(o.name)) return p->description;
    if(!o.detail.empty()) return o.detail;
    return "Catalog-backed equipment; only mapped controls are offered.";
}
inline int groupRank(const std::string& name) {
    const char* order[]={"Conventional firearms","Backpack-fed weapons","Energy and chemical","Expendables","Melee","Special equipment","Other support weapons",
        "Guard Dogs","Shields","Mobility","Supply and utility","Other backpacks"};
    for(int i=0;i<12;++i) if(name==order[i]) return i;
    return 12;
}
inline bool statusField(const catalog::Row& r) {
    return r.slot>0 && !r.slots.empty() &&
        (r.pick=="status" || r.key.find("_strength")!=std::string::npos);
}
inline std::string section(const catalog::Row& r,const std::string& original) {
    if(!r.object || !isCallIn(*r.object) || !statusField(r)) return original;
    return original+" / Status effects";
}
inline std::string fieldHelp(const catalog::Row& r) {
    std::string note;
    if(statusField(r)) {
        note="Status slot "+std::to_string(r.slot)+": ";
        note+=r.pick=="status"?"select the effect for this attack channel.":"adjust the strength of the effect in this attack channel.";
    } else if(r.note.empty()) {
        note="Mapped catalog control: "+r.label+".";
    }
    if(!r.note.empty()) { if(!note.empty()) note+=" "; note+=r.note; }
    return note;
}
inline std::string evidence(const catalog::Row& r) {
    // Catalog flags are not proof of live gameplay; unverified takes precedence.
    std::string s=r.unverified?"Unverified in game":r.verified?"Catalog verified":"Validation unknown";
    if(r.shared) s+=" | Shared record";
    if(!r.applies.empty()) s+=" | "+r.applies;
    return s;
}
} // namespace support_equipment
