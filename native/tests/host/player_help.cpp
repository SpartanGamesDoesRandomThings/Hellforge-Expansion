#include "../../src/player_help.h"
#include <cassert>
#include <cstdint>
#include <string>
struct Effect { const char* name;uint32_t key,op,count;double values[20]; };
constexpr Effect effects[]={
#include "../../src/effects.inc"
};
int main(){
    for(const auto& effect:effects){
        const auto* help=player_help::armorEffect(effect.name);
        assert(help&&std::string(help).size()>35);
    }
    assert(!player_help::armorEffect("extended.diver.effect_unknown"));
    const std::string armor=player_help::armorEffect("extended.diver.effect_armor_rating");
    assert(armor.find("Extra Padding")!=std::string::npos&&armor.find("+50 displayed")==std::string::npos);
    assert(std::string(player_help::armorEffect("extended.diver.effect_slide_speed")).find("Sprint speed")==0);
    assert(std::string(player_help::armorEffect("extended.diver.effect_slide_boost")).find("longer slide")!=std::string::npos);
    assert(std::string(player_help::armorEffect("extended.diver.effect_stim_capacity")).find("+2")!=std::string::npos);
    assert(std::string(player_help::direction("projectile.velocity")).find("Higher")!=std::string::npos);
    assert(!player_help::direction("unknown"));
    assert(std::string(player_help::direction("explosion.damage.ap_large")).find("angled")!=std::string::npos);
    assert(std::string(player_help::direction("damage_zone:zone_8:zone.health")).find("body part")!=std::string::npos);
    assert(std::string(player_help::direction("extended.armor.weight")).find("armor")!=std::string::npos);
    assert(std::string(player_help::direction("damage.primary.status_4_strength")).find("buildup")!=std::string::npos);
    assert(std::string(player_help::direction("spawn.weight_2")).find("difficulty")!=std::string::npos);
}
