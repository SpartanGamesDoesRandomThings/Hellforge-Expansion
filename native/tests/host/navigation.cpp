#include "json.h"
#include "catalog.h"
#include "ammo_ui.h"
#include "../../src/page_history.h"
#include "../../src/section_copy.h"
#include "../../src/shodan_metadata.h"
#include "../../src/shodan_record_controls.h"
// This translation unit uses the weapon-options descriptor. Keep the stub local:
// the separate apply harness already declares its own SDK fixture.
struct HfField {
    const char* component;
    uint32_t layout;
    uint16_t offset;
    uint16_t size;
    uint32_t type;
    uint32_t line;
};
#include "../../src/shodan_weapon_options.h"
#include "../../src/shodan_transfer_catalog.h"
#include "../../src/mission_uses.h"
#include "../../src/shodan_reload.h"
#include "../../src/settings_navigation.h"
#include "../../src/current_update.h"
#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstring>
#include <iostream>
#include <set>
#include <strings.h>
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
using std::string;
struct Page {const char* name;int first,count,category;};
struct Field {
    uint64_t ref;
    const char *label="",*key="",*component="",*help="";
    const catalog::Row* native=nullptr;
};
#include "../../src/search.inc"
#include <cmath>
using std::isfinite;
static catalog::Catalog nativeCatalog;
#include "../../src/preset_codec.inc"
static std::vector<Page> pages;
static std::vector<const char*> cats;
static std::vector<Field> fields={{0}};
namespace planets {static bool group(unsigned){return false;}}
#include "../../src/navigation.inc"
int main(int argc,char** argv){
    assert(argc==2);
    {
        using namespace shodan_transfer;
        std::string why;
        // Four options are attached at runtime. Simulate only the specific SDK
        // capabilities needed for this fixture, without touching the stock catalog.
        catalog::Catalog transfer;
        assert(catalog::Load(hfjson::Wide(argv[1]),&transfer,&why));
        shodan_weapon_options::fill(transfer,{},[](const std::string& component,uint64_t hash,unsigned offset,unsigned type,double& base){
            if(!hash)return false;
            base=1;
            return (component=="WeaponDataComponentData"&&offset==387&&type==HF_TYPE_U8)||
                   (component=="WeaponWindUpComponentData"&&(offset==0||offset==4)&&type==HF_TYPE_F32);
        });
        std::set<std::string> tested;
        auto checkRule=[&](const Rule& spec){
            assert(tested.insert(spec.stat).second&&savedRule(spec.stat)==&spec);
            for(const auto& row:transfer.rows){
                if(row.category!="weapons"||row.component!=spec.component||row.offset!=spec.offset)continue;
                Value v;v.hash=row.ref;v.stat=spec.stat;v.number=1;
                if(resolve(transfer,row.category,row.target,spec,v)==&row)return;
            }
            std::cerr<<"No matching weapon row for "<<spec.stat<<"\n";
            assert(false);
        };
        for(const auto& spec:transferRules)checkRule(spec);
        for(const auto& spec:transferRates)checkRule(spec);
        assert(tested.size()==108);
        std::cout<<"Checked "<<tested.size()<<" SHODAN saved stat IDs.\n";
    }
    using namespace settings_navigation;
    assert(shodan_metadata::sourceRound(3)=="12x25mm Full Metal Jacket");
    assert(shodan_metadata::sourceRound(0).empty());
    assert(shodan_metadata::find(shodan_metadata::weapons,0xA8A91EB54892B6B2ULL));
    assert(matchesItemWords({"source name"},"fixture","","","", "source name"));
    catalog::Object imported; imported.id="primary/test"; imported.category="primary";
    catalog::Row mapped; mapped.component="WeaponReloadComponentData"; mapped.ref=0xA8A91EB54892B6B2ULL;
    imported.rows.push_back(&mapped); shodan_metadata::annotate(imported);
    assert(imported.search.find("AR-11 Arbitrator")!=std::string::npos);
    assert(imported.sourceDetail.find("underbarrel shotgun")!=std::string::npos);
    assert(mapped.ref==0xA8A91EB54892B6B2ULL);
    catalog::Catalog recordFixture;
    recordFixture.build="25480438";
    auto record=std::make_unique<catalog::Object>();
    record->id="explosions/7";record->category="explosions";
    recordFixture.rows.emplace_back();
    auto& present=recordFixture.rows.back();
    present.object=record.get();present.component="ExplosionSettings";present.ref=7;
    present.offset=16;present.type=HF_TYPE_F32;present.label="Existing HFE radius";
    present.category="explosions";present.target="7";present.key="radius";
    record->rows.push_back(&present);
    recordFixture.objects.push_back(std::move(record));
    assert(shodan_record_controls::fill(recordFixture)==3);
    assert(recordFixture.objects.front()->rows.size()==4);
    assert(present.label=="Existing HFE radius");
    assert(recordFixture.Setting("ExplosionSettings",7,80));
    assert(shodan_record_controls::fill(recordFixture)==0);
    recordFixture.build="other";
    assert(shodan_record_controls::fill(recordFixture)==0);
    catalog::Catalog weaponFixture;weaponFixture.build="25480438";
    auto weapon=std::make_unique<catalog::Object>();
    weapon->name="AR-11 Arbitrator";weapon->category="primary";weapon->id="primary/ar11";
    weaponFixture.rows.emplace_back();auto& original=weaponFixture.rows.back();
    original.object=weapon.get();original.component="WeaponDataComponentData";original.ref=0xA8A91EB54892B6B2ULL;
    original.offset=104;original.type=HF_TYPE_F32;original.target=weapon->name;original.category="primary";original.key="sway";
    weapon->rows.push_back(&original);weaponFixture.objects.push_back(std::move(weapon));
    assert(shodan_weapon_options::fill(weaponFixture)==1);
    assert(shodan_weapon_options::fill(weaponFixture)==0);
    assert(weaponFixture.objects.front()->rows.back()->key=="shodan.weapon.one_handed");
    assert(weaponFixture.objects.front()->rows.back()->offset==196);
    assert(weaponFixture.objects.front()->rows.back()->ref==original.ref);
    assert(shodan_weapon_options::noiseFor(0,6,1)==10);
    assert(shodan_weapon_options::noiseFor(0,0,1)==0);
    assert(shodan_weapon_options::noiseFor(1,10,0)==7);
    assert(shodan_weapon_options::noiseFor(0,8,0)==8);
    assert(shodan_weapon_options::fill(weaponFixture,{},[](const char* c,uint64_t,unsigned o,unsigned,double& v){
        if(std::string(c)=="WeaponDataComponentData"&&o==387){v=1;return true;}
        if(std::string(c)=="WeaponDataComponentData"&&o==400){v=3;return true;}
        return false;
    })==2);
    assert(shodan_weapon_options::fill(weaponFixture,{},[](const char* c,uint64_t,unsigned o,unsigned,double& v){
        if(std::string(c)=="EquipmentComponentData"&&o==28){v=shodan_weapon_options::back;return true;}
        return false;
    })==1);
    const auto* holster=weaponFixture.objects.front()->rows.back();
    assert(holster->choice=="shodan_holster"&&holster->min<holster->max);
    assert(holster->options.size()==2&&holster->options[0].value==holster->max&&holster->options[1].value==holster->min);
    assert(shodan_weapon_options::fill(weaponFixture)==0);
    static_assert(sizeof(shodan_reload::references)/sizeof(shodan_reload::references[0])==42);
    const auto* rr=shodan_reload::field("WeaponReloadComponentData",0x006E44327BB953FEULL,56);
    assert(rr && shodan_reload::seconds(*rr,0)==2.75);
    assert(shodan_reload::seconds(*rr,2)==2*1.4604);
    assert(shodan_reload::describe(*rr,0).find("raw value 0")!=std::string::npos);
    assert(!shodan_reload::field("WeaponReloadComponentData",0x006E44327BB953FEULL,55));
    assert(!shodan_reload::field("Other",0x006E44327BB953FEULL,56));
    assert(!shodan_reload::find(0));
    std::set<std::uint64_t> reloadIds;unsigned scaled=0;
    for(const auto& ref:shodan_reload::references){assert(reloadIds.insert(ref.resource).second);assert(ref.animationSeconds>0);if(ref.fullReloadScale!=1)++scaled;}
    assert(scaled==6);
    section_copy::Clipboard clipboard;
    const section_copy::Key mass{"Vehicle","Mass","Physics",1,"kg"};
    const section_copy::Key speed{"Vehicle","Speed","Physics",1,"m/s"};
    double copied=0;
    clipboard.add(mass,2.5);assert(clipboard.get(mass,0,3,false,copied)&&copied==2.5);
    assert(!clipboard.get(mass,0,2,false,copied)&&!clipboard.get(mass,0,3,true,copied));
    assert(!clipboard.get(speed,0,3,false,copied));
    clipboard.add(mass,3);assert(!clipboard.get(mass,0,4,false,copied));
    clipboard.add(mass,4);assert(clipboard.empty());
    clipboard.clear();clipboard.add(mass,4);assert(clipboard.size()==1);
    // Reordered pages must resolve by exact catalog ID; missing and duplicate IDs fail closed.
    std::map<int,std::string> savedPages{{4,"primary/ar11"},{17,"secondary/p2"}};
    auto catalogKey=[](const auto& entry){return entry.second;};
    assert(page_history::uniquePage(savedPages,"primary/ar11",catalogKey)==4);
    savedPages={{23,"primary/ar11"},{4,"secondary/p2"}};
    assert(page_history::uniquePage(savedPages,"primary/ar11",catalogKey)==23);
    assert(page_history::uniquePage(savedPages,"missing",catalogKey)==-1);
    savedPages.emplace(9,"primary/ar11");
    assert(page_history::uniquePage(savedPages,"primary/ar11",catalogKey)==-1);
    assert(page_history::uniquePage(savedPages,"",catalogKey)==-1);
    assert(!page_history::validKey("broken\nkey"));
    assert(!page_history::validKey(std::string(1024,'a')));
    assert(!page_history::validKey(" trailing "));
    assert(page_history::validKey("primary/ar11"));
    page_history::History history;
    assert(history.back()==-1 && history.forward()==-1);
    history.visit(3);history.visit(3);history.visit(7);history.visit(8);
    assert(history.back()==7 && history.back()==3 && history.back()==-1);
    assert(history.forward()==7);history.visit(9);
    assert(!history.canForward() && history.back()==7 && history.forward()==9);
    history.clear();assert(!history.canBack() && !history.canForward());
    for(int i=0;i<140;++i)history.visit(i);
    int countHistory=0;while(history.canBack()){history.back();++countHistory;}assert(countHistory==127);
    assert(matchesItemWords({"E8F19A0AA958E46D"},"fixture","","","enemies/beamer_champion"));
    assert(!matchesItemWords({"E8F19A0AA958E46D"},"fixture","","","unknown/object"));
    assert(shodan_groups::fallback("Primary","AR-23 Liberator","")=="Assault Rifle");
    assert(shodan_groups::fallback("Primary","AR-23 Liberator","Existing HFE group")=="Existing HFE group");
    assert(shodan_groups::fallback("Primary","Unknown mod item","").empty());
    assert(shodan_groups::fallback("Secondary","AR-23 Liberator","").empty());
    assert(shodan_groups::fallback("Throwables","G-12 High Explosive","")=="Standard");
    static_assert(isSettingsPage(ModLibrary) && !isSettingsPage(WeaponProfile));
    static_assert(isSettingsPage(Update) && !isSettingsPage(3));
    static_assert(current_update::scroll(0,1)==0);
    constexpr int bottom=current_update::count-current_update::visible;
    static_assert(current_update::scroll(bottom,-1)==bottom);
    assert(std::strstr(current_update::title,"0.9.5"));
    assert(!std::strstr(current_update::title,"Prerelease"));
    assert(current_update::rows[0].heading);
    for(int i=0;i<current_update::count;++i){
        const auto& row=current_update::rows[i];
        assert(*row.text && std::strlen(row.text)<=84);
        if(row.heading)assert(i+1<current_update::count && !current_update::rows[i+1].heading);
        if(i<=bottom){
            assert(current_update::scroll(i,0)==i);
            if(i<bottom)assert(current_update::scroll(i,-1)>i);
            if(i>0)assert(current_update::scroll(i,1)<i);
        }
    }
    std::set<int> settingsIds;
    for(const auto& destination:destinations){
        assert(std::string(destination.title)!="History");
        assert((std::string(destination.title)=="Update")==(destination.id==Update));
        assert(settingsIds.insert(destination.id).second);
        assert(std::string(destination.title)!="Mod conflicts");
        assert(isSettingsPage(destination.id));
    }
    assert(settingsIds.count(ModLibrary)==1 && settingsIds.count(WeaponProfile)==0);
    assert(panelOnEnter(11,ModLibrary,LibraryPanel::Conflicts)==LibraryPanel::Inventory);
    assert(panelOnEnter(ModLibrary,ModLibrary,LibraryPanel::Conflicts)==LibraryPanel::Conflicts);
    assert(panelOnEnter(ModLibrary,2,LibraryPanel::Conflicts)==LibraryPanel::Conflicts);

    catalog::Catalog data;std::string why;
    assert(catalog::Load(hfjson::Wide(argv[1]),&data,&why));
    {
        assert(shodan_weapon_options::fill(data)==114);
        assert(shodan_weapon_options::fill(data)==0);
        std::map<string,unsigned> grips;
        unsigned limits=0,eagles=0;
        for(const auto& r:data.rows){
            if(shodan_weapon_options::grip(r)){
                assert(r.object && r.target==r.object->name && r.min==0 && r.max==1);
                assert(data.Entry(r.category,r.target,r.key)==&r);
                unsigned placements=0;
                for(const auto& group:r.object->page)for(const auto& part:group.parts)
                    placements+=std::count(part.rows.begin(),part.rows.end(),&r);
                assert(placements==1);
                ++grips[r.object->category];
            }
            if(mission_uses::supported(r)){
                ++limits;
                double n=-1;
                for(double value:{0.,1.,100.}){
                    auto saved=PresetEncode(&r,value);
                    assert(PresetValue(&r,r.key,saved,&n,&why)&&n==value);
                }
                assert(PresetValue(&r,r.key,hfjson::Value::MakeNumber(4294967295.,true),&n,&why)&&n==0);
                assert(!PresetValue(&r,r.key,hfjson::Value::MakeNumber(101,true),&n,&why));
            }
            if(r.key=="eagle.uses_per_rearm"){assert(!mission_uses::supported(r));++eagles;}
        }
        assert(grips.size()==3&&grips["primary"]==56&&grips["secondary"]==25&&grips["support"]==33);
        assert(limits==86&&eagles==8);
        auto shovelProbe=[](const char* c,uint64_t id,unsigned off,unsigned type,double& value){
            value=0;
            return string(c)=="EquipmentComponentData"&&id==0xE85E623F93F96FB3ULL&&off==196&&type==HF_TYPE_U8;
        };
        assert(shodan_weapon_options::fill(data,{},shovelProbe)==1);
        auto* shovel=data.Entry("weapons","CQC-72 Entrenchment Tool","shodan.weapon.one_handed");
        assert(shovel&&shodan_weapon_options::grip(*shovel)&&shovel->ref==0xE85E623F93F96FB3ULL);
        assert(shodan_weapon_options::fill(data,{},shovelProbe)==0);
        assert(mission_uses::encode(0)==4294967295.0 && mission_uses::display(4294967295.0)==0);
        for(int n=1;n<=100;++n)assert(mission_uses::encode(n)==n&&mission_uses::display(n)==n);
    }
    using namespace diver_workspace;
    assert(!isObject("helldiver/armor-perks"));
    assert(pageName("helldiver/armor-perks","Armor perks")=="Armor perks");
    assert(pageName("perks/example","Example")=="Example");
    for(const char* key:{"climb_height","climb_air","reach_ground","reach_air","climb_speed_reach",
                         "climb_interp","step_height","step_cooldown","vault_stamina"}){
        std::string id=std::string("extended.diver.")+key;
        Field f{0,"",id.c_str(),"","",nullptr};
        assert(std::string(section(id))=="Climbing & vaulting");
        assert(matchesField(f,"climbing") && matchesGlobalField(f,{"climbing"}));
    }
    assert(sectionRank("Climbing & vaulting")<sectionRank("Movement / Sliding"));
    assert(retiredPassive("passives.armor") && retiredPassive("passives.second"));
    assert(retiredPassive("extended.diver.passive_count") && retiredPassive("extended.diver.passive_14"));
    assert(retiredPassiveSaved("F8|||passives.armor") && retiredPassiveSaved("Helldiver|extended.diver.passive_1"));
    assert(!retiredPassive("extended.armor.passive") && retiredPassive("extended.armor.slot_1"));
    assert(retiredPassive("extended.armor.stack_count") && !retiredPassive("extended.armor.effect_stim_capacity"));
    assert(!retiredPassive("extended.diver.effect_movement_speed"));
    for(const auto& obj:data.objects){assert(obj->id!="helldiver/armor-perks");for(auto* row:obj->rows)assert(!retiredPassive(row->key));}
    assert(std::string(section("extended.diver.jog_decay"))=="Stamina");
    assert(std::string(section("extended.diver.short_power"))=="Movement / Aiming & throwing");
    assert(std::string(section("extended.armor.passive")).empty());
    int diverRows=0,zoneRows=0,climbCosts=0;
    int stalwart=0,meltagun=0,defensive=0;
    int supports=0,backpacks=0,statusFields=0;
    int vehiclePages=0,vehicleCallIns=0,vehicleRows=0,alternateRows=0;
    std::map<std::string,int> families;
    // Search must be case-insensitive, require all words, and match exact numeric references globally.
    assert(matchesItemWords({"STALWART","support"},"M-105 Stalwart","Stratagems","Support Weapons","stratagems/M-105 Stalwart"));
    assert(!matchesItemWords({"stalwart","primary"},"M-105 Stalwart","Stratagems","Support Weapons","stratagems/M-105 Stalwart"));
    assert(matchesItemWords({},"fixture","","",""));
    Field fixture{288,"Damage","test.key","ProjectileSettings","Stalwart shared help",nullptr};
    assert(matchesGlobalField(fixture,{"damage","projectilesettings"}));
    assert(matchesGlobalField(fixture,{"288"}) && matchesGlobalField(fixture,{"0x120"}));
    assert(!matchesGlobalField(fixture,{"28"}) && !matchesGlobalField(fixture,{"0x12"}));
    assert(!matchesGlobalField(fixture,{"stalwart"}));
    assert(matchesField(fixture,"stalwart")); // local help search is deliberately broader
    int haltPrimary=0,haltAlternate=0,autocannon=0,recoilless=0,airburst=0,bindings=0,primary=0;
    for(const auto& object:data.objects)for(auto row:object->rows){
        auto role=ammo_ui::role(*row);
        if(role==ammo_ui::Role::Primary)++primary;
        if(role==ammo_ui::Role::Binding){++bindings;assert(!ammo_ui::factoryId(*row));}
        if(object->name=="SG-20 Halt"){
            if(role==ammo_ui::Role::Primary){assert(ammo_ui::factoryId(*row)==183 && ammo_ui::namedRound(*row)=="Flechette");++haltPrimary;}
            if(role==ammo_ui::Role::Alternate){assert(ammo_ui::factoryId(*row)==191 && ammo_ui::namedRound(*row)=="Stun");++haltAlternate;}
        }
        if(role==ammo_ui::Role::Alternate && object->name=="AC-8 Autocannon"){assert(ammo_ui::factoryId(*row)==284);++autocannon;}
        if(role==ammo_ui::Role::Alternate && object->name=="GR-8 Recoilless Rifle"){assert(ammo_ui::factoryId(*row)==36);++recoilless;}
        if(role==ammo_ui::Role::Alternate && object->name=="RL-77 Airburst Rocket Launcher"){assert(ammo_ui::factoryId(*row)==96);++airburst;}
        if(object->name=="SG-8 Punisher")assert(role!=ammo_ui::Role::Alternate);
    }
    assert(haltPrimary==1 && haltAlternate==1 && autocannon && recoilless && airburst && bindings && primary>40);
    assert(ammo_ui::bindingKey("extended.ProjectileWeaponComponentData.weapon_function_projectile_type"));
    int count=0;for(auto& nav:data.navs){
        cats={nav.label.c_str()};
        for(auto* obj:data.Of(nav.id)){
            pages={{obj->name.c_str(),0,1,0}};pageObjects[0]=obj;
            auto route=routeOf(0);assert(route.area>=0 && route.area<9 && !route.sub.empty());
            if(isObject(obj->id)){
                for(auto* row:obj->rows){
                    auto group=std::string(section(row->key,obj->id));
                    assert(!group.empty() && group!="Other Helldiver settings");
                    ++diverRows;
                    if(row->key.find(":zone.")!=std::string::npos){assert(group=="Health / Armor zones");++zoneRows;}
                    if(row->key=="helldiver.stamina.cost_climb"){
                        assert(group=="Climbing & vaulting");++climbCosts;
                        Field f{row->ref,row->label.c_str(),row->key.c_str(),"","",row};
                        assert(matchesGlobalField(f,{"climbing"}));
                    }
                }
            }
            if(support_equipment::isCallIn(*obj)){
                assert(route.area==2);
                assert(support_equipment::profile(obj->name));
                assert(!support_equipment::description(*obj).empty());
                assert(route.group==support_equipment::group(*obj));
                assert(route.sub==(obj->category=="support"?"Support Weapons":"Backpacks"));
                if(obj->category=="support")++supports;else ++backpacks;
                for(const auto* row:obj->rows)if(support_equipment::statusField(*row)){
                    ++statusFields;
                    assert(support_equipment::section(*row,"Damage").find("Status effects")!=std::string::npos);
                    assert(!support_equipment::fieldHelp(*row).empty());
                }
            }else if(obj->category=="support")assert(route.area==1);
            if(obj->id=="weapons/AR-23 Liberator")assert(route.area==1 && route.sub=="Primary" && route.group=="Assault Rifle");
            if(obj->faction=="terminids" && obj->category=="terminids")assert(route.area==5);
            if(obj->id.rfind("stratagems/",0)==0)assert(route.area==2);
            if(obj->category=="defensive"){
                ++defensive;assert(route.area==2 && route.sub=="Defensive");
                assert(route.group==defensiveGroup(obj->name,obj->subtitle));
                assert(defensiveGroupRank(route.group)<4);
                assert(matchesItemWords({route.group},obj->name.c_str(),workspaces[route.area],route.group,obj->id));
                if(obj->name=="FX-12 Shield Generator Relay")assert(route.group=="Shield generators");
            }
            if(obj->id=="stratagems/M-105 Stalwart")assert(route.sub=="Support Weapons");
            if(obj->id=="stratagems/EXO-45 Patriot Exosuit")assert(route.group=="Mechs");
            if(obj->id=="stratagems/TD-220 Bastion MK XVI")assert(route.group=="Tanks");
            if(obj->id=="stratagems/M-102 Gunner FRV")assert(route.group=="FRVs");
            if(obj->id=="stratagems/Resupply")assert(route.sub=="Mission support");
            if(obj->category=="perks")assert(route.area==3 && route.sub=="Extra armor passives");
            if(obj->category=="secondary" && obj->subtitle=="Melee")assert(route.area==1 && route.sub=="Melee");
            if(obj->id.rfind("vehicles/",0)==0)assert(route.area==2 && route.sub=="Vehicle call-ins");
            if(obj->category=="vehicles"){
                ++vehiclePages;++families[route.group];
                assert(route.area==2 && route.sub=="Vehicle call-ins");
                std::set<std::string> slots,identities;
                bool health=false,motion=false,zones=false,callIn=false;
                for(const auto* r:obj->rows)if(r->choice=="mount")slots.insert(r->key);
                for(const auto& group:obj->page)for(const auto& part:group.parts)for(const auto* r:part.rows){
                    ++vehicleRows;
                    assert(identities.insert(r->category+"|"+r->target+"|"+r->key).second);
                    auto raw=group.title+(part.title.empty()||part.title==group.title?"":" / "+part.title);
                    auto section=vehicle_ui::section(raw,r->key,r->component);
                    assert(!section.empty());
                    if(!r->mountSlot.empty())assert(slots.count(r->mountSlot));
                    if(r->key=="function_ammo.projectile"){
                        ++alternateRows;assert(section.find(" / Factory alternate")!=std::string::npos);
                    }
                    if(obj->name=="TD-110 Maelstrom" && r->target==obj->name+" / slot_4")
                        assert(r->mountSlot=="mount.slot_4");
                    health|=section=="Health & Armor";motion|=section=="Mobility and handling";
                    zones|=section.find("Armor zones / ")==0;callIn|=section=="Call-in";
                }
                assert(health&&motion&&zones&&!slots.empty());
                assert(callIn==(obj->id.rfind("stratagems/",0)==0));
                if(callIn)++vehicleCallIns;
            }
            bool match=matchesItemWords({"stalwart"},obj->name.c_str(),workspaces[route.area],route.sub,obj->id);
            if(obj->name=="M-105 Stalwart"){assert(match);++stalwart;}
            if(obj->name=="40-K Meltagun"){
                assert(!match);++meltagun;
                for(auto row:obj->rows){
                    Field f{row->ref,row->label.c_str(),row->key.c_str(),"","Shared with Stalwart",row};
                    assert(!matchesGlobalField(f,{"stalwart"}));
                }
            }
            ++count;
        }
    }
    catalog::Object added;added.id="mod/test";added.category="support";added.registeredCallIn=true;
    cats={"Support Weapons"};pages={{"Registered call-in",0,1,0}};pageObjects[0]=&added;
    assert(routeOf(0).area==2 && routeOf(0).sub=="Support Weapons");
    assert(stalwart && meltagun && defensive==18);
    assert(defensiveGroupRank("Sentries")<defensiveGroupRank("Emplacements"));
    assert(defensiveGroupRank("Emplacements")<defensiveGroupRank("Minefields"));
    assert(defensiveGroupRank("Minefields")<defensiveGroupRank("Shield generators"));
    assert(stalwart && meltagun);
    assert(diverRows>=66 && zoneRows==30 && climbCosts==1);
    assert(routeOf(0).group=="Other support weapons");
    added.name="CQC-20 Breaching Hammer";
    assert(routeOf(0).group=="Melee");
    added.name="GR-8 Recoilless Rifle";
    assert(routeOf(0).group=="Backpack-fed weapons");
    added.name="MLS-4X Commando";
    assert(routeOf(0).group=="Expendables");
    assert(stalwart && meltagun);
    assert(supports==33 && backpacks==13 && statusFields>0);
    added.group="Backpack-fed weapons";
    assert(routeOf(0).group=="Backpack-fed weapons");
    catalog::Row status;status.object=&added;status.slot=1;status.slots="damage.primary.";status.pick="status";
    status.verified=true;status.unverified=true;status.shared=true;
    assert(support_equipment::evidence(status).find("Unverified in game")==0);
    assert(support_equipment::section(status,"Factory ammunition / Direct hit")=="Factory ammunition / Direct hit / Status effects");
    status.pick="";status.key="damage.primary.status_1_strength";
    assert(support_equipment::statusField(status));
    assert(support_equipment::fieldHelp(status).find("strength")!=std::string::npos);
    added.registeredCallIn=false;
    assert(support_equipment::section(status,"Damage")=="Damage");
    assert(routeOf(0).sub=="Field pickups");
    assert(vehiclePages==11 && vehicleCallIns==9 && vehicleRows==2472 && alternateRows==2);
    assert(families["Mechs"]==4 && families["Tanks"]==2 && families["FRVs"]==4 && families["Other vehicles"]==1);
    assert(vehicleClass("exo-99 test")== "Mechs");
    assert(vehicle_ui::familyRank("Mechs")<vehicle_ui::familyRank("Tanks"));
    assert(vehicle_ui::section("Damage Zones / Front left wheel tire","zone.health","HealthComponentData")=="Armor zones / Mobility");
    assert(vehicle_ui::section("Weapon · Cannon / Swap · Programmable ammo","function_ammo.projectile","ProjectileWeaponComponentData")=="Cannon / Factory alternate");
    std::cout<<vehiclePages<<" vehicle pages, "<<vehicleRows<<" vehicle rows and "<<alternateRows<<" factory alternate mappings checked.\n";
    assert(count>=3400 && naturalLess("D2","D10") && !naturalLess("D11","D1"));
    std::cout<<count<<" catalog object routes checked.\n";
}
