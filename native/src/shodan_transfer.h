// Legacy SHODAN text files are data, never executable scripts.
// Formats verified against SHODAN-HORAI/SHODAN-Stat-Editor at 1072b9b8e8263508f700349fd1e209f51bc4275a.
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <iomanip>
#include <iterator>
#include <utility>
#include <locale>
#include <map>
#include <sstream>
#include <string>
#include <vector>
namespace shodan_transfer {
struct Candidate {
    std::string kind, name, description, body, source;
    char slotNumber=0;
};
struct Value { uint64_t hash=0; std::string stat; double number=0; };
inline std::string trim(const std::string& s) {
    auto first=s.find_first_not_of(" \t\r\n");
    return first==std::string::npos?"":s.substr(first,s.find_last_not_of(" \t\r\n")-first+1);
}
inline std::string lineData(std::string line) {
    if(line.compare(0,3,"\xEF\xBB\xBF")==0)line.erase(0,3);
    return trim(line.substr(0,line.find('#')));
}
inline bool hashValue(const std::string& s,uint64_t& hash) {
    if(s.size()!=16)return false;
    hash=0;
    for(unsigned char c:s){
        unsigned n=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:16;
        if(n==16)return false;
        hash=(hash<<4)|n;
    }
    return true;
}
inline bool parseValue(const std::string& line,Value& out) {
    std::istringstream ss(line);ss.imbue(std::locale::classic());
    std::string hash,amount,tail;
    if(!(ss>>hash>>out.stat>>amount)||(ss>>tail)||!hashValue(hash,out.hash))return false;
    if(out.stat.empty()||!std::all_of(out.stat.begin(),out.stat.end(),[](unsigned char c){return std::isalnum(c)||c=='_';}))return false;
    std::istringstream num(amount);num.imbue(std::locale::classic());
    if(!(num>>out.number)||!num.eof()||!std::isfinite(out.number))return false;
    return true;
}
inline bool configPreference(const std::string& line) {
    std::istringstream ss(line);std::string key;ss>>key;
    static const char* prefs[]={"hotkey","changes","block_input","panel_size","panel_side","panel_opacity","remember","last_tab","last_weapon","panel_lang","lang","updates","check_updates","update_channel","loaded_stat","loaded_enemy","enemy_tab","enemy_page","editor","hide_tabs","nav_buttons"};
    return std::find(std::begin(prefs),std::end(prefs),key)!=std::end(prefs);
}
inline bool full(const std::string& raw,const std::string& kind,const std::string& fallback,const std::string& source,Candidate& out) {
    out={kind,fallback,"","",source};
    std::istringstream ss(raw);std::string line;bool meaningful=false;
    while(std::getline(ss,line)){
        line=lineData(line);if(line.empty())continue;
        if(line=="cleared")return false;
        if(line.rfind("name ",0)==0){out.name=trim(line.substr(5));meaningful|=kind!="config";continue;}
        if(line.rfind("desc ",0)==0){out.description=trim(line.substr(5));continue;}
        if(kind!="config"||!configPreference(line))meaningful=true;
        out.body+=line+"\n";
    }
    if(out.name.empty())out.name=fallback;
    return meaningful;
}
inline std::vector<Candidate> weapons(const std::string& raw,const std::string& source) {
    std::map<std::pair<std::string,int>,Candidate> groups;
    std::istringstream ss(raw);std::string line;
    while(std::getline(ss,line)){
        line=lineData(line);std::istringstream row(line);
        std::string hash,slot,stat;uint64_t h=0;
        if(!(row>>hash>>slot>>stat)||!hashValue(hash,h)||slot.size()!=1||slot[0]<'1'||slot[0]>'5')continue;
        for(char& c:hash)c=(char)std::toupper((unsigned char)c);
        int n=slot[0]-'0';auto& item=groups[{hash,n}];
        item.slotNumber=slot[0];item.kind="weapon";item.name="Shodan "+hash+" slot "+slot;item.source=source;
        std::string rest;std::getline(row,rest);rest=trim(rest);
        if(stat!="-")item.body+=hash+" "+stat+(rest.empty()?"":" "+rest)+"\n";
    }
    std::vector<Candidate> out;for(auto& entry:groups)out.push_back(std::move(entry.second));return out;
}
// SHODAN stores independent slots per weapon. A combined slot is an
// optional convenience view, never an inferred full SHODAN preset.
inline std::vector<Candidate> weaponSlots(const std::string& raw,const std::string& source,bool individual) {
    std::map<char,Candidate> slots;
    std::vector<Candidate> separate;
    for(auto& item:weapons(raw,source)){
        if(item.body.empty())continue; // a "-" placeholder is not an edit
        if(individual){separate.push_back(std::move(item));continue;}
        auto slot=item.slotNumber;
        auto& group=slots[slot];
        group.kind="slot";group.name=std::string("All weapons - slot ")+slot;
        group.source=source;
        group.description="Combines saved changes across weapons with this slot number.";
        group.body+=item.body;
    }
    for(auto& pair:slots)separate.push_back(std::move(pair.second));
    return separate;
}
inline std::string fingerprint(const Candidate& c) {
    // Deduplicate identical full presets from the live and offline directories, including repeated scans.
    const auto data=c.kind+"\n"+c.name+"\n"+c.description+"\n"+c.body;
    uint64_t h=14695981039346656037ULL;
    for(unsigned char ch:data){h^=ch;h*=1099511628211ULL;}
    std::ostringstream ss;ss<<std::hex<<std::setw(16)<<std::setfill('0')<<h;return ss.str();
}
enum class Storage { legacy, f32, u32, i32, u8, damage, rate };
struct Rule { const char* stat;const char* key;const char* component;unsigned offset;bool entity;Storage storage=Storage::legacy;const char* alias=nullptr; };
// Exact direct weapon fields only: compare both semantic key and component/offset.
// Do not infer transformed, attachment, alternate projectile, synthetic or enemy identifiers.
inline constexpr Rule transferRules[]={
        // blast_ fields use a distinct record from the direct hit.
        {"blast_inner","explosion.primary.impact.inner_radius","ExplosionSettings",16,false,Storage::f32,"explosion.primary_impact.inner_radius"},
        {"blast_outer","explosion.primary.impact.outer_radius","ExplosionSettings",20,false,Storage::f32,"explosion.primary_impact.outer_radius"},
        {"blast_shockwave","explosion.primary.impact.shockwave_radius","ExplosionSettings",24,false,Storage::f32,"explosion.primary_impact.shockwave_radius"},
        {"blast_damage","explosion.primary.impact.damage.standard_damage","DamageInfo",4,false,Storage::damage,"explosion.primary_impact.damage.standard_damage"},
        {"blast_durable","explosion.primary.impact.damage.durable_damage","DamageInfo",8,false,Storage::damage,"explosion.primary_impact.damage.durable_damage"},
        {"blast_ap_direct","explosion.primary.impact.damage.ap_direct","DamageInfo",12,false,Storage::u32,"explosion.primary_impact.damage.ap_direct"},
        {"blast_ap_slight","explosion.primary.impact.damage.ap_slight","DamageInfo",16,false,Storage::u32,"explosion.primary_impact.damage.ap_slight"},
        {"blast_ap_large","explosion.primary.impact.damage.ap_large","DamageInfo",20,false,Storage::u32,"explosion.primary_impact.damage.ap_large"},
        {"blast_ap_extreme","explosion.primary.impact.damage.ap_extreme","DamageInfo",24,false,Storage::u32,"explosion.primary_impact.damage.ap_extreme"},
        {"blast_demolition","explosion.primary.impact.damage.demolition","DamageInfo",28,false,Storage::u32,"explosion.primary_impact.damage.demolition"},
        {"blast_stagger","explosion.primary.impact.damage.stagger","DamageInfo",32,false,Storage::u32,"explosion.primary_impact.damage.stagger"},
        {"blast_push","explosion.primary.impact.damage.push_force","DamageInfo",36,false,Storage::u32,"explosion.primary_impact.damage.push_force"},
        // expiry_ fields use a distinct record from the direct hit.
        {"expiry_inner","explosion.primary_expiry.inner_radius","ExplosionSettings",16,false,Storage::f32},
        {"expiry_outer","explosion.primary_expiry.outer_radius","ExplosionSettings",20,false,Storage::f32},
        {"expiry_shockwave","explosion.primary_expiry.shockwave_radius","ExplosionSettings",24,false,Storage::f32},
        {"expiry_damage","explosion.primary_expiry.damage.standard_damage","DamageInfo",4,false,Storage::damage},
        {"expiry_durable","explosion.primary_expiry.damage.durable_damage","DamageInfo",8,false,Storage::damage},
        {"expiry_ap_direct","explosion.primary_expiry.damage.ap_direct","DamageInfo",12,false,Storage::u32},
        {"expiry_ap_slight","explosion.primary_expiry.damage.ap_slight","DamageInfo",16,false,Storage::u32},
        {"expiry_ap_large","explosion.primary_expiry.damage.ap_large","DamageInfo",20,false,Storage::u32},
        {"expiry_ap_extreme","explosion.primary_expiry.damage.ap_extreme","DamageInfo",24,false,Storage::u32},
        {"expiry_demolition","explosion.primary_expiry.damage.demolition","DamageInfo",28,false,Storage::u32},
        {"expiry_stagger","explosion.primary_expiry.damage.stagger","DamageInfo",32,false,Storage::u32},
        {"expiry_push","explosion.primary_expiry.damage.push_force","DamageInfo",36,false,Storage::u32},
        // blast_arc_ fields use a distinct record from the direct hit.
        {"blast_arc_range","arc.primary_impact_arc.range","ArcSettings",8,false,Storage::f32},
        {"blast_arc_chain","arc.primary_impact_arc.chain_count","ArcSettings",28,false,Storage::u32},
        {"blast_arc_split","arc.primary_impact_arc.max_split","ArcSettings",32,false,Storage::u32},
        {"blast_arc_damage","damage.primary_impact_arc.standard_damage","DamageInfo",4,false,Storage::damage},
        {"blast_arc_durable","damage.primary_impact_arc.durable_damage","DamageInfo",8,false,Storage::damage},
        {"blast_arc_ap_direct","damage.primary_impact_arc.ap_direct","DamageInfo",12,false,Storage::u32},
        {"blast_arc_ap_slight","damage.primary_impact_arc.ap_slight","DamageInfo",16,false,Storage::u32},
        {"blast_arc_ap_large","damage.primary_impact_arc.ap_large","DamageInfo",20,false,Storage::u32},
        {"blast_arc_ap_extreme","damage.primary_impact_arc.ap_extreme","DamageInfo",24,false,Storage::u32},
        {"blast_arc_demolition","damage.primary_impact_arc.demolition","DamageInfo",28,false,Storage::u32},
        {"blast_arc_stagger","damage.primary_impact_arc.stagger","DamageInfo",32,false,Storage::u32},
        {"blast_arc_push","damage.primary_impact_arc.push_force","DamageInfo",36,false,Storage::u32},
        // Offline saves the individual part IDs, including drift and climb separately.
        {"recoil_dh","weapon.recoil_drift_horizontal","WeaponDataComponentData",0,true,Storage::f32},
        {"recoil_dv","weapon.recoil_drift_vertical","WeaponDataComponentData",4,true,Storage::f32},
        {"recoil_ch","weapon.recoil_climb_horizontal","WeaponDataComponentData",28,true,Storage::f32},
        {"recoil_cv","weapon.recoil_climb_vertical","WeaponDataComponentData",32,true,Storage::f32},
        {"spread_h","weapon.horizontal_spread","WeaponDataComponentData",84,true,Storage::f32},
        {"spread_v","weapon.vertical_spread","WeaponDataComponentData",88,true,Storage::f32},
        {"rounds_capacity2","rounds.feed_capacity_2","WeaponRoundsComponentData",76,true,Storage::f32,"weapon.feed_capacity_2"},
        {"beam_range","beam.length","BeamSettings",8,false,Storage::f32,"beam.primary.length"},
        {"beam_ticks","beam.fire_rate","BeamWeaponComponentData",104,true,Storage::i32},
        {"beam_count","beam.pulse_beams","BeamWeaponComponentData",108,true,Storage::i32},
        {"beam_stay","beam.pulse_seconds","BeamWeaponComponentData",112,true,Storage::f32},
        {"arc_range","arc.range","ArcSettings",8,false,Storage::f32,"arc.primary.range"},
        {"arc_chain","arc.chain_count","ArcSettings",28,false,Storage::u32,"arc.primary.chain_count"},
        {"arc_split","arc.max_split","ArcSettings",32,false,Storage::u32,"arc.primary.max_split"},
        {"arc_rpm","weapon.fire_rate","ArcWeaponComponentData",4,true,Storage::f32},
        {"charge_1","charge.level_1","WeaponChargeComponentData",0,true,Storage::f32},
        {"charge_2","charge.level_2","WeaponChargeComponentData",24,true,Storage::f32},
        {"charge_3","charge.level_3","WeaponChargeComponentData",48,true,Storage::f32},
        {"charge_limit","charge.overcharge_limit_seconds","WeaponChargeComponentData",208,true,Storage::f32},
        {"charge_explodes","charge.explode_at_overcharge","WeaponChargeComponentData",185,true,Storage::u8},
        {"mul_speed_min","charge.speed_multiplier_min","WeaponChargeComponentData",72,true,Storage::f32},
        {"mul_speed_max","charge.speed_multiplier_overcharge","WeaponChargeComponentData",76,true,Storage::f32},
        {"mul_damage_min","charge.damage_multiplier_min","WeaponChargeComponentData",80,true,Storage::f32},
        {"mul_damage_max","charge.damage_multiplier_overcharge","WeaponChargeComponentData",84,true,Storage::f32},
        {"mul_pen_min","charge.penetration_multiplier_min","WeaponChargeComponentData",88,true,Storage::f32},
        {"mul_pen_max","charge.penetration_multiplier_overcharge","WeaponChargeComponentData",92,true,Storage::f32},
        {"mul_range_min","charge.arc_distance_multiplier_min","WeaponChargeComponentData",96,true,Storage::f32},
        {"mul_range_max","charge.arc_distance_multiplier_overcharge","WeaponChargeComponentData",100,true,Storage::f32},
        {"one_handed","shodan.weapon.one_handed","EquipmentComponentData",196,true},
        {"sway","weapon.sway","WeaponDataComponentData",104,true},
        {"ergonomics","weapon.ergonomics","WeaponDataComponentData",356,true},
        {"lock_range","targeting.range","SensorEyeComponentData",0,true},
        {"stationary","shodan.weapon.stationary","WeaponDataComponentData",387,true},
        {"spin_up","shodan.weapon.spin_up","WeaponWindUpComponentData",0,true},
        {"spin_down","shodan.weapon.spin_down","WeaponWindUpComponentData",4,true},
        {"damage","damage.standard_damage","DamageInfo",4,false},
        {"durable","damage.durable_damage","DamageInfo",8,false},
        {"ap_direct","damage.ap_direct","DamageInfo",12,false},
        {"ap_slight","damage.ap_slight","DamageInfo",16,false},
        {"ap_large","damage.ap_large","DamageInfo",20,false},
        {"ap_extreme","damage.ap_extreme","DamageInfo",24,false},
        {"demolition","damage.demolition","DamageInfo",28,false},
        {"stagger","damage.stagger","DamageInfo",32,false},
        {"push","damage.push_force","DamageInfo",36,false},
        {"pellets","projectile.pellet_count","ProjectileSettings",28,false},
        {"velocity","projectile.velocity","ProjectileSettings",32,false},
        {"drag","projectile.drag","ProjectileSettings",40,false},
        {"gravity","projectile.gravity","ProjectileSettings",44,false},
        {"pen_slowdown","projectile.penetration_slowdown","ProjectileSettings",64,false},
        {"rpm_1","fire_rate.modes.x","ProjectileWeaponComponentData",4,true},
        {"rpm","weapon.fire_rate","ProjectileWeaponComponentData",8,true},
        {"rpm_3","fire_rate.modes.z","ProjectileWeaponComponentData",12,true},
        {"capacity","weapon.capacity","WeaponMagazineComponentData",136,true},
        {"mags_start","magazine.starting_magazines","WeaponMagazineComponentData",140,true},
        {"mags_supply","magazine.magazines_from_supply","WeaponMagazineComponentData",144,true},
        {"mags_max","magazine.spare_magazines","WeaponMagazineComponentData",148,true},
        {"reload_time","reload.duration","WeaponReloadComponentData",56,true},
        {"rounds_capacity","rounds.feed_capacity_1","WeaponRoundsComponentData",72,true,Storage::f32,"weapon.feed_capacity_1"},
        {"rounds_start","rounds.starting_rounds","WeaponRoundsComponentData",88,true},
        {"rounds_supply","rounds.rounds_from_supply","WeaponRoundsComponentData",84,true},
        {"rounds_max","rounds.spare_rounds","WeaponRoundsComponentData",80,true},
        {"rounds_per_reload","rounds.rounds_per_reload","WeaponRoundsComponentData",92,true},
        {"heatsinks_start","heatsink.starting","WeaponHeatComponentData",84,true},
        {"heatsinks_supply","heatsink.from_supply","WeaponHeatComponentData",88,true},
        {"heatsinks_max","heatsink.spare","WeaponHeatComponentData",92,true},
        {"heat_capacity","heat.capacity","WeaponHeatComponentData",96,true},
        {"heat_shot","heat.heat_per_shot","WeaponHeatComponentData",116,true},
        {"heat_second","heat.heat_per_second","WeaponHeatComponentData",120,true}
    };
inline const Rule* rule(const std::string& stat) {
    for(const auto& r:transferRules)if(stat==r.stat)return &r;
    return nullptr;
}
// Offline serializes the raw override after converting displayed seconds to a rate.
// Keep time-based UI inputs out of the direct field lookup.
inline constexpr Rule transferRates[]={
        {"heat_cool","heat.cool_per_second","WeaponHeatComponentData",128,true,Storage::rate},
        {"heat_cool_overheated","heat.cool_per_second_overheated","WeaponHeatComponentData",140,true,Storage::rate},
        {"windup","heat.charge_gain_per_second","WeaponHeatComponentData",152,true,Storage::rate},
        {"winddown","heat.charge_loss_per_second","WeaponHeatComponentData",156,true,Storage::rate}
    };
inline const Rule* savedRule(const std::string& stat){
    for(const auto& r:transferRates)if(stat==r.stat)return &r;
    return rule(stat);
}
}
