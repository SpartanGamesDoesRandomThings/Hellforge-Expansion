#include "stoker_fuel.h"
#include "weapon_workspace.h"
#include "json.h"
#include <cassert>
#include <iostream>
int main(int argc,char** argv){
    assert(argc==2);catalog::Catalog c;std::string why;
    assert(catalog::Load(hfjson::Wide(argv[1]),&c,&why));
    assert(stoker_fuel::add(c));
    const char* keys[]={"weapon.capacity","magazine.starting_magazines","magazine.magazines_from_supply","magazine.spare_magazines"};
    const unsigned offsets[]={136,140,144,148};
    for(int i=0;i<4;++i){
        const auto* r=c.Entry("weapons","SMG/FLAM-34 Stoker / underbarrel",keys[i]);
        assert(r&&r->ref==UINT64_C(0x992B6F65A5BAB53D)&&r->offset==offsets[i]);
        assert(r->component=="WeaponMagazineComponentData"&&!r->shared&&r->unverified&&!r->hasBase);
        assert(r->object->name=="SMG/FLAM-34 Stoker");
        assert(weapon_workspace::nativeChannelSection(*r,"Ammunition / Underbarrel · Ammunition")=="Ammunition / Underbarrel");
        const auto* model=c.Entry("weapons","FLAM-66 Torcher",keys[i]);
        assert(model&&model!=r&&model->ref!=r->ref&&model->link!=r->link);
        assert(c.Siblings(r).size()==1);
    }
    const auto* smg=c.Entry("weapons","SMG/FLAM-34 Stoker","magazine.capacity");
    assert(smg&&smg->ref!=UINT64_C(0x992B6F65A5BAB53D));
    auto size=c.rows.size();assert(stoker_fuel::add(c)&&size==c.rows.size());
    std::cout<<"Four isolated Stoker underbarrel fuel fields passed catalog checks.\n";
}
