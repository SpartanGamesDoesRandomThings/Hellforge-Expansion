#include "../../src/icon_policy.h"
#include <cassert>
#include <string>
int main(){
    using namespace icon_policy;
    assert(itemKind("weapons/AR-23 Liberator")==0);
    assert(itemKind("weapons/CQC-72 Entrenchment Tool")==0);
    assert(itemKind("throwables/G-6 Frag")==1);
    assert(itemKind("stratagems/M-105 Stalwart")==-1);
    assert(itemKind("perks/Acclimated")==-1);
    assert(itemKind("enemies/warrior")==-1);
    assert(std::string(factionKey("Automatons"))=="automatons");
    assert(std::string(factionKey("Terminids"))=="terminids");
    assert(std::string(factionKey("Illuminate"))=="illuminate");
    assert(std::string(factionKey("Super Earth"))=="super_earth");
    assert(!factionKey("All"));
}
