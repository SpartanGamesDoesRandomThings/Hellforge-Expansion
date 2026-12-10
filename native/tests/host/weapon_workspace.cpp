#include "weapon_workspace.h"
#include "catalog.h"
#include <cassert>
#include <iostream>
int main(int argc,char** argv){
    using namespace weapon_workspace;
    assert(supported("primary")&&supported("secondary")&&supported("throwables")&&!supported("support"));
    assert(groupRank("Primary","Assault Rifle")<groupRank("Primary","Special"));
    assert(groupRank("Secondary","Pistol")<groupRank("Secondary","Melee"));
    assert(groupRank("Throwables","Standard")<groupRank("Throwables","Special"));
    assert(section("Muzzles / Compensator","attachment.muzzle.compensator.ergonomics_modifier","")=="Attachments / Muzzles / Compensator");
    assert(section("Factory ammunition / Direct hit","damage.status_1_type","status")==
        section("Factory ammunition / Direct hit","damage.status_1_strength",""));
    assert(section("Factory alternate / Direct hit","damage.status_1_strength","")!=
        section("Factory ammunition / Direct hit","damage.status_1_strength",""));
    assert(section("Armory","presentation.traits.1","")=="Armory presentation");
    assert(section("Programmable ammunition","extended.ammo.slots","")=="Programmable ammunition");
    auto doc=emptyDocument();Profile p{"Local name","Testing notes",12,2};
    assert(setProfile(doc,"weapons/A",p));assert(setProfile(doc,"weapons/B",Profile{"Other","",3,0}));
    doc.At("weapons").At("weapons/A").At("future")=hfjson::Value::MakeString("retain");
    p.level=25;assert(setProfile(doc,"weapons/A",p));
    auto saved=hfjson::Write(doc);hfjson::Value restored;std::string why;
    assert(hfjson::Parse(saved,&restored,&why)&&validDocument(restored));
    auto actual=profileFor(restored,"weapons/A");
    assert(actual.title==p.title&&actual.description==p.description&&actual.level==25&&actual.status==2);
    assert(restored.At("weapons").At("weapons/A").GetString("future")=="retain");
    assert(setProfile(restored,"weapons/A",{},true));
    assert(profileFor(restored,"weapons/A").level==0&&profileFor(restored,"weapons/B").level==3);
    restored.At("version")=hfjson::Value::MakeNumber(2,true);
    assert(!setProfile(restored,"weapons/B",p));
    auto invalid=encode(p);invalid.At("level")=hfjson::Value::MakeNumber(99,true);assert(decode(invalid).level==0);
    assert(argc==2);catalog::Catalog data;assert(catalog::Load(hfjson::Wide(argv[1]),&data,&why));
    int underbarrels=0,alternates=0;
    for(const auto& o:data.objects){
        if(!weaponCategory(o->category))continue;
        bool under=false;
        for(const auto& group:o->page)for(const auto& part:group.parts)for(const auto* r:part.rows){
            if(!underbarrelTarget(r->target))continue;
            under=true;
            auto raw=group.title+(group.title==part.title?"":" / "+part.title);
            auto name=nativeChannelSection(*r,raw);
            if(group.title=="Handling / Fire"){
                assert(name=="Handling / Underbarrel");
                assert(legacyChannelSection(*o,r->ref,"WeaponDataComponentData",
                    "extended.WeaponDataComponentData.burst_rounds","Burst rounds","")==name);
            }
            if(group.title=="Ammunition")assert(name=="Ammunition / Underbarrel");
            if(group.title=="Projectile"||group.title=="Damage"){
                if(selectionReference(r->key))assert(name==underbarrelSelection);
                else assert(begins(name,"Underbarrel / "));
            }
        }
        if(under)++underbarrels;
        if(factoryAlternate(*o)){
            ++alternates;
            assert(ammoSection(*o,false)=="Ammunition / Shared feed");
            for(const auto& group:o->page)for(const auto& part:group.parts)for(const auto* r:part.rows){
                if(r->key=="function_ammo.projectile" || r->key=="ammunition.stun_alternate.projectile"){
                    auto name=nativeChannelSection(*r,group.title+" / "+part.title);
                    assert(name==mainSelection);
                }
            }
        }
    }
    assert(underbarrels>=3&&alternates>=4);
    auto* stoker=data.Entry("weapons","SMG/FLAM-34 Stoker","weapon.ergonomics");
    assert(stoker&&nativeChannelSection(*stoker,"Handling / Fire / Handling")=="Handling / Main weapon");
    assert(legacyChannelSection(*stoker->object,stoker->ref,"WeaponDataComponentData",
        "extended.WeaponDataComponentData.burst_rounds","Burst rounds","")=="Handling / Main weapon");
    assert(legacyChannelSection(*stoker->object,0,"WeaponDataComponentData","extended.unknown","Underbarrel","").empty());
    assert(legacyChannelSection(*stoker->object,stoker->ref,"WeaponDataComponentData",
        "extended.WeaponDataComponentData.weapon_function_left","Left weapon function","").empty());
    assert(retiredFunctionAlignment("extended.WeaponDataComponentData.weapon_function_left"));
    assert(retiredFunctionAlignment("extended.WeaponDataComponentData.weapon_function_right"));
    assert(retiredFunctionAlignment("extended.ammo.extendSide"));
    assert(retiredFunctionAlignment("native.alias","WeaponDataComponentData",184));
    assert(retiredFunctionAlignment("native.alias","WeaponDataComponentData",188));
    assert(!retiredFunctionAlignment("native.alias","ProjectileWeaponComponentData",184));
    assert(!retiredFunctionAlignment("extended.ProjectileWeaponComponentData.weapon_function_projectile_type","ProjectileWeaponComponentData",576));
    assert(!selectionControl("extended.WeaponDataComponentData.weapon_function_left"));
    assert(!selectionControl("extended.WeaponDataComponentData.weapon_function_right"));
    assert(!selectionControl("extended.ammo.extendSide"));
    assert(selectionControl("extended.ProjectileWeaponComponentData.weapon_function_projectile_type"));
    assert(selectionControl("function_ammo.projectile"));
    auto* primaryRef=data.Entry("weapons","SMG/FLAM-34 Stoker","attack.primary.projectile");
    assert(primaryRef&&nativeChannelSection(*primaryRef,"Projectile / Swap")==mainSelection);
    auto* attachmentRef=data.Entry("weapons","AR-11 Arbitrator / underbarrel","attack.feed_primary.projectile");
    assert(attachmentRef&&nativeChannelSection(*attachmentRef,"Projectile / Underbarrel · Swap")==underbarrelSelection);
    assert(selectionControl("extended.ammo.slots")&&selectionControl("extended.ammo.third"));
    assert(!selectionControl("extended.ammo.supply")&&!selectionControl("projectile.velocity")&&!selectionControl("damage.programmable.standard_damage"));
    std::vector<std::string> order={"All fields","Factory ammunition / Swap","Factory alternate / Swap",
        "Factory ammunition / Flight","Ammunition / Main weapon","Handling / Underbarrel",
        "Handling / Main weapon","Ammunition / Underbarrel"};
    orderSections(order);
    assert(order[0]=="All fields"&&order[1]=="Handling / Underbarrel"&&order[2]=="Handling / Main weapon");
    assert(order[3]=="Ammunition / Main weapon"&&order[4]=="Ammunition / Underbarrel");
    assert(order[5]=="Factory ammunition / Swap"&&order[6]=="Factory ammunition / Flight");
    std::cout<<underbarrels<<" underbarrel and "<<alternates<<" factory-alternate catalog pages checked.\n";
    int primary=0,secondary=0,throwables=0,attachments=0,status=0;
    for(const auto& o:data.objects){
        if(!supported(o->category))continue;
        if(o->category=="primary")++primary;
        if(o->category=="secondary")++secondary;
        if(o->category=="throwables")++throwables;
        for(const auto* r:o->rows){
            if(begins(r->key,"attachment."))++attachments;
            if(r->pick=="status"||r->key.find(".status_")!=std::string::npos)++status;
        }
    }
    assert(primary>=56&&secondary>=25&&throwables>=23&&attachments>0&&status>0);
    std::cout<<"Weapon workspace: "<<primary<<" primary, "<<secondary<<" secondary, "<<throwables
             <<" throwable catalog objects; "<<attachments<<" attachment and "<<status<<" status rows.\n";
}
