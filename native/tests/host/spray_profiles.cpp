#include "spray_profiles.h"
#include "stoker_fuel.h"
#include "json.h"
#include <cassert>
#include <iostream>
#include <set>
int main(int argc,char** argv){
    assert(argc==2);catalog::Catalog c;std::string why;
    assert(catalog::Load(hfjson::Wide(argv[1]),&c,&why));
    assert(stoker_fuel::add(c));
    assert(spray_profiles::addStandard(c)==3);
    auto count=c.rows.size();
    assert(spray_profiles::addStandard(c)==3&&c.rows.size()==count);
    const uint64_t refs[]={UINT64_C(0x4FB0F8C02F55C82B),UINT64_C(0x3F92BA65EF65CCA9),UINT64_C(0x992B6F65A5BAB53D)};
    for(size_t i=0;i<3;++i){
        auto* row=c.Entry("weapons",spray_profiles::donors[i].target,spray_profiles::referenceKey);
        assert(row&&row->ref==refs[i]&&row->component=="SprayWeaponComponentData");
        assert(row->offset==200&&row->type==HF_TYPE_U32&&!row->shared&&row->pick.empty());
        assert(row->applies=="respawn"&&row->unverified);
        std::set<double> unique;
        for(const auto& opt:row->options)assert(unique.insert(opt.value).second);
        assert((unique==std::set<double>{14,15,16,28}));
        assert(!row->OptionOf(38)); // Stoker SMG projectile, not a spray profile.
        assert(!row->OptionOf(0)); // empty is only for saved slots, not a native reference.
    }
    const auto* stream=spray_profiles::profileTarget(c,"SMG/FLAM-34 Stoker / underbarrel",28);
    assert(stream&&stream->ref==UINT64_C(0x992B6F65A5BAB53D));
    assert(!spray_profiles::profileTarget(c,"SMG/FLAM-34 Stoker",28));
    assert(!spray_profiles::profileTarget(c,"SMG/FLAM-34 Stoker / underbarrel",38));
    assert(!spray_profiles::profileTarget(c,"SMG/FLAM-34 Stoker / underbarrel",0));
    assert(spray_profiles::profileTarget(c,"P-72 Crisper",14)->ref!=stream->ref);
    assert(!c.Entry("weapons","SMG/FLAM-34 Stoker",spray_profiles::referenceKey));
    assert(!c.Entry("weapons","FLAM-40 Flamethrower",spray_profiles::referenceKey)); // donor only
    assert(!c.Entry("weapons","TX-41 Sterilizer",spray_profiles::referenceKey));
    assert(c.Entry("weapons","SMG/FLAM-34 Stoker / underbarrel","weapon.capacity")->offset==136);
    assert(spray_profiles::validProfile(14)&&!spray_profiles::validProfile(38)&&!spray_profiles::validProfile(15.5));
    for(int count=0;count<=spray_profiles::maxSlots;++count){
        assert(spray_profiles::validSlotCount(count));
        int visible=0;
        for(auto key:spray_profiles::slotKeys){
            assert(spray_profiles::isSlot(key));
            if(spray_profiles::visibleSlot(key,count))++visible;
        }
        assert(visible==count);
        assert(spray_profiles::visibleSlot(spray_profiles::referenceKey,count));
        assert(spray_profiles::visibleSlot(spray_profiles::countKey,count));
    }
    assert(!spray_profiles::validSlotCount(-1)&&!spray_profiles::validSlotCount(4)&&!spray_profiles::validSlotCount(1.5));
    assert(!spray_profiles::isSlot(spray_profiles::countKey));
    assert(std::string(spray_profiles::countKey)!="extended.ammo.slots");
    assert(!spray_profiles::isSlot("extended.ammo.third"));
    assert(spray_profiles::defaultSlots==0);
    for(auto key:spray_profiles::slotKeys)assert(!spray_profiles::visibleSlot(key,spray_profiles::defaultSlots));
    std::cout<<"Typed spray profile mapping, donor deduplication and Stoker isolation passed.\n";
}
