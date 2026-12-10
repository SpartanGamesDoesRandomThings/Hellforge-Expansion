#pragma once
#include "catalog.h"
#include <cstdint>
#include <string>

namespace ammo_ui {
enum class Role { Other, Primary, Alternate, Binding };
inline bool mappedFunction(const catalog::Object& o) {
    for (auto row:o.rows)
        if (row->key.rfind("projectile.programmable.",0)==0 ||
            row->key.rfind("damage.programmable.",0)==0) return true;
    return false;
}
inline bool bindingKey(const std::string& key) {
    return key=="function_ammo.projectile" ||
           key=="extended.ProjectileWeaponComponentData.weapon_function_projectile_type";
}
inline Role role(const catalog::Row& row) {
    if (!row.object || row.pick!="projectile" ||
        row.target.find(" / underbarrel")!=std::string::npos) return Role::Other;
    const auto& o=*row.object;
    if (o.category!="primary" && o.category!="secondary" && o.category!="support")
        return Role::Other;
    if (row.key=="attack.primary.projectile" || row.key=="attack.feed_primary.projectile" ||
        row.key=="ammunition.projectile") return Role::Primary;
    if (row.key=="function_ammo.projectile")
        return mappedFunction(o)?Role::Alternate:Role::Binding;
    // Other ammunition definitions (e.g. the Punisher's shared ammo table)
    // are not necessarily factory-selectable. Only use a documented default.
    if (row.key.rfind("ammunition.",0)==0 && row.key.find("alternate")!=std::string::npos &&
        row.label.find("default")!=std::string::npos) return Role::Alternate;
    return Role::Other;
}
inline bool factory(Role r) { return r==Role::Primary || r==Role::Alternate; }
inline uint32_t factoryId(const catalog::Row& row) {
    const auto kind=role(row);
    if (!factory(kind)) return 0;
    if (row.hasBase && row.base>0 && row.base<=UINT32_MAX &&
        row.base==static_cast<uint32_t>(row.base)) return static_cast<uint32_t>(row.base);
    uint64_t id=0;
    const char* prefix=kind==Role::Primary?"projectile.primary.":
        row.key=="function_ammo.projectile"?"projectile.programmable.":"projectile.alternate.";
    // Prefer explicit links to this selector. Fall back only to an unambiguous
    // projectile record on the same target and for the same factory mode.
    for (int pass=0;pass<2;++pass) {
        id=0;
        for (auto candidate:row.object->rows) {
            if (candidate->target!=row.target || candidate->component!="ProjectileSettings" ||
                !candidate->ref || candidate->ref>UINT32_MAX) continue;
            if (pass==0?candidate->fires!=row.key:candidate->key.rfind(prefix,0)!=0) continue;
            if (id && id!=candidate->ref) return 0;
            id=candidate->ref;
        }
        if (id) return static_cast<uint32_t>(id);
    }
    return 0;
}
inline std::string namedRound(const catalog::Row& row) {
    auto kind=role(row);
    if (!factory(kind)) return {};
    bool alt=kind==Role::Alternate;
    if (row.object->name=="SG-20 Halt") return alt?"Stun":"Flechette";
    if (row.object->name=="AC-8 Autocannon") return alt?"Flak":"APHET";
    if (row.object->name=="GR-8 Recoilless Rifle") return alt?"High explosive":"HEAT";
    auto first=row.label.find('('), last=row.label.find(", default)");
    if (first!=std::string::npos && last!=std::string::npos && first<last)
        return row.label.substr(first+1,last-first-1);
    return {};
}
inline std::string factoryLabel(const catalog::Row& row) {
    auto title=role(row)==Role::Alternate?"Factory alternate projectile":"Factory primary projectile";
    auto name=namedRound(row);
    return name.empty()?std::string(title):std::string(title)+" ("+name+")";
}
} // namespace ammo_ui
