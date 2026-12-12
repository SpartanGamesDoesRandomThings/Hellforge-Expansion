#pragma once
#include <string_view>
namespace player_help {
inline const char* armorEffect(std::string_view key){
    constexpr std::string_view prefix="extended.diver.effect_";
    if(key.substr(0,prefix.size())!=prefix)return nullptr;
    auto k=key.substr(prefix.size());
    if(k=="armor_rating")return "Extra armor: 1 native unit = +50 displayed armor. Higher requests more protection. Additional armor rating is not yet working reliably.";
    if(k=="enemy_detection_range")return "How far enemies can detect you. 0.5x requests half the range; 1x is neutral.";
    if(k=="crouch_prone_recoil")return "Recoil while crouching or lying down. 0.5x requests half recoil; 1x is neutral.";
    if(k=="explosive_resistance")return "Incoming explosion damage: 0.5x requests half damage; 1x is neutral. Additional explosion resistance is not yet working reliably.";
    if(k=="arc_resistance")return "Incoming electrical damage. 0.5x requests half damage; 1x is neutral.";
    if(k=="grenade_capacity")return "Number of grenades you can carry. +2 requests two extra grenades. Resupply or respawn may be needed.";
    if(k=="stim_capacity")return "Number of stims you can carry. +2 requests two extra stims. Resupply or respawn may be needed.";
    if(k=="throw_range")return "Throwing distance. 1.25x requests 25% more range; 1x is neutral.";
    if(k=="limb_health")return "Limb health. 2x requests double; 0.5x half. Application is unverified.";
    if(k=="lethal_damage_survival")return "Native lethal-damage survival modifier. Higher requests a larger modifier, not guaranteed survival. Application is unverified.";
    if(k=="limb_injury_avoidance")return "Native limb-injury avoidance modifier. 1x is neutral; exact chance and live behavior are unverified.";
    if(k=="melee_damage")return "Melee attack damage. 2x requests double damage; 1x is neutral. Application is unverified.";
    if(k=="fire_resistance")return "Incoming fire damage. 0.5x requests half damage; 1x is neutral.";
    if(k=="weapon_ergonomics")return "Weapon handling bonus. Higher adds more to the modifier. Exact gameplay scaling is unverified.";
    if(k=="gas_resistance")return "Incoming gas damage. 0.5x requests half damage; 1x is neutral.";
    if(k=="elemental_resistance")return "Elemental damage multiplier. 0.5x requests half damage for affected elements; 1x is neutral. Coverage is unverified.";
    if(k=="chest_damage_resistance")return "Damage to the chest. 0.5x requests half damage; 1x is neutral. Application is unverified.";
    if(k=="movement_noise")return "Noise made while moving. 0.5x requests half the noise; 1x is neutral.";
    if(k=="poi_identification_range")return "Range for identifying points of interest. 2x requests double range; 1x is neutral. Application is unverified.";
    if(k=="knock_prone_resistance")return "Knock-prone multiplier. Lower requests less knock-prone response; 1x is neutral. Not yet working reliably; not the global knockback switch.";
    if(k=="stamina_when_damaged")return "Extra stamina when taking damage. Higher adds more to the modifier. Actual stamina gain is unverified.";
    if(k=="movement_speed")return "Jog movement multiplier. 1.25x requests 25% faster jogging; 1x is neutral. Sprint uses a separate modifier.";
    if(k=="impact_resistance")return "Incoming impact damage. 0.5x requests half damage; 1x is neutral. Additional impact resistance is not yet working reliably.";
    return nullptr;
}
inline const char* direction(std::string_view key){
    if(key=="projectile.velocity")return "Projectile speed in m/s. Higher means faster travel; lower means slower travel.";
    if(key=="projectile.pellet_count")return "Projectiles per shot. 1 means one projectile; 5 requests five.";
    if(key=="damage.standard_damage")return "Damage against the non-durable portion of a hit. Higher increases this damage.";
    if(key=="damage.ap_direct")return "Armor penetration at a direct hit angle. Higher can penetrate tougher armor; compare with the hit part's armor rating.";
    return nullptr;
}
}
