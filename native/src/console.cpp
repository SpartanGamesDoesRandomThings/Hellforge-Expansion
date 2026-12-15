#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include "hellforge_mod.h"
#include <windows.h>
#include <xinput.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

#include <set>
#include <map>
#include <mutex>
#include <filesystem>
#include <optional>
#include <deque>
#include <vector>
#include <atomic>
#include "state.h"
#include "armor_effect_profiles.h"
#include "armor_share.h"
#include "effect_tuner.h"
#include "stage_field_validation.h"
#include "catalog.h"
#include "faction_pages.h"
#include "weapon_workspace.h"
#include "click_selection.h"
#include "settings_navigation.h"
#include "current_update.h"
#include "page_history.h"
#include "section_copy.h"
#include "shodan_reload.h"
#include "support_equipment.h"
#include "support_ammo.h"
#include "ammo_ui.h"
#include "planets.h"
#include "war.h"
const char* cameraStatus();
extern std::atomic<bool> fpRequested, unrestrictedBeacons;
extern std::atomic<bool> shipActionTraceRequested;
void startShipActionTrace(unsigned);
std::string shipActionTraceSummary();
extern std::atomic<int> eyeCentimeters,heightCentimeters,vehicleViews;
extern std::atomic<bool> faceCamera;
static std::atomic<unsigned> fpKey{};
static bool capturingFpv=false;
int basePassiveFor(const char*);
bool readPassiveNumber(const char*,uint64_t,unsigned,double&);
hfjson::Value armorEffectReport();
void resetArmorResearchInterval();
unsigned armorPassiveSyncStatus();
bool ammo_use(const char*,uint32_t);
uint32_t ammo_selected_projectile();
uint32_t ammo_last_override();
void ammo_rate_changed(uint64_t);
void refreshAppliedFields();
void queueDiverScale(float,bool);
const char* diverScaleStatus();
void ammo_advance();void ammo_advance_standard();
bool knockbackOn();void setKnockback(bool);const char* knockbackStatus();
bool godModeOn();void setGodMode(bool);static std::atomic<bool> masterAmmo{};
static bool masterAmmoOn(){return masterAmmo.load();}
static void setMasterAmmo(bool value){masterAmmo=value;}
static bool coverHud=false; // Legacy opaque-background preference; does not control native HUD.
static bool tacticalMinimap=false;
int init_gameplay(const HfApi*, HfMod*);
struct Choice {double value;const char* label;};
#define options builtinOptions
#include "menu_data.inc"
#undef options
static std::vector<Choice> options(std::begin(builtinOptions),std::end(builtinOptions));
typedef struct {const char *label,*component; uint64_t ref; unsigned offset,type; double low,high; const char *help; unsigned shared;const char* target;const char* key;double base;int options,count;const char* timing;const catalog::Row* native;const char* section;} Field;
typedef struct {const char *name; int first,count,category;} Page;
#define fields builtinFields
#define pages builtinPages
#define cats builtinCats
#include "catalog.inc"
#undef fields
#undef pages
#undef cats
static std::vector<Field> fields(std::begin(builtinFields),std::end(builtinFields));
static std::vector<Page> pages(std::begin(builtinPages),std::end(builtinPages));
static std::vector<const char*> cats(std::begin(builtinCats),std::end(builtinCats));

static std::vector<int> filtered;

#define COUNT(a) ((int)(sizeof(a)/sizeof((a)[0])))
#define PAPER HF_RGBA(241,239,243,255)
static const unsigned themeColors[]={HF_RGBA(254,0,0,255),HF_RGBA(42,181,255,255),HF_RGBA(246,177,46,255),HF_RGBA(164,108,255,255),HF_RGBA(43,206,148,255)};
static int theme=0;
#define ACCENT themeColors[theme]
#define DARK HF_RGBA(32,32,39,255)
static const HfApi *api;
static HfMod *owner;
static std::atomic<bool> timerWanted{false};
static std::atomic<int> timerStatus{0};
static void timerTick(HfMod* mod,float,void*){
    static bool attempted=false,applied=false;static ULONGLONG retry=0;
    if(api->game_state(mod)!=HF_STATE_MISSION){attempted=applied=false;retry=0;timerStatus=0;return;}
    bool want=timerWanted.load();
    if(want==applied){attempted=false;return;}
    auto now=GetTickCount64();if(attempted&&now<retry)return;
    HfSession context{};api->session(mod,&context);if(context.role==HF_SESSION_JOINER){timerStatus=-1;return;}
    attempted=true;retry=now+5000;int result=api->freeze_mission_timer(mod,want);
    if(result==HF_ACT_DONE){applied=want;attempted=false;timerStatus=want?1:0;}
    else timerStatus=-1;
}
static int page,firstPage,firstField,selected,editing,searching,matches;
static std::string choiceQuery;
static bool choiceFocus=false;
static char search[48],number[48],message[192];
static wchar_t pref[MAX_PATH];

static std::wstring stockFolder;
static bool stockAttempted;
static int category,tab,scrollDoc,choiceTop,picking,choiceCursor=-1;static std::atomic<int> hoverEnabled{1};
static auto libraryPanel=settings_navigation::LibraryPanel::Inventory;
static std::map<std::string,double> edits;
static std::set<std::string> released;
static std::map<std::string,int> lookup;
struct Draft { int index; double value; bool reset; };
static std::map<std::string,Draft> pending;
static std::map<std::string,std::string> privateHelp;
static std::wstring ownFolder;
#include "session_capture.h"
#include "session_export.h"
static hfecapture::Journal sessionCapture(hfecapture::eventCapacity);
void recordMovementOutcome(const char* key,double requested,const MovementReadback& sample){
    if(!sessionCapture.active())return;
    const auto status=hfe::movementStatus(sample,requested);
    // The observation is a component sample, not a measured movement speed.
    std::optional<double> observed;
    if(sample.available)observed=sample.current;
    else if(sample.templateKnown)observed=sample.templateValue;
    sessionCapture.record("movement_readback",std::string("Helldiver|")+key,key,
                          hfe::movementStatusText(status),requested,{},observed);
}
static std::deque<std::string> outcomes;
static void outcome(const std::string& s){if(outcomes.size()==100)outcomes.pop_front();outcomes.push_back(s);}

static int hoverNow,previousHover;
static const Field* hoverField;
#include "stock.inc"
#include "detail_help.inc"
static std::atomic<int> playPending{};
#include "native_audio.inc"
static std::string identity(const Field& f){
    if(!strcmp(f.component,"PlanetEnemy")||!strcmp(f.component,"WarEffect"))return std::string(f.component)+"|"+std::to_string(f.ref)+"|"+f.key;
    if(faction_batch::isControl(f))return std::string(f.target)+"|"+f.label;
    if(f.native)return "F8|"+f.native->category+"|"+f.native->target+"|"+f.native->key;
    if(f.target)return std::string(f.target)+"|"+f.key;
    return std::string(f.component)+"|"+std::to_string(f.ref)+"|"+std::to_string(f.offset);
}
static bool planetary(const Field& f){return !strcmp(f.component,"PlanetEnemy")||!strcmp(f.component,"WarEffect");}
#include "vehicle_ui.h"
#include "diver_workspace.h"
static std::string rawSectionName(const Field& f){
    std::string key=f.key?f.key:"";
    if(f.native && f.native->object && f.native->object->category=="vehicles")return vehicle_ui::section(f.section?f.section:"",key,f.component?f.component:"");
    if(const char* diver=diver_workspace::section(key,f.native&&f.native->object?f.native->object->id:"");*diver)return diver;
    if(armor_effect_profiles::isKey(key)){
        if(f.section&&*f.section)return f.section;
        return "Additional armor effects";
    }
    if(key.rfind("extended.armor.",0)==0 && key!="extended.armor.weight")return "Armor passives";
    if(!f.native && f.section && *f.section)return f.section;
    if(key=="extended.ammo.supply")return "Ammunition";
    if(key==spray_profiles::referenceKey||key==spray_profiles::countKey||spray_profiles::isSlot(key)){
        const char* target=f.native?f.native->target.c_str():f.target;
        return weapon_workspace::selectionSection(target&&weapon_workspace::underbarrelTarget(target));
    }
    if(key=="extended.ProjectileWeaponComponentData.weapon_function_projectile_type")return "Weapon-function bindings";
    if(f.native){
        const auto& obj=*f.native->object;
        bool flame=obj.name.find("Flamethrower")!=std::string::npos || obj.name.find("Torcher")!=std::string::npos || obj.name.find("Crisper")!=std::string::npos;
        std::string section=f.section;
        const auto ammoRole=ammo_ui::role(*f.native);
        if(ammo_ui::factory(ammoRole)){
            static const auto supported=[](){
                std::set<std::string> names;
                for(const auto& row:builtinFields)
                    if(row.target && row.key && !strcmp(row.key,"extended.ammo.third"))names.insert(row.target);
                return names;
            }();
            if(supported.count(obj.name))return weapon_workspace::mainSelection;
        }
        if(ammoRole==ammo_ui::Role::Binding)return "Weapon-function bindings";
        auto channel=weapon_workspace::nativeChannelSection(*f.native,section);
        if(!channel.empty())return channel;
        if(flame && section.rfind("Damage",0)==0)return "Flame stream / Damage and effects";
        if(obj.category=="throwables" && section.rfind("Projectile",0)==0){
            auto split=section.find(" / ");
            return "Factory ammunition / "+(split==std::string::npos?std::string("Projectile"):section.substr(split+3));
        }
    }
    if(!f.native && weapon_workspace::selectionControl(key))
        return weapon_workspace::selectionSection(f.target&&weapon_workspace::underbarrelTarget(f.target));
    if(key=="function_ammo.projectile")return "Weapon-function bindings";
    if(key=="attack.primary.projectile")return "Factory ammunition / Projectile";
    if(key=="stratagem.rearm_pool" || key=="extended.StratagemDefinition.linked_type")return "Loadout companions";
    if(key.rfind("extended.booster.",0)==0)return "Added boosters";
    if(key.rfind("extended.ammo.",0)==0 || key.find("weapon_function")!=std::string::npos ||
       key.find("programmable")!=std::string::npos || key=="function_ammo.projectile")return "Programmable ammunition";
    if(key=="extended.armor.weight")return "Armor class";
    if(key.rfind("extended.assist.",0)==0)return "Reload assistance";
    if(key=="extended.camera.forward")return "Camera position";
    if(key=="extended.timer.pause")return "Mission countdown";
    if(f.native){
        std::string title=f.section;
        if(title.rfind("Handling / Fire / ",0)==0)return title.substr(18);
        for(size_t pos=0;(pos=title.find(" / ",pos))!=std::string::npos;){
            auto last=title.rfind(" / ",pos?pos-1:0);size_t left=last==std::string::npos?0:last+3;
            auto end=title.find(" / ",pos+3);
            if(title.substr(left,pos-left)==title.substr(pos+3,end==std::string::npos?end:end-pos-3)){title.erase(pos,3+pos-left);}
            else pos+=3;
        }
        for(const auto& pair:{std::make_pair("Weapon · Left gun","Left arm"),std::make_pair("Weapon · Right gun","Right arm"),
                              std::make_pair("Damage Zones","Armor zones")})
            if(title.rfind(pair.first,0)==0)return pair.second+title.substr(strlen(pair.first));
        return title;
    }
    if(!strcmp(f.component,"WarEffect"))return "War effects";
    if(!strcmp(f.component,"PlanetEnemy")){
        if(!strcmp(f.key,"hulks"))return "Automaton spawns";
        if(!strcmp(f.key,"devastators"))return "Automaton spawns";
        if(!strcmp(f.key,"tanks"))return "Automaton spawns";
        if(!strcmp(f.key,"berserkers"))return "Automaton spawns";
        if(!strcmp(f.key,"factory-striders"))return "Automaton spawns";
        if(!strcmp(f.key,"war-striders"))return "Automaton spawns";
        if(!strcmp(f.key,"gunships"))return "Automaton spawns";
        if(!strcmp(f.key,"troopers"))return "Automaton spawns";
        if(!strcmp(f.key,"chargers"))return "Terminid spawns";
        if(!strcmp(f.key,"bile-titans"))return "Terminid spawns";
        if(!strcmp(f.key,"impalers"))return "Terminid spawns";
        if(!strcmp(f.key,"stalkers"))return "Terminid spawns";
        if(!strcmp(f.key,"spewers"))return "Terminid spawns";
        if(!strcmp(f.key,"commanders"))return "Terminid spawns";
        if(!strcmp(f.key,"hunters"))return "Terminid spawns";
        if(!strcmp(f.key,"warriors"))return "Terminid spawns";
        if(!strcmp(f.key,"scavengers"))return "Terminid spawns";
        if(!strcmp(f.key,"shriekers"))return "Terminid spawns";
        if(!strcmp(f.key,"harvesters"))return "Illuminate spawns";
        if(!strcmp(f.key,"overseers"))return "Illuminate spawns";
        if(!strcmp(f.key,"watchers"))return "Illuminate spawns";
        if(!strcmp(f.key,"fleshmobs"))return "Illuminate spawns";
        if(!strcmp(f.key,"leviathans"))return "Illuminate spawns";
        if(!strcmp(f.key,"stingrays"))return "Illuminate spawns";
        if(!strcmp(f.key,"exomechs"))return "Illuminate spawns";
        if(!strcmp(f.key,"body-horror"))return "Illuminate spawns";
        if(!strcmp(f.key,"obtruders"))return "Illuminate spawns";
        if(!strcmp(f.key,"voteless"))return "Illuminate spawns";
        return "Enemy spawns";
    }
    std::string c=f.component;
    if(f.target){
        if(strstr(f.key,"extended.ammo."))return "Programmable ammunition";
        if(strstr(f.key,"extended.beacon."))return "Beacon landing";
        return "Expansion tuners";
    }
    if(f.key && (strstr(f.key,"weapon_function")||strstr(f.key,"programmable")))return "Programmable ammunition";
    if(c=="ProjectileSettings")return "Shared projectile";
    if(c=="DamageInfo")return "Damage";
    if(c=="PassiveModifier")return "Passive effects";
    if(c.size()>13 && c.compare(c.size()-13,13,"ComponentData")==0)c.resize(c.size()-13);
    std::string name;
    for(size_t i=0;i<c.size();i++){
        if(i && isupper((unsigned char)c[i]) && islower((unsigned char)c[i-1]))name+=' ';
        name+=c[i];
    }
    return name.empty()?"General":name;
}
static std::string sectionName(const Field& f){
    if(f.native && (f.native->key=="shodan.weapon.slot"||f.native->key=="shodan.weapon.one_handed"))return "Weapon slot & grip";
    if(f.native && f.native->object && f.native->object->category=="defensive")return f.section;
    auto name=rawSectionName(f);
    if(f.native && f.native->object && weapon_workspace::supported(f.native->object->category))
        return weapon_workspace::section(name,f.key?f.key:"",f.native->pick);
    return f.native?support_equipment::section(*f.native,name):name;
}
#include "studio_flow.inc"
static std::string devSerialize();
static bool replaceOnKey=false, wheelEdited=false;
static int arranged=-2,section=-1;
static bool tunerJump=false;
static std::vector<std::string> sections;
static std::vector<int> shown;
static std::string fieldQuery;static bool typingField=false;
static int ammoSetting(const char* weapon,const char* setting,int fallback){
    auto it=pending.find(std::string(weapon)+"|"+setting);
    if(it!=pending.end())return it->second.reset?fallback:(int)it->second.value;
    double value=fallback;read_tuning(weapon,setting,&value);return (int)value;
}
static int spraySlots(const char* target){
    return std::clamp(ammoSetting(target,spray_profiles::countKey,spray_profiles::defaultSlots),0,spray_profiles::maxSlots);
}
static int addedAmmoSlots(const char* target){
    auto it=lookup.find(std::string(target)+"|extended.ammo.slots");
    return ammoSetting(target,"extended.ammo.slots",it==lookup.end()?2:(int)fields[it->second].base);
}
#include "search.inc"
static unsigned paneRevision=0;
static void arrange(){
    ++paneRevision;
    if(page<0){arranged=-2;return;}
    if(arranged!=page){
        arranged=page;fieldQuery.clear();typingField=false;sections.clear();section=-1;
        for(int i=0;i<pages[page].count;i++){
            auto name=sectionName(fields[pages[page].first+i]);
            if(std::find(sections.begin(),sections.end(),name)==sections.end())sections.push_back(name);
        }
        bool vehicle=false,weaponPage=false,organizedStratagemPage=false;
        for(int i=0;i<pages[page].count;++i){
            const auto* r=fields[pages[page].first+i].native;
            if(!r||!r->object)continue;
            vehicle=vehicle||r->object->category=="vehicles";
            weaponPage=weaponPage||weapon_workspace::supported(r->object->category)||weapon_workspace::weaponCategory(r->object->category);
            organizedStratagemPage=organizedStratagemPage||r->object->category=="offensive"||r->object->category=="defensive";
        }
        if(!strcmp(pages[page].name,"Helldiver"))std::stable_sort(sections.begin(),sections.end(),[](const auto& a,const auto& b){
            return diver_workspace::sectionRank(a)<diver_workspace::sectionRank(b);
        });
        if(weaponPage)weapon_workspace::orderSections(sections,0);
        if(vehicle)std::stable_sort(sections.begin(),sections.end(),[](const auto& a,const auto& b){return vehicle_ui::sectionRank(a)<vehicle_ui::sectionRank(b);});
        else if(!organizedStratagemPage&&!weaponPage)for(const char* priority:{"Programmable ammunition","Loadout companions","Added boosters"}){
            auto it=std::find(sections.begin(),sections.end(),priority);
            if(it!=sections.end())std::rotate(sections.begin(),it,it+1);
        }
    }
    std::string current=section>=0&&section<(int)sections.size()?sections[section]:std::string();
    sections=flowList("stat sections/"+std::string(pages[page].name),std::move(sections));
    // Keep the primary picker above all donor headings, even with a saved layout.
    auto primary=std::find(sections.begin(),sections.end(),"Armor passives");
    if(primary!=sections.end())std::rotate(sections.begin(),primary,primary+1);
    auto equipment=std::find(sections.begin(),sections.end(),"Weapon slot & grip");
    if(equipment!=sections.end())std::rotate(sections.begin(),equipment,equipment+1);
    auto currentSection=std::find(sections.begin(),sections.end(),current);
    section=currentSection!=sections.end()?int(currentSection-sections.begin()):-1;
    shown.clear();
    for(int i=0;i<pages[page].count;i++){
        auto& f=fields[pages[page].first+i];
        if(f.target && !strcmp(f.key,"extended.ammo.firstExtra") &&
           !addedAmmoSlots(f.target))continue;
        if(f.target&&(!strcmp(f.key,"extended.ammo.third")||!strcmp(f.key,"extended.ammo.fourth"))&&
           addedAmmoSlots(f.target)<(!strcmp(f.key,"extended.ammo.third")?2:3))continue;
        if(f.target && spray_profiles::isSlot(f.key) && !spray_profiles::visibleSlot(f.key,spraySlots(f.target)))continue;
        if(matchesField(f,fieldQuery)||(!fieldQuery.empty()&&containsQuery(sectionName(f).c_str(),fieldQuery)))shown.push_back(i);
    }
    std::map<std::string,int> groupOrder;
    for(size_t i=0;i<sections.size();++i)groupOrder[sections[i]]=(int)i;
    auto order=[&](int i){
        const Field& f=fields[pages[page].first+i];
        auto name=sectionName(f);
        int rank=0;
        if(name=="Weapon slot & grip"&&f.native)rank=f.native->key=="shodan.weapon.slot"?0:1;
        if(!strcmp(pages[page].name,"Helldiver") && f.key)rank=diver_workspace::fieldRank(f.key);
        if(name=="Armor passives" && f.key)rank=!strcmp(f.key,"extended.armor.passive")?0:1;
        if(name=="Programmable ammunition"||name==weapon_workspace::mainSelection||name==weapon_workspace::underbarrelSelection){
            const char* keys[]={"attack.primary.projectile","function_ammo.projectile","extended.ammo.slots","extended.ProjectileWeaponComponentData.weapon_function_projectile_type","extended.ammo.firstExtra","extended.ammo.third","extended.ammo.fourth"};
            rank=COUNT(keys);
            if(f.key&&weapon_workspace::selectionReference(f.key))rank=0;
            for(int n=0;n<COUNT(keys);++n)if(f.key && !strcmp(f.key,keys[n])){rank=n;break;}
            if(f.key && std::string(f.key)==spray_profiles::referenceKey)rank=0;
            else if(f.key && std::string(f.key)==spray_profiles::countKey)rank=3;
            else if(f.key && spray_profiles::isSlot(f.key))rank=6+spray_profiles::slotNumber(f.key);
            if(f.native && ammo_ui::factory(ammo_ui::role(*f.native)))rank=ammo_ui::role(*f.native)==ammo_ui::Role::Primary?0:1;
        }
        return std::make_pair(groupOrder.at(name),rank);
    };
    std::stable_sort(shown.begin(),shown.end(),[&](int a,int b){
        return order(a)<order(b);
    });
    for(auto first=shown.begin();first!=shown.end();){
        auto name=sectionName(fields[pages[page].first+*first]);auto end=first+1;
        while(end!=shown.end() && sectionName(fields[pages[page].first+*end])==name)++end;
        std::vector<int> group(first,end);
        placeInOrder("fields/"+std::string(pages[page].name)+"/"+name,group,[&](int i){return identity(fields[pages[page].first+i]);});
        std::copy(group.begin(),group.end(),first);first=end;
    }
    selected=shown.empty()?0:shown.front();firstField=editing=picking=0;tunerJump=true;
    if(section<0&&!shown.empty()){
        auto it=std::find(sections.begin(),sections.end(),sectionName(fields[pages[page].first+shown.front()]));
        if(it!=sections.end())section=int(it-sections.begin());
    }
}
enum class ExpansionPanel{Gameplay,Reload,Camera,ShipMovement,Minimap};
static ExpansionPanel expansionPanel=ExpansionPanel::Gameplay;
static bool followHover=true,rememberNavigation=true;
#include "navigation.inc"
static std::map<int,std::string> spawnSearch;
static const char* itemMetadata(int index,const catalog::Object& object){
    if(spawn_pages::record(object)){
        auto it=spawnSearch.find(index);
        if(it!=spawnSearch.end())return it->second.c_str();
    }
    return object.search.c_str();
}
static std::vector<Route> pageRoutes;
static page_history::History browseHistory;
static section_copy::Clipboard vehicleClipboard;
static std::string vehicleClipboardSection;
static int vehicleClipboardPage=-1;
static std::map<int,std::string> lastGroup;
static std::map<std::pair<int,std::string>,int> lastItem;
static std::vector<std::string> subgroups[COUNT(workspaces)];
static void indexRoutes(){
    browseHistory.clear();vehicleClipboard.clear();vehicleClipboardSection.clear();vehicleClipboardPage=-1;pageRoutes.clear();for(auto& v:subgroups)v.clear();
    for(int i=0;i<(int)pages.size();i++){auto r=routeOf(i);
        if(r.area==3&&r.sub=="Armor sets")
            r.group=armor_share::label(armor_share::weightOf(pages[i].name));
        pageRoutes.push_back(r);if(r.sub=="Reload assistance")continue;auto& v=subgroups[r.area];
        if(std::find(v.begin(),v.end(),r.sub)==v.end())v.emplace_back(r.sub);}
    for(auto& v:subgroups)std::sort(v.begin(),v.end());
    const std::map<int,std::vector<std::string>> priority={
        {1,{"Primary","Secondary","Throwables","Melee","Special","Field pickups","Reload assistance"}},
        {2,{"Support Weapons","Backpacks","Offensive","Defensive","Vehicle call-ins","Mission support","Stratagems","Beacons"}},
        {3,{"Armor sets","Extra armor passives","Boosters"}},
        {4,{"Mechs","Tanks","FRVs","Other vehicles"}},
        {5,{"Terminids","Automatons","Illuminate","Terminid Spawns","Automaton Spawns","Illuminate Spawns","SEAF Spawns","Other Spawns","Other Entities","Enemies","Structures"}},
        {6,{"Mission Difficulty","Difficulty","Mission","Timer","Planets","Demolition Templates"}}
    };
    for(const auto& entry:priority){
        const auto& order=entry.second;
        auto rank=[&](const std::string& name){return std::find(order.begin(),order.end(),name);};
        auto& groups=subgroups[entry.first];
        std::stable_sort(groups.begin(),groups.end(),[&](const auto& a,const auto& b){return rank(a)<rank(b);});
    }
    if(subgroups[area].empty()){
        for(const auto& r:pageRoutes)if(!subgroups[r.area].empty()){area=r.area;break;}
    }
    if(!subgroups[area].empty())sub=subgroups[area].front();
}
static void filter(void){
    matches=0;filtered.resize(pages.size());
    for(int i=0;i<(int)pages.size();i++){
        if(i>=(int)pageRoutes.size())continue;
        const auto& route=pageRoutes[i];
        if(route.area!=area || route.sub!=sub)continue;
        bool match=containsQuery(pages[i].name,search)||(sub=="Vehicle call-ins"&&containsQuery(route.group.c_str(),search));
        if(!match){
            std::istringstream input(search);
            std::vector<std::string> words;
            for(std::string word;input>>word;)words.push_back(word);
            auto obj=pageObjects.find(i);
            match=matchesItemWords(words,pages[i].name,workspaces[route.area],route.sub+" "+route.group,obj==pageObjects.end()?"":obj->second->id,obj==pageObjects.end()?"":itemMetadata(i,*obj->second));
        }
        if(match)filtered[matches++]=i;
    }
    std::stable_sort(filtered.begin(),filtered.begin()+matches,[](int a,int b){if(pageRoutes[a].group!=pageRoutes[b].group){
            if(area==5&&(pageRoutes[a].group=="Unit rosters"||pageRoutes[b].group=="Unit rosters"))
                return pageRoutes[a].group=="Unit rosters";
            if(area==3&&sub=="Armor sets")return armor_share::rank(pageRoutes[a].group)<armor_share::rank(pageRoutes[b].group);
            if(sub=="Planets" && (pageRoutes[a].group=="All planets"||pageRoutes[b].group=="All planets"))return pageRoutes[a].group=="All planets";
            if(sub=="Vehicle call-ins"){auto aRank=vehicle_ui::familyRank(pageRoutes[a].group),bRank=vehicle_ui::familyRank(pageRoutes[b].group);if(aRank!=bRank)return aRank<bRank;}
            if(area==2&&sub=="Defensive"){
                int ra=defensiveGroupRank(pageRoutes[a].group),rb=defensiveGroupRank(pageRoutes[b].group);
                if(ra!=rb)return ra<rb;
            }
            if(area==1&&weapon_workspace::supportedTab(sub)){
                int ra=weapon_workspace::groupRank(sub,pageRoutes[a].group),rb=weapon_workspace::groupRank(sub,pageRoutes[b].group);
                if(ra!=rb)return ra<rb;
            }
            if(area==2 && (sub=="Support Weapons"||sub=="Backpacks")){
                int ar=support_equipment::groupRank(pageRoutes[a].group),br=support_equipment::groupRank(pageRoutes[b].group);
                if(ar!=br)return ar<br;
            }
            return pageRoutes[a].group<pageRoutes[b].group;
        }
        return naturalLess(pages[a].name,pages[b].name);});
    for(int at=0;at<matches;){
        int end=at+1;auto family=pageRoutes[filtered[at]].group;
        while(end<matches && pageRoutes[filtered[end]].group==family)++end;
        std::vector<int> items(filtered.begin()+at,filtered.begin()+end);
        placeInOrder("items/"+std::to_string(area)+"/"+sub+"/"+family,items,[](int i){return std::string(pages[i].name);});
        std::copy(items.begin(),items.end(),filtered.begin()+at);at=end;
    }
    if(area==5)faction_batch::pinFirst(fields,pages,filtered.begin(),filtered.begin()+matches);
    page=matches?filtered[0]:-1;firstPage=firstField=selected=editing=0;
    auto last=lastItem.find({area,sub});
    if(rememberNavigation && last!=lastItem.end()){
        auto hit=std::find(filtered.begin(),filtered.begin()+matches,last->second);
        if(hit!=filtered.begin()+matches){page=*hit;firstPage=std::min((int)(hit-filtered.begin()),matches-1);}
    }
    arrange();
}
static void browseTo(int target){
    if(target<0 || target>=(int)pageRoutes.size())return;
    const auto& route=pageRoutes[target];
    area=route.area;sub=lastGroup[area]=route.sub;lastItem[{area,sub}]=target;
    search[0]=0;searching=editing=picking=0;typingField=false;fieldQuery.clear();
    filter();
    auto it=std::find(filtered.begin(),filtered.begin()+matches,target);
    if(it!=filtered.begin()+matches){page=target;firstPage=int(it-filtered.begin());arranged=-2;arrange();}
}
// SHODAN's remembered item preference, using HFE catalog identities and routes.
static std::string storedNavigationKey;
static int savedNavigationPage(const std::string& key){
    auto spawn=spawnPageIndex.find(key);
    if(spawn!=spawnPageIndex.end())return spawn->second;
    return page_history::uniquePage(pageObjects,key,[](const auto& entry){
        return entry.second?entry.second->id:std::string{};
    });
}
static void restoreNavigation(){
    if(!rememberNavigation||!pref[0])return;
    wchar_t key[1025]{};
    auto length=GetPrivateProfileStringW(L"screen",L"lastCatalogPage",L"",key,1025,pref);
    if(!length||length>=1024)return;
    storedNavigationKey=std::filesystem::path(key).u8string();
    const int target=savedNavigationPage(storedNavigationKey);
    if(target<0||target>=(int)pageRoutes.size())return;
    const auto& route=pageRoutes[target];
    const auto& groups=subgroups[route.area];
    if(std::find(groups.begin(),groups.end(),route.sub)==groups.end())return;
    browseTo(target);
}
static void saveNavigation(){
    if(!rememberNavigation||!pref[0]||tab||searching||editing||typingField||picking||search[0]||page<0)return;
    const auto entry=pageObjects.find(page);
    if(entry==pageObjects.end()||!entry->second)return;
    const auto& key=entry->second->id;
    if(key==storedNavigationKey||savedNavigationPage(key)!=page)return;
    if(WritePrivateProfileStringW(L"screen",L"lastCatalogPage",hfjson::Wide(key).c_str(),pref))
        storedNavigationKey=key;
}
static int limit(int x,int max){return x<0?0:x>max?(max<0?0:max):x;}
#include "coop_policy.h"
#include "apply.inc"
static const armor_menu::Spec* numericEffect(const Field& f){
    return !f.native&&f.target&&f.key?effect_tuner::find(f.key,f.count):nullptr;
}
static void commit(const Field* f,int reset){
    auto effect=numericEffect(*f);
    char* end=nullptr;double v=reset?0:strtod(number,&end);
    if(!reset && (end==number||*end||!isfinite(v)||(!effect && f->type!=HF_TYPE_F32 && v!=trunc(v)))){
        strcpy(message,"Enter a valid numeric value.");if(hoverEnabled)playPending=5;return;
    }
    if(effect&&!reset){
        const int index=effect_tuner::closest(*effect,v);
        if(effect_tuner::amount(*effect,index)!=v)
            snprintf(message,sizeof message,"Nearest supported setting is %s.",effect_tuner::format(*effect,effect_tuner::amount(*effect,index)).c_str());
        v=index;
    }
    v=fmin(fmax(v,f->low),f->high);
    pending[identity(*f)]={(int)(f-fields.data()),v,reset!=0};editing=0;
    sessionCapture.record(reset?"tuner_stage_reset":"tuner_stage",identity(*f),f->label,"staged",reset?std::nullopt:std::optional<double>(v));
}
static void applyPending();
static void revertUserChanges();
static int presetKeyConflict(unsigned);
static void scanPresetKeys();
static std::map<std::string,double> savedPresetValues();
#include "preset_codec.inc"
#include "files.inc"
#include "restore.inc"
#include "stat_ownership.inc"
static std::map<std::string,double> savedPresetValues(){
    readJournal();auto values=desired;
    for(const auto& item:edits)values[item.first]=item.second;return values;
}
static std::string perkKey(std::string text){
    std::string key;for(auto c:text)if(isalnum((unsigned char)c))key+=(char)tolower((unsigned char)c);
    if(key=="supplementaryadrenaline")key="supplementaladrenaline";return key;
}
static bool ammoFlag(const Field& f){return f.component&&!strcmp(f.component,"ProjectileWeaponComponentData")&&f.offset==36&&f.type==HF_TYPE_U8;}
static std::atomic<int> masterPolicy{-1};
static std::atomic<unsigned> ammoPolicyRevision{};
static void resetAmmoPolicy(int mode){
    readJournal();prepareBrowser();
    for(const auto& f:fields)if(ammoFlag(f)){auto id=identity(f);pending.erase(id);edits.erase(id);remaining.erase(id);if(desired.erase(id))unsaved.insert(id);}
    masterPolicy=mode;++ammoPolicyRevision;setMasterAmmo(mode==1);
    WritePrivateProfileStringW(L"screen",L"masterPolicy",std::to_wstring(mode).c_str(),pref);
    WritePrivateProfileStringW(L"screen",L"masterAmmo",mode==1?L"1":L"0",pref);
    if(!unsaved.empty())writeJournal();
}
static void revertUserChanges(){
    sessionCapture.record("reset_all","","","requested");
    prepareBrowser();auto values=savedPresetValues();pending.clear();stagedPreset.clear();
    for(const auto& item:values){auto it=lookup.find(item.first);if(it!=lookup.end())commit(&fields[it->second],1);}
    for(const auto& f:fields)if(planetary(f)&&!planets::group((unsigned)f.ref)){
        int mode=(!strcmp(f.component,"WarEffect")?war::get:planets::get)((unsigned)f.ref,f.key);
        if(mode>0)commit(&f,1);
    }
    timerWanted=false;WritePrivateProfileStringW(L"screen",L"timerPause",L"0",pref);
    setGodMode(false);WritePrivateProfileStringW(L"screen",L"godMode",L"0",pref);
    setKnockback(true);WritePrivateProfileStringW(L"screen",L"knockback",L"1",pref);
    shipActionTraceRequested=false;
    masterPolicy=-1;setMasterAmmo(false);
    WritePrivateProfileStringW(L"screen",L"masterPolicy",L"-1",pref);WritePrivateProfileStringW(L"screen",L"masterAmmo",L"0",pref);
    applyPending();if(pending.empty())rememberPreset("");
}
static void syncAmmoDefaults(HfMod* mod,float dt,void*){
    static unsigned lastRevision=0;
    static float elapsed=1;elapsed+=dt;if(elapsed<1 && lastRevision==ammoPolicyRevision.load())return;elapsed=0;
    static std::map<std::string,int> managed;static int lastMode=-2;
    HfSession session{};api->session(mod,&session);
    int mode=session.role==HF_SESSION_SOLO?masterPolicy.load():-1;
    bool enable=mode>=0;auto revision=ammoPolicyRevision.load();bool changed=mode!=lastMode||revision!=lastRevision;lastMode=mode;lastRevision=revision;
    if(!enable&&managed.empty())return;
    std::lock_guard<std::recursive_mutex> lock(editorMutex);
    readJournal();
    if(!stockAttempted)prepareBrowser();
    static std::vector<int> ammoRows;static size_t size=0;
    if(size!=fields.size()){
        ammoRows.clear();std::set<uint64_t> seen;
        for(int i=0;i<(int)fields.size();i++){auto& f=fields[i];
            if(f.component && !strcmp(f.component,"ProjectileWeaponComponentData")&&f.offset==36&&f.type==HF_TYPE_U8&&seen.insert(f.ref).second)ammoRows.push_back(i);}
        size=fields.size();
    }
    for(int i:ammoRows){auto& f=fields[i];auto id=identity(f);
        if(desired.count(id)||edits.count(id)){managed.erase(id);continue;}
        auto own=managed.find(id);
        if(!changed && ((enable&&own!=managed.end()&&own->second==mode)||(!enable&&own==managed.end())))continue;
        auto key=descriptor(&f);HfValue on{HF_TYPE_U8,double(std::max(0,mode)),0};
        if(api->set_live(mod,f.ref,&key,enable?&on:nullptr,f.shared?HF_LIVE_SHARED:0)){
            if(enable)managed[id]=mode;else managed.erase(id);
        }
    }
}
static bool sameScalarRecord(const Field& a,const Field& b){
    if(!basicScalar(a)||!basicScalar(b)||a.offset!=b.offset||a.type!=b.type)return false;
    if(*a.component && *b.component)return a.ref==b.ref && !strcmp(a.component,b.component);
    if(!a.native||!b.native||!a.native->Stat()||!b.native->Stat())return false;
    auto& x=*a.native;auto& y=*b.native;
    return x.statKind==y.statKind && x.statComponent==y.statComponent && x.statResource==y.statResource && x.statRecord==y.statRecord;
}
static void forgetSharedSaved(const Field& f,const std::string& id){
    if(!basicScalar(f))return;
    for(auto it=desired.begin();it!=desired.end();){
        auto row=lookup.find(it->first);
        if(it->first==id||pending.count(it->first)||row==lookup.end()||!sameScalarRecord(f,fields[row->second])){++it;continue;}
        edits.erase(it->first);remaining.erase(it->first);released.insert(it->first);unsaved.insert(it->first);
        auto legacy=oldKeys.find(it->first);if(legacy!=oldKeys.end())unsaved.insert(legacy->second.begin(),legacy->second.end());
        it=desired.erase(it);
    }
}
#include "slide_editor.inc"
#include "faction_batch.inc"
// Only real catalog edits travel to the loader, journal and co-op table.
// A specific damage setting wins over the combined one, regardless of edit order.
static std::string expandFactionDrafts(){
    std::vector<Draft> batch;
    for(auto it=pending.begin();it!=pending.end();){
        if(!faction_batch::isControl(fields[it->second.index])){++it;continue;}
        batch.push_back(it->second);it=pending.erase(it);
    }
    if(batch.empty())return {};
    int shared=0,skipped=0;
    for(int combined=0;combined<=1;++combined)for(const auto& draft:batch){
        const auto& f=fields[draft.index];
        if((f.offset==faction_batch::Damage)!=bool(combined))continue;
        auto result=stageFaction(f.key,static_cast<faction_batch::Metric>(f.offset),draft.value*10,draft.reset);
        outcome(message);shared+=result.shared;skipped+=result.skipped;
    }
    return "Faction edits: "+std::to_string(shared)+" shared outside faction, "+std::to_string(skipped)+" unavailable or busy.";
}
static void applyPending(){
    HfSession context{};api->session(owner,&context);
    if(followsHost(context)){
        strcpy(message,"The host controls editor changes. Your pending changes are kept for later.");
        return;
    }
    if(!coop::borrowed.empty()){
        strcpy(message,"Waiting for HellForge to release lobby edits. Apply again after the session changes.");
        return;
    }
    readJournal();
    readExternalValues(true);
    const auto batchSummary=expandFactionDrafts();
    stageSlideCleanup();
    int accepted=0;std::string last,acceptedStatus;
    // A reset via another name for the same shared record must run before
    // its new value. Keep normal manual edits in their original order.
    const bool switching=!stagedPreset.empty();
    for(int pass=switching?0:1;pass<2;++pass){
        if(switching&&pass==1&&std::any_of(pending.begin(),pending.end(),[](const auto& item){return item.second.reset;}))break;
        for(auto it=pending.begin();it!=pending.end();){
        auto e=it->second;
        if(switching&&e.reset!=(pass==0)){++it;continue;}
        const Field& field=fields[e.index];
        bool unavailable=false;
        bool ok=applyValue(field,e.value,e.reset,&unavailable);
        if(!ok && e.reset && unavailable && !edits.count(it->first) && desired.count(it->first)){
            ok=true;strcpy(message,"Removed saved override for an unloaded record.");
        }
        if(ok && field.component && !strcmp(field.component,"ProjectileWeaponComponentData") &&
           field.type==HF_TYPE_F32 && (field.offset==4 || field.offset==8 || field.offset==12))
            ammo_rate_changed(field.ref);
        outcome(it->first+" | "+field.label+" | "+message);
        sessionCapture.record(e.reset?"tuner_reset":"tuner_apply",it->first,field.label,ok?"accepted":unavailable?"unavailable":"rejected",e.reset?std::nullopt:std::optional<double>(e.value),ok);
        if(sessionCapture.active() && ok && field.target && !field.native && !planetary(field)){
            double stored=0;
            const bool present=read_tuning(field.target,field.key,&stored);
            const bool matches=e.reset?!present:present && stored==e.value;
            sessionCapture.record("configuration_readback",it->first,field.label,
                matches?(e.reset?"override absent":"stored value matched"):"stored configuration mismatch",
                e.reset?std::nullopt:std::optional<double>(e.value),{},
                present?std::optional<double>(stored):std::nullopt);
            // A configured option is not evidence of its downstream effect.
            sessionCapture.record("tuner_outcome",it->first,field.label,
                e.reset?"gameplay reset not observed":"gameplay effect not observed",
                e.reset?std::nullopt:std::optional<double>(e.value));
        }
        if(ok){if(!planetary(fields[e.index])){remaining.erase(it->first);unsaved.insert(it->first);
            auto legacy=oldKeys.find(it->first);if(legacy!=oldKeys.end())unsaved.insert(legacy->second.begin(),legacy->second.end());
            if(e.reset){forgetSharedSaved(field,it->first);desired.erase(it->first);}else desired[it->first]=e.value;}
            acceptedStatus=message;if(e.reset)released.insert(it->first);else released.erase(it->first);it=pending.erase(it);accepted++;}else{last=message;++it;}
        }
    }
    snprintf(message,sizeof message,"Accepted %d. Pending %zu. %s",accepted,pending.size(),last.empty()?(batchSummary.empty()?acceptedStatus.c_str():batchSummary.c_str()):last.c_str());
    if(accepted)refreshAppliedFields();
    if(hoverEnabled)playPending=pending.empty()?4:5;
    if(accepted&&pending.empty()&&!stagedPreset.empty()){rememberPreset(stagedPreset);stagedPreset.clear();}
    if(!unsaved.empty()&&!writeJournal()){
        strcpy(message,"Applied in this session. Journal save failed. Press Apply to retry saving.");
        outcome(message);
        sessionCapture.record("journal_save","","","failed",{},false);
    }
}

#include "pictures.inc"
#include "dev_design.inc"
static bool listClipping=false;
static float listClipTop=294;
static float devRowHeight=0;
static DevBox editingBox{};
static bool capControl=false;
static std::string heldStep;
static ULONGLONG nextStep;
static void preference(const wchar_t* key,int value){WritePrivateProfileStringW(L"screen",key,std::to_wstring(value).c_str(),pref);}

static const char* controlHint="";
static const char* describeControl(const char* label){
    static const std::pair<const char*,const char*> hints[]={
        {"Change open key","Press a key to assign it to the Expansion menu."},{"Restore F7","Use F7 to open and close Expansion again."},
        {"Menu sounds","Enable or mute the editor's interface cues."},{"Sound assignments","Choose and preview a sound for each menu action."},
        {"Cycle ammo","Cycle HFE extras and native ammunition independently of factory functions."},
        {"Advance equipped","Advance one configured alternate on the currently held solo weapon."},{"Interface scale","Change the size of the whole menu."},
        {"Descriptions","Choose whether help follows the pointer or stays on the selected tuner."},{"Remember last","Return to the last selected tuner when reopening the editor."},
        {"Game background","Choose a dimmed live scene or an opaque backdrop."},{"Accent theme","Change the editor accent. Faction and stratagem text keep their own colors."},
        {"Menu logo","Show the optional emblem beside the title. Either title word opens the hidden HFE arcade."},
        {"God mode","Cancel incoming damage events for your active solo Helldiver."},{"Infinite ammo","Set the solo ammunition default for supported weapons. A weapon's applied override takes priority."}
    };
    for(const auto& hint:hints)if(!strncmp(label,hint.first,strlen(hint.first)))return hint.second;
    return "";
}
struct FocusTarget {std::string id;DevBox box;};
static std::vector<FocusTarget> focusTargets;
static std::string focusId;
static ClickSelection clickSelection;
static bool arrowNavigation=true;
static void navigateControls(HfInput& input,bool enabled){
    if(input.pressed)focusId.clear();
    if(enabled && !input.closing)for(unsigned i=0;i<input.key_count;++i){
        unsigned key=input.keys[i];
        if(key!=VK_RETURN && key!=VK_LEFT && key!=VK_RIGHT && key!=VK_UP && key!=VK_DOWN)continue;
        auto from=std::find_if(focusTargets.begin(),focusTargets.end(),[](const auto& t){return t.id==focusId;});
        if(focusTargets.empty())break;
        if(from==focusTargets.end()){
            if(key!=VK_RETURN){focusId=focusTargets.front().id;clickSelection.begin(true);}
            continue;
        }
        auto center=[](const DevBox& b,bool x){return x?b.x+b.w/2:b.y+b.h/2;};
        if(key==VK_RETURN){input.x=center(from->box,true);input.y=center(from->box,false);input.pressed|=HF_MOUSE_LEFT;break;}
        bool horizontal=key==VK_LEFT || key==VK_RIGHT;
        float best=1e30f;
        for(const auto& t:focusTargets){
            float advance=(center(t.box,horizontal)-center(from->box,horizontal))*(key==VK_UP||key==VK_LEFT?-1:1);
            if(advance<1)continue;
            float lateral=fabsf(center(t.box,!horizontal)-center(from->box,!horizontal));
            float score=advance+4*lateral;
            if(score<best){focusId=t.id;best=score;}
        }
        if(best<1e30f)clickSelection.begin(true);
    }
    focusTargets.clear();
}
#include "list_layout.inc"
static int namedButton(const HfDraw*d,const HfInput*in,float x,float y,float w,const char*label,int active,const std::string& id,const std::string& kind="button",const char* dropdownValue=nullptr,unsigned ink=0,const std::string& selectionKey={}){
    DevStyle base;
    if(kind=="search"){base.fill=devSearchFill;base.accent=base.fill;base.outline=HF_RGBA(53,51,61,255);base.hover=ACCENT;base.align=1;}
    else if(kind=="utility"||kind=="reset button"||kind=="step button"||kind=="yes/no"){base.fill=HF_RGBA(32,32,39,254);base.outline=HF_RGBA(53,51,61,255);if(kind=="utility"||kind=="step button"||kind=="reset button"||kind=="yes/no")base.align=1;}
    else if(kind=="number row"||kind=="stat label"||kind=="stat value"||kind=="dropdown"){base.fill=HF_RGBA(32,32,39,0);base.outline=HF_RGBA(53,51,61,220);}
    else {base.fill=HF_RGBA(32,32,39,1);base.outline=0;}
    if(id=="header/close")base.hover=ACCENT;
    auto style=devStyle(id,kind,base);auto box=devBox({x,y,w,40+devRowHeight},style,16,12);
    // Keep preset controls inside their own cells even with saved button offsets.
    if(tab==1&&id.rfind("preset/grid/",0)==0){
        box={x,y,w,40};
        style.font=18;style.face=0;style.pad=8;style.label.clear();
        style.align=kind=="search"?0:1;
        if(kind!="search"&&style.font>15&&d->text_width(label,style.font,0)>w-16)
            style.font=std::max(15.f,style.font*(w-16)/d->text_width(label,style.font,0));
    }
    // Fit the existing footer band between the list clip (818) and detail title (860).
    // Use the same box for paint, click and keyboard focus even with custom button offsets.
    if(y==845&&(area==5||(area==2&&pageObjects.count(page)&&pageObjects.at(page)->category=="vehicles"))&&
       (id.rfind("vehicle/",0)==0||selectionKey.rfind("vehicle/",0)==0||
        id.rfind("footer/",0)==0||selectionKey=="footer/open-record")){
        box={x,821,w,36};
        style.align=1;style.font=17;
        const float measured=d->text_width(label,style.font,style.face);
        if(measured>w-10)style.font=std::max(12.f,style.font*(w-10)/measured);
    }
    // Saved tuner offsets and widths do not fit the fixed popup grid.
    if(id.rfind("share/",0)==0)box={x,y,w,40};
    if(capControl){
        float right=x+w;
        if(kind=="stat value" && style.x>0)box.w=right-box.x+std::min(0.f,style.x+style.w);
        const float minimum=kind=="stat value"?80.f:
            (kind=="step button"||kind=="reset button")?std::max(16.f,w*.85f):16.f;
        auto fitted=capTunerCell(x,w,box.x,box.w,minimum);
        box.x=fitted.x;box.w=fitted.w;
    }
    x=box.x;y=box.y;w=box.w;float h=box.h;
    if((kind=="stat value"||kind=="number row")&&active==4)editingBox=box;
    devRegister(id,kind,label,box,base);if(style.hidden)return 0;
    bool enabled=active>=0;int hover=enabled && devHit(in,box) && (!listClipping||(in->y>=listClipTop&&in->y<818));
    if(enabled && (!listClipping || (y+h/2>=listClipTop && y+h/2<818)))focusTargets.push_back({id,box});
    const auto& clickKey=selectionKey.empty()?id:selectionKey;
    bool scrollLinked=id.rfind("section/select/",0)==0;
    bool clicked=hover && (in->pressed&HF_MOUSE_LEFT)&&!devClickClaimed;
    const bool momentary=momentaryControl(kind,label);
    if(clicked){devClickClaimed=true;clickSelection.choose(clickKey,scrollLinked,momentary);}
    if(tab==2 && hover)controlHint=describeControl(label);
    if(hover)hoverNow=(int)((unsigned)std::max(0.f,y)*8192u+(unsigned)std::max(0.f,x));
    const unsigned fill=kind=="search"?devSearchFill:!enabled?style.disabledFill:active==3?(style.appliedFill&0x00ffffff):active==2?style.pendingFill:style.fill;
    const bool boxed=!momentary&&(active==1||active==4);
    // Keep the independent section scroll indicator and the existing click/focus behavior.
    const bool clickTrim=enabled&&(momentary?clickSelection.pressed(clickKey,hover!=0):
        (active==5||(!scrollLinked&&clickSelection.highlighted(clickKey))||id==focusId));
    const bool navigationControl=kind=="navigation"||id=="header/changes"||id=="header/presets"||id=="header/settings";
    const bool columnControl=tab==0&&(listClipping||id=="search/items"||id=="search/stats");
    float labelY=y+h/2;
    if(kind=="yes/no"){
        labelY=devDrawBinaryButton(d,box,style,ACCENT,active==1,enabled,hover!=0,id==focusId);
    }else if(enabled&&(boxed||(!navigationControl&&clickTrim))){
        // Search is an input, not a button: keep its typing geometry and opaque fill stable.
        const DevBox face=devDrawColumnSelection(d,box,fill,ACCENT,style.radius,kind!="search");
        // All hit tests, focus targets, registered layout and editing bounds above retain the original box.
        x=face.x;y=face.y;w=face.w;h=face.h;labelY=y+h/2;
    }else{
        // Navigation selection is value-driven, never a stale clicked tab. Keep keyboard focus visible without an accent box.
        const unsigned stroke=momentary?(enabled&&id==focusId?HF_RGBA(171,168,178,180):style.outline):
            (navigationControl||columnControl)?style.outline:hover?style.hover:style.outline;
        devDrawShape(d,box,fill,stroke,style.border,style.radius);
        if(navigationControl&&enabled&&id==focusId)devDrawEdge(d,box,HF_RGBA(171,168,178,180));
    }
    float tx=x+(style.align==1?w/2:style.align==2?w-style.pad:style.pad);
    d->clip_push(x,y,x+w,y+h);
    unsigned textColor=!enabled?HF_RGBA(149,146,154,255):active==3?ACCENT:style.text;
    if(ink)textColor=ink;
    if(id=="settings/nav/11")textColor=ACCENT;
    if(kind=="number row"){
        const std::string value=dropdownValue?dropdownValue:"";
        const auto sep=value.find("  |  ");
        if(sep!=std::string::npos){
            // Separate the stock and current text vertically rather than clipping
            // the stock prefix when a narrow tuner row has a long numeric value.
            const auto stock=value.substr(0,sep),current=value.substr(sep+5);
            const float font=std::max(10.f,float(style.font)*.78f);
            const float reserve=std::min(w*.72f,std::max({90.f,d->text_width(stock.c_str(),font,style.face)+20,d->text_width(current.c_str(),style.font,style.face)+20}));
            d->clip_push(x,y,x+w-reserve,y+h);d->text(x+8,y+h/2,label,style.font,style.face,0,textColor);d->clip_pop();
            d->clip_push(x+w-reserve,y,x+w,y+h);
            d->text(x+w-10,y+h*.26f,stock.c_str(),font,style.face,2,textColor);
            d->text(x+w-10,y+h*.73f,current.c_str(),style.font,style.face,2,textColor);
            d->clip_pop();
        }else{
            float reserve=std::min(w*.68f,std::max(90.f,d->text_width(value.c_str(),style.font,style.face)+22));
            d->clip_push(x,y,x+w-reserve,y+h);d->text(x+8,y+h/2,label,style.font,style.face,0,textColor);d->clip_pop();
            d->clip_push(x+w-reserve,y,x+w,y+h);d->text(x+w-10,y+h/2,value.c_str(),style.font,style.face,2,textColor);d->clip_pop();
        }
    }else if(dropdownValue){
        if(!style.label.empty())label=style.label.c_str();
        float split=x+std::min(w*.54f,d->text_width(label,style.font,style.face)+2*style.pad+8);
        d->clip_push(x,y,split-4,y+h);d->text(x+style.pad,y+h/2,label,style.font,style.face,0,textColor);d->clip_pop();
        if(split<x+w-26){d->rect(split,y+7,split+1,y+h-7,HF_RGBA(241,239,243,95),0,0);d->clip_push(split+5,y,x+w-22,y+h);d->text(split+10,y+h/2,dropdownValue,style.font,style.face,0,textColor);d->clip_pop();
            HfPoint arrow[]={{x+w-17,y+h/2-3},{x+w-7,y+h/2-3},{x+w-12,y+h/2+3}};if(d->polygon)d->polygon(arrow,3,textColor);}
    }else d->text(tx,labelY,(kind=="search"||style.label.empty())?label:style.label.c_str(),style.font,style.face,style.align,textColor);
    if(((kind=="search"&&active==1)||active==4)&&((GetTickCount64()/500)%2==0)){
        float length=d->text_width(label,style.font,style.face);
        float cursor=std::min(x+w-3,tx+(style.align==1?length/2:style.align==2?0:length)+2);
        if(kind=="number row")cursor=x+w-7;
        d->rect(cursor,y+7,cursor+2,y+h-7,ACCENT,0,0);
    }
    d->clip_pop();
    if(clicked&&hoverEnabled)playPending=!strncmp(label,"Apply",5)?4:!strncmp(label,"Discard",7)?5:2;
    if(kind=="step button"){
        auto now=GetTickCount64();
        if(clicked){heldStep=id;nextStep=now+330;}
        else if(hover && (in->down&HF_MOUSE_LEFT) && heldStep==id && now>=nextStep){nextStep=now+60;return true;}
    }
    return clicked;
}
static int button(const HfDraw*d,const HfInput*in,float x,float y,float w,const char*label,int active,const std::string& selectionKey){
    if(tab==1&&selectionKey.rfind("preset/grid/",0)==0){
        const bool input=selectionKey=="preset/grid/name"||selectionKey=="preset/grid/description";
        std::string text=label;
        if(input&&active){
            // Follow the caret when a description is longer than its visible box.
            size_t start=0;
            while(start<text.size()&&d->text_width(text.c_str()+start,18,0)>w-24){
                ++start;
                while(start<text.size()&&((unsigned char)text[start]&0xc0)==0x80)++start;
            }
            text.erase(0,start);
        }else if(input||d->text_width(label,15,0)>w-16)text=fitExternalText(d,text,w-24);
        return namedButton(d,in,x,y,w,text.c_str(),active,selectionKey,input?"search":"utility");
    }
    auto id=devId(label);
    auto key=selectionKey.empty()?"screen/"+std::to_string(tab)+"/"+id:selectionKey;
    return namedButton(d,in,x,y,w,label,active,id,devBinaryLabel(label)?"yes/no":"button",nullptr,0,key);
}
// Keep the old generated IDs for saved designs and keyboard/click selection.
static int settingsTunerButton(const HfDraw*d,const HfInput*in,float x,float y,float w,int direction,int active){
    auto id=devId(direction<0?"-":"+");
    auto key="screen/"+std::to_string(tab)+"/"+id;
    return namedButton(d,in,x,y,w,devTunerLabel(direction),active,id,"button",nullptr,0,key);
}
static void sectionBand(const HfDraw* d,const std::string& id,const std::string& label,float x,float y,float w){
    devTrim(d,id+"/trim","Section header",{x,y,w,20},(theme?((ACCENT&0xfefefeu)>>1)|0xf8000000u:HF_RGBA(76,12,18,248)));
    devTrim(d,id+"/accent","Section accent",{x,y,3,20},ACCENT);
    d->clip_push(x,y,x+w,y+20);
    int fontSize=16;
    std::string title=label;
    if(label.rfind("Shared by ",0)==0){
        while(fontSize>13&&d->text_width(title.c_str(),fontSize,HF_FACE_TITLE)>w-18)--fontSize;
        while(title.size()>4&&d->text_width(title.c_str(),fontSize,HF_FACE_TITLE)>w-18){
            auto cut=title.rfind(" + ");
            if(cut==std::string::npos)break;
            title.resize(cut);title+="...";
        }
    }
    devLabel(d,id+"/name",title.c_str(),x+9,y+10,fontSize,PAPER,HF_FACE_TITLE);
    d->clip_pop();
}
static std::string sectionFamily(const std::string& name){
    auto slash=name.find(" / ");return slash==std::string::npos?"":name.substr(0,slash);
}
static void scrollbar(const HfDraw* d,const HfInput* in,int id,float x,int count,int& first,int visible=12){
    static int drag=0;static float grip=0;
    if(!(in->down&HF_MOUSE_LEFT))drag=0;if(count<=visible)return;
    const bool updateList=id==current_update::scrollbarId;
    std::string sid="scrollbar/"+std::to_string(id);DevStyle base;base.fill=DARK;base.accent=PAPER;base.hover=ACCENT;base.border=0;auto style=devStyle(sid,"scrollbar",base);auto box=devBox({x,updateList?210.f:294.f,12,updateList?726.f:524.f},style,6,40);devRegister(sid,"scrollbar",updateList?"Update scrollbar":id==1?"Items scrollbar":"Stats scrollbar",box,base);if(style.hidden)return;
    float y=box.y,h=box.h;x=box.x;float thumb=std::max(20.f,h*visible/count),travel=h-thumb,pos=travel*first/(count-visible);
    if((in->pressed&HF_MOUSE_LEFT)&&devHit(in,box)&&!devClickClaimed){devClickClaimed=true;drag=id;grip=(in->y>=y+pos&&in->y<=y+pos+thumb)?in->y-y-pos:thumb/2;}
    if(drag==id){first=limit((int)std::lround((in->y-y-grip)*(count-visible)/travel),count-visible);pos=travel*first/(count-visible);}
    devDrawShape(d,box,style.fill,style.outline,style.border,style.radius);devDrawShape(d,{x+2,y+pos,std::max(2.f,box.w-4),thumb},drag==id?style.hover:style.accent,style.outline,style.border,style.radius);
}
#include "pane.inc"
#include "section_notes.h"
static void tunerSectionBand(const HfDraw* d,const std::string& scope,const PaneEntry& line,float x,float w,const section_notes::Note& note){
    const auto id=scope+"/"+line.group;
    if(section_notes::detail(note).empty()){sectionBand(d,id,line.group,x,line.y,w);return;}
    const float fullTitle=d->text_width(line.group.c_str(),16,HF_FACE_TITLE);
    const float titleWidth=std::min(fullTitle,std::max(0.f,w*.52f-12));
    const float noteX=x+9+titleWidth+14;
    auto summary=section_notes::compact(note,[&](const std::string& text){return d->text_width(text.c_str(),14,0)<=x+w-8-noteX;});
    if(summary.empty()){sectionBand(d,id,line.group,x,line.y,w);return;}
    devTrim(d,id+"/trim","Section header",{x,line.y,w,20},(theme?((ACCENT&0xfefefeu)>>1)|0xf8000000u:HF_RGBA(76,12,18,248)));
    devTrim(d,id+"/accent","Section accent",{x,line.y,3,20},ACCENT);
    std::string title=line.group;
    if(fullTitle>titleWidth){
        // Clip at a UTF-8 character boundary, not in the middle of a glyph.
        while(!title.empty()&&d->text_width((title+"...").c_str(),16,HF_FACE_TITLE)>titleWidth){
            size_t pos=title.size()-1;while(pos>0&&(static_cast<unsigned char>(title[pos])&0xc0)==0x80)--pos;title.resize(pos);
        }
        title+="...";
    }
    d->clip_push(x,line.y,noteX-5,line.y+20);
    devLabel(d,id+"/name",title.c_str(),x+9,line.y+10,16,PAPER,HF_FACE_TITLE);
    d->clip_pop();
    d->clip_push(noteX,line.y,x+w,line.y+20);
    devLabel(d,id+"/note",summary.c_str(),noteX,line.y+10,14,HF_RGBA(247,190,129,255));
    d->clip_pop();
}
#include "bind.inc"
#include "runner.inc"
#include "helldriver.inc"
#include "extraction.inc"
static int arcadeGame=0;
static void pauseArcade(){if(runner.playing&&!runner.paused)runner.pause();if(helldriver.playing&&!helldriver.paused)helldriver.pause();if(extraction.playing&&!extraction.paused)extraction.pause();}
static int draw(void*,const HfDraw*,const HfInput*,float);
#ifndef HFE_RELEASE_UI
#define EXPANSION_DEV_DESIGN
#endif
#define HFE_STUDIO_HOST
#include "ammo_wheel_preview.inc"
#include "studio_host.inc"
#include "scale.inc"
#include "share_popup.inc"
#include "vehicle_links.h"
static int draw(void*u,const HfDraw*d,const HfInput*in,float dt){
    std::lock_guard<std::recursive_mutex> lock(editorMutex);
    struct DesignScope {bool closing;~DesignScope(){designPage=tab;runnerAudioPage=!closing&&visible.load()&&tab==9;if(!closing)saveNavigation();}} designScope{in->closing!=0};
    if(sentRequest && bindingWire && bindingWire[4]==sentRequest){
        if(bindingWire[5]==1){rememberKey(requestedKey);strcpy(message,"Binding saved in Mod Bindings Menu.");}
        else strcpy(message,"Bingus declined that button. The previous binding remains active.");
        sentRequest=0;
    }
    static bool typing=false;
    clickSelection.begin(in->pressed!=0,in->closing!=0,(in->down&HF_MOUSE_LEFT)!=0);
    HfInput navigated=*in;
    navigateControls(navigated,arrowNavigation&&!sharePopup.open()&&!capturing&&!devMode&&!editing&&!picking&&!searching&&!typingField&&!(tab==8&&typing)&&!(tab==1&&(typingName||typingDescription||assigningKey))&&tab!=9);
    in=&navigated;
    struct BlankClickScope {bool pressed;~BlankClickScope(){if(pressed&&!devClickClaimed){typingName=typingDescription=typingComment=false;}}} blankClick{(in->pressed&HF_MOUSE_LEFT)!=0};
    previousHover=hoverNow;hoverNow=0;hoverField=nullptr;
    if(in->closing){assigningKey=false;sharePopup.close();pauseArcade();typingField=false;picking=0;capturing=false;capturingAmmo=-1;previousHover=0;editing=searching=0;return 0;}
    float left=24,x=left,y=142,side=d->width*.27f,right=x+side+16,rw=d->width-right-24;
    devCornerTrim(d,"window/background","Window background",{12,30,d->width-24,tab?1010.f:930.f},HF_RGBA(14,13,13,234),ACCENT,devOuterFrameBorder,devOuterFrameLeg);
    devTrim(d,"header/trim","Header trim",{12,30,8,48},ACCENT);

    if(capturing&&assigningKey){
        d->text(left,178,fitExternalText(d,"Set shortcut for "+presetName,d->width-64).c_str(),18,0,0,ACCENT);
        d->text(left,220,"Press a keyboard key, mouse button or controller button. Escape cancels.",19,0,0,PAPER);
        d->text(left,257,"Use the same shortcut for multiple presets to cycle. Choose a button you do not use for gameplay.",17,0,0,PAPER);
        capturePreset(in);return 1;
    }
    if(capturing){
        d->text(left,180,capturingAmmo>=(int)ammo_wheel::shortcutCount?"Press the existing weapon-menu hold binding. Esc cancels.":capturingAmmo>=0?"Press a key for this ammunition slot. Esc cancels.":capturingFpv?"Press a keyboard key for first person. Esc cancels.":"Press the new keyboard, mouse or controller button. Esc cancels.",23,0,0,ACCENT);
        captureBinding(in);return 1;
    }
    if(!(in->down&HF_MOUSE_LEFT))heldStep.clear();
    HfInput wheelInput;
    if(!devMode && editing && page>=0 && in->wheel && devHit(in,editingBox)){
        const auto& f=fields[pages[page].first+selected];double value=std::strtod(number,nullptr);
        auto effect=numericEffect(f);
        if(effect){
            double current=0;
            auto draft=pending.find(identity(f));
            if(draft!=pending.end())current=draft->second.reset?0:draft->second.value;
            else read_tuning(f.target,f.key,&current);
            value=effect_tuner::step(*effect,int(current),int(std::round(in->wheel)));
        }
        else value=std::clamp(value+(f.type==HF_TYPE_F32?.1:1.)*std::round(in->wheel),f.low,f.high);
        snprintf(number,sizeof number,"%.9g",effect?effect_tuner::amount(*effect,value):value);replaceOnKey=false;wheelEdited=true;
        pending[identity(f)]={pages[page].first+selected,value,false};wheelInput=*in;wheelInput.wheel=0;in=&wheelInput;
    }
    if(editing && (in->pressed&HF_MOUSE_LEFT) && !devHit(in,editingBox)){
        if(!replaceOnKey && page>=0)commit(&fields[pages[page].first+selected],0);
        editing=0;
    }
    prepareBrowser();readJournal();readExternalValues();
    const bool sharing=sharePopup.open();
    bool modal=picking!=0||sharing;
    const HfInput* actual=in;HfInput blocked=*in;
    if(modal){blocked.pressed=blocked.down=blocked.key_count=0;blocked.wheel=0;blocked.x=blocked.y=-100;in=&blocked;}
    auto enter=[&](int t){if(tab==9&&t!=9)pauseArcade();confirmRevert=confirmDelete=assigningKey=false;if(hoverEnabled)playPending=7;libraryPanel=settings_navigation::panelOnEnter(tab,t,libraryPanel);tab=t;scrollDoc=editing=searching=picking=0;message[0]=0;closeExternalTransfers();if(t==1)scanFiles();};
    static bool refreshConflictList=false;
    static std::string query;
    if(devLogoVisible){DevStyle base;auto st=devStyle("header/logo","logo",base);auto box=devBox({left,39,40,40},st);if(!st.hidden)drawLogo(d,box.x,box.y,box.w,box.h,st.text);devRegister("header/logo","logo","Menu logo",box,base);}
    float titleX=left+(devLogoVisible?46:0);
    devLabel(d,"header/title1","HELLFORGE",titleX,55,28,PAPER,HF_FACE_TITLE);
    float second=titleX+d->text_width("HELLFORGE",28,HF_FACE_TITLE)+7;
    devLabel(d,"header/title2","EXPANSION",second,55,28,ACCENT,HF_FACE_TITLE);
    if((in->pressed&HF_MOUSE_LEFT)&&!devClickClaimed){
        auto titleHit=[&](const char* id,const char* name,float x){
            auto st=devStyle(id,"text");return !st.hidden&&devHit(in,devBox({x,40,d->text_width(name,28,HF_FACE_TITLE),30},st));};
        if(titleHit("header/title1","HELLFORGE",titleX)||titleHit("header/title2","EXPANSION",second)||(devLogoVisible&&devHit(in,devBox({left,39,40,40},devStyle("header/logo","logo"))))){
            devClickClaimed=true;if(tab!=9)pauseArcade();enter(9);typing=false;
        }
    }
    float closeX=d->width-left-42,settingsX=closeX-116,backX=settingsX-116;
    float logX=std::min(d->width*.60f,backX-275);
    if(namedButton(d,in,logX,39,146,"Changed stats",tab==7,"header/changes","utility"))enter(7);
    if(namedButton(d,in,logX+158,39,108,"Presets",tab==1,"header/presets","utility"))enter(1);
    if(namedButton(d,in,backX,39,108,"Back",0,"header/back","utility")){enter(0);typing=false;}
    if(namedButton(d,in,settingsX,39,108,"Settings",settings_navigation::isSettingsPage(tab),"header/settings","utility"))enter(11);
    if(namedButton(d,in,closeX,39,42,"X",0,"header/close","utility")){api->screen_show(owner,screenId,0);return 1;}
    if(tab==9){
        int selection=arcadeGame;
        float width=std::min(1024.f,d->width-64.f),start=(d->width-width)/2;
        const char* names[]={"1  Hellpod Runner","2  Helldriver","3  Pelican Extraction","4  Playlist"};
        const char* ids[]={"arcade/runner","arcade/helldriver","arcade/extraction","arcade/playlist"};
        for(int i=0;i<4;++i)
            if(namedButton(d,in,start+i*width/4,109,width/4-8,names[i],arcadeGame==i,ids[i],"utility"))selection=i;
        for(unsigned k=0;k<in->key_count;++k)
            if(in->keys[k]>='1'&&in->keys[k]<='4')selection=in->keys[k]-'1';
        if(selection!=arcadeGame){pauseArcade();runnerEffect=0;arcadeGame=selection;}
        if(arcadeGame==0)drawRunner(d,in,dt);
        else if(arcadeGame==1)drawHellDriver(d,in,dt);
        else if(arcadeGame==2)drawExtraction(d,in,dt);
        else{
            d->text(d->width/2,225,"ARCADE RADIO",32,HF_FACE_TITLE,1,ACCENT);
            d->text(d->width/2,272,"Choose a song to play it now. Music continues across all three games.",18,0,1,PAPER);
            for(int i=0;i<arcade_music::count;++i){
                std::string title=std::to_string(i+1)+"   "+arcade_music::tracks[i].title;
                if(namedButton(d,in,start+(i%3)*width/3,325+(i/3)*72,width/3-10,title.c_str(),
                    arcadeCurrent==i&&!arcadeFallback,"arcade/song/"+std::to_string(i),"utility"))arcadeRequest=i;
            }
            const char* modes[]={"Shuffle","In order","Repeat one"};
            for(int i=0;i<3;++i)
                if(namedButton(d,in,start+i*width/4,590,width/4-8,modes[i],arcadeMode==i,
                    "arcade/mode/"+std::to_string(i),"utility"))arcadeMode=i;
            if(namedButton(d,in,start+3*width/4,590,width/4-8,"Next song",0,"arcade/next","utility"))arcadeRequest=arcade_music::count;
            d->text(d->width/2,675,"Shuffle plays each song once per set. Repeat loops your selection until you skip.",17,0,1,PAPER);
            d->text(d->width/2,723,"Change arcade volume in Settings > Sounds. New installations start at 50%.",17,0,1,PAPER);
        }
        int current=arcadeCurrent.load();
        std::string status=!hoverEnabled?"Menu sounds muted":!runnerGain[0]?"Music muted":arcadeFallback?"Local fallback":
            current<0?"Tuning in":arcade_music::tracks[current].title;
        status+="   /   "+std::to_string(runnerGain[0].load())+"%";
        d->text(d->width/2,976,status.c_str(),18,0,1,PAPER);
        return 1;
    }
    float globalSearchWidth=std::min(d->width*.41f,d->width-2*left);
    if(!activeName.empty())devLabel(d,"header/preset",activeName.c_str(),tab==1?left:left+globalSearchWidth+20,106,18,PAPER);
    if(tab!=1){
    auto globalBox=devBox({left,86,globalSearchWidth,40},devStyle("search/global","search"));
    bool focusGlobal=(in->pressed&HF_MOUSE_LEFT)&&devHit(in,globalBox)&&!devClickClaimed;
    if(focusGlobal){enter(8);typing=true;typingField=false;}
    if((tab==0 || tab==8) && (GetKeyState(VK_CONTROL)&0x8000)){
        for(unsigned k=0;k<std::min(in->key_count,16u);++k)if(in->keys[k]=='F'){
            enter(8);query.clear();typing=true;typingField=false;
            blocked=*in;blocked.key_count=0;in=&blocked;break;
        }
    }
    if(tab==8)textKeys(in,query,48,typing);
    const char* prompt=query.empty()&&!(tab==8&&typing)?"Search all editors, items and stats...":query.c_str();
    namedButton(d,in,left,86,globalSearchWidth,prompt,tab==8&&typing,"search/global","search");
    if((in->pressed&HF_MOUSE_LEFT)&&!devHit(in,devBox({left,86,globalSearchWidth,40},devStyle("search/global","search"))))typing=false;
    if(!query.empty() && namedButton(d,in,left+globalSearchWidth+5,86,75,"Clear",0,"search/clear","utility")){query.clear();enter(8);typing=true;}
    }else typing=false; // Presets has no global search or invisible search hit target.
    if(!tab || tab==8){
        auto order=flowList("workspaces",{"1","2","3","5","6","0","7","8"});
        order.erase(std::remove_if(order.begin(),order.end(),[](const auto& id){return subgroups[std::stoi(id)].empty();}),order.end());
        float w=(d->width-48)/std::max(1,(int)order.size());
        for(int pos=0;pos<(int)order.size();++pos){int i=std::stoi(order[pos]);
            flowSlot("workspaces",order[pos],order,{left+pos*w,137,w-3,40});
            if(namedButton(d,in,left+pos*w,137,w-3,workspaces[i],!tab&&area==i,"workspace/"+std::to_string(i),"navigation")){
                enter(0);if(hoverEnabled)playPending=7;area=i;if(!subgroups[i].empty())sub=rememberNavigation&&lastGroup.count(i)?lastGroup[i]:subgroups[i].front();search[0]=0;filter();
            }
        }
    }
    auto hoverFinish=[&](){static ULONGLONG last;auto now=GetTickCount64();if(hoverEnabled && hoverNow && hoverNow!=previousHover && !actual->pressed && now-last>=180){if(!playPending.load())playPending=1;last=now;}};
    if(tab){
        if(tab==7||tab==8){
            if(tab==7){readJournal();readExternalValues();}
            static std::string previous;static int top=0,lastTab=-1,nextPage=0;
            static std::vector<std::pair<int,int>> hits;
            static std::vector<std::string> words;
            static std::vector<bool> itemMatches;
            if(tab==7){
                if(confirmRevert){
                    d->text(left,167,"Reset all HFE changes? External editor files stay unchanged.",19,0,0,PAPER);
                    if(button(d,in,left+730,146,160,"Confirm reset",0)){confirmRevert=false;revertUserChanges();}
                    if(button(d,in,left+900,146,120,"Cancel",0))confirmRevert=false;
                    hoverFinish();return 1;
                }
                if(button(d,in,left+340,146,220,"Reset all changes",0))confirmRevert=true;
                if(!externalValues.empty()&&button(d,in,left+570,146,250,"View external changes",0)){
                    enter(settings_navigation::ModLibrary);libraryPanel=settings_navigation::LibraryPanel::Conflicts;refreshConflictList=true;
                    hoverFinish();return 1;
                }
                if(button(d,in,left,146,160,"Apply pending",pending.empty()?0:2))applyPending();
                if(button(d,in,left+170,146,160,"Discard pending",0)){pending.clear();stagedPreset.clear();}
            }
            if(tab==7||lastTab!=tab||query!=previous){
                if(lastTab!=tab||query!=previous)top=0;
                lastTab=tab;previous=query;hits.clear();
                if(tab==7){
                    std::set<int> ids;
                    for(auto& e:pending)ids.insert(e.second.index);
                    for(auto& e:desired){auto it=lookup.find(e.first);if(it!=lookup.end())ids.insert(it->second);}
                    for(auto& e:edits){auto it=lookup.find(e.first);if(it!=lookup.end())ids.insert(it->second);}
                    // External saved entries are read-only evidence in Mod conflicts.
                    // Only HFE drafts and tracked overrides belong in this resettable list.
                    for(int index:ids){auto pageIt=std::upper_bound(pages.begin(),pages.end(),index,[](int i,const Page& p){return i<p.first;});
                        if(pageIt!=pages.begin()){--pageIt;hits.emplace_back((int)(pageIt-pages.begin()),index);}}
                }else{
                    nextPage=0;words.clear();itemMatches.assign(pages.size(),false);
                    std::istringstream input(query);
                    for(std::string word;input>>word;)words.push_back(word);
                    if(!words.empty()){
                        for(int i=0;i<(int)pages.size();++i){
                            auto obj=pageObjects.find(i);
                            const auto& r=pageRoutes[i];
                            if(!matchesItemWords(words,pages[i].name,workspaces[r.area],r.sub+" "+r.group,
                                obj==pageObjects.end()?"":obj->second->id,obj==pageObjects.end()?"":itemMetadata(i,*obj->second)))continue;
                            itemMatches[i]=true;hits.emplace_back(i,-1);
                        }
                        std::stable_partition(hits.begin(),hits.end(),[&](const auto& hit){
                            return containsQuery(pages[hit.first].name,query);
                        });
                    }
                }
            }
            if(tab==8 && !words.empty()){
                // Bound work per frame and expose early results while searching the remaining pages.
                auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(3);
                while(nextPage<(int)pages.size() && std::chrono::steady_clock::now()<deadline){
                    int i=nextPage++;auto& p=pages[i];if(itemMatches[i])continue;
                    auto obj=pageObjects.find(i);
                    const auto& route=pageRoutes[i];
                    std::vector<std::string> fieldWords;
                    for(const auto& word:words)
                        if(!matchesItemWords({word},p.name,workspaces[route.area],route.sub+" "+route.group,
                            obj==pageObjects.end()?"":obj->second->id,obj==pageObjects.end()?"":itemMetadata(i,*obj->second)))fieldWords.push_back(word);
                    for(int n=p.first;n<p.first+p.count;n++)
                        if(matchesGlobalField(fields[n],fieldWords))hits.emplace_back(i,n);
                }
            }
            top=limit(top+(in->wheel>0?-5:in->wheel<0?5:0),(int)hits.size()-14);
            for(int j=0;j<14&&j+top<(int)hits.size();j++){
                auto [pg,idx]=hits[j+top];bool itemHit=idx<0;if(itemHit)idx=pages[pg].first;auto id=identity(fields[idx]);bool staged=pending.count(id);
                auto stored=externalValues.find(id);auto label=std::string(staged?"Pending  ":edits.count(id)?"Applied  ":desired.count(id)?"Saved  ":stored!=externalValues.end()?"External file  ":"")+pages[pg].name+"  /  "+fields[idx].label;
                if(itemHit)label=std::string(workspaces[pageRoutes[pg].area])+" / "+pageRoutes[pg].sub+" / "+pages[pg].name;
                if(tab==7){
                    const auto* effect=numericEffect(fields[idx]);
                    const bool binary=fields[idx].key&&effect_tuner::binary(fields[idx].key);
                    auto amountText=[effect,binary](double n){
                        if(binary)return std::string(n==2?"On":n==1?"Off":"default");
                        if(!effect)return hfe::tunerNumber(n);
                        return n?effect_tuner::format(*effect,effect_tuner::amount(*effect,n)):std::string("default");
                    };
                    auto it=pending.find(id);char value[96]="";if(it!=pending.end()){if(it->second.reset)strcpy(value,"  -> default");else snprintf(value,sizeof value,"  -> %s",amountText(it->second.value).c_str());}
                    else if(edits.count(id)||desired.count(id)||stored!=externalValues.end())snprintf(value,sizeof value,"  %s",amountText(edits.count(id)?edits.at(id):desired.count(id)?desired.at(id):stored->second).c_str());
                    label+=value;auto observed=scalarSummary(fields[idx]);if(!observed.empty())label+="    "+observed;}
                if(button(d,in,left,210+44*j,d->width-(tab==7?165:50),label.c_str(),staged?2:edits.count(id)||desired.count(id)||stored!=externalValues.end()?3:0,"search/result/"+std::to_string(tab)+"/"+std::to_string(pg)+"/"+std::to_string(itemHit?-1:idx))){
                    if(pageRoutes[pg].sub=="Reload assistance"){expansionPanel=ExpansionPanel::Reload;enter(11);typing=false;break;}
                    area=pageRoutes[pg].area;sub=lastGroup[area]=pageRoutes[pg].sub;lastItem[{area,sub}]=pg;search[0]=0;filter();page=pg;arranged=-2;arrange();
                    auto target=sectionName(fields[idx]);
                    auto sec=std::find(sections.begin(),sections.end(),target);
                    if(!itemHit&&sec!=sections.end())section=(int)(sec-sections.begin());
                    if(!itemHit){
                        auto scope=std::to_string(pg)+"/"+pages[pg].name;
                        auto family=sectionFamily(target);
                        if(family.empty()&&strcmp(pages[pg].name,"Helldiver"))family=target;
                        if(!family.empty())closedGroups.erase("sections/"+scope+"/"+family);
                    }
                    arrange();auto local=idx-pages[pg].first;
                    auto hit=std::find(shown.begin(),shown.end(),local);
                    if(hit!=shown.end()){selected=local;firstField=limit((int)(hit-shown.begin()),(int)shown.size()-1);}
                    else strcpy(message,"This field requires an additional enabled slot.");
                    firstPage=limit((int)(std::find(filtered.begin(),filtered.begin()+matches,pg)-filtered.begin()),matches-1);
                    tab=0;typing=false;break;}
                if(tab==7&&button(d,in,d->width-120,210+44*j,95,"Reset",0,"changed/reset/"+std::to_string(idx)))commit(&fields[idx],1);
            }
            if(hits.empty())d->text(left,230,tab==7?"No HFE changes.":query.empty()?"Type an item, stat, or record ID.":nextPage<(int)pages.size()?"Searching...":"No matching items or fields.",20,0,0,PAPER);
            if(tab==8 && (!pending.empty() || !unsaved.empty()) && button(d,in,d->width-200,845,176,"Apply changes",2))applyPending();
            d->text(left,980,message,19,0,0,PAPER);hoverFinish();return 1;
        }
        if(settings_navigation::isSettingsPage(tab)){
            const auto& sections=settings_navigation::destinations;
            for(int i=0;i<COUNT(sections);++i)
                if(namedButton(d,in,left,150+i*48,212,sections[i].title,tab==sections[i].id,
                    "settings/nav/"+std::to_string(sections[i].id),"navigation"))enter(sections[i].id);
            left+=235;
        }
        auto settingSwitch=[&](float y,const char* title,auto readSetting,auto select){
            const bool active=readSetting();
            d->text(left,y+20,title,19,0,0,PAPER);
            for(int i=0;i<2;++i){
                bool value=i!=0;
                if(namedButton(d,in,left+320+i*88,y,84,value?"Yes":"No",active==value,
                    std::string("settings/")+title+std::to_string(i),"yes/no") && active!=value){
                    select(value);
                    api->log(owner,"Expansion setting %s = %s",title,value?"yes":"no");
                    sessionCapture.record("setting",title,title,"requested",value?1.:0.);
                    const bool observed=readSetting();
                    sessionCapture.record("setting_readback",title,title,
                        observed==value?"local setting matched":"local setting mismatch",
                        value?1.:0.,{},observed?1.:0.);
                    const bool missingMap=value && !strcmp(title,"Tactical minimap");
                    sessionCapture.record("setting_outcome",title,title,missingMap?
                        "unsupported: no native mission map source":"handler called; downstream effect not observed",value?1.:0.);
                }
            }
        };
        if(tab==1){
            presetPanel(d,in,left);
        }else if(tab==2 || tab==11){
            bool controls=tab==2;
            d->text(left,172,controls?"Keyboard and controller":"HF Expansion",26,HF_FACE_TITLE,0,ACCENT);
            if(controls){
                auto label=std::string("Open editor    ")+keyName(openKey);
                d->text(left,235,label.c_str(),20,0,0,PAPER);
                if(button(d,in,left+320,212,168,"Change open key",0)){waitingForRelease=true;capturingFpv=false;capturing=true;}
                if(button(d,in,left+500,212,170,"Restore F7",0))setOpenKey(VK_F7);
            }else{
                if(button(d,in,left+245,148,155,"Gameplay",expansionPanel==ExpansionPanel::Gameplay))expansionPanel=ExpansionPanel::Gameplay;
                if(button(d,in,left+412,148,212,"Reload assistance",expansionPanel==ExpansionPanel::Reload))expansionPanel=ExpansionPanel::Reload;
                if(button(d,in,left+636,148,150,"Camera",expansionPanel==ExpansionPanel::Camera))expansionPanel=ExpansionPanel::Camera;
                if(button(d,in,left+798,148,178,"Ship movement",expansionPanel==ExpansionPanel::ShipMovement))expansionPanel=ExpansionPanel::ShipMovement;
                if(button(d,in,left+986,148,190,"Tactical minimap",expansionPanel==ExpansionPanel::Minimap))expansionPanel=ExpansionPanel::Minimap;
                if(expansionPanel==ExpansionPanel::Minimap){
                    settingSwitch(230,"Tactical minimap",[&]{return tacticalMinimap;},[&](bool on){tacticalMinimap=on;preference(L"tacticalMinimap",on);});
                    d->text(left,290,"Passive mission map in the normal map area.",17,0,0,PAPER);
                    d->text(left,322,"Hides for the native map, hidden HUD or open HFE menu.",17,0,0,PAPER);
                    d->text(left,366,"Preview: native map source unavailable on this SDK.",18,0,0,ACCENT);
                    d->text(left,398,"Preference is saved; no map is drawn until supported.",17,0,0,PAPER);
                    d->text(left,980,message,18,0,0,PAPER);hoverFinish();return 1;
                }
                if(expansionPanel==ExpansionPanel::ShipMovement){
                    d->text(left,218,"Super Destroyer movement",24,HF_FACE_TITLE,0,ACCENT);
                    d->text(left,280,"Sprint unlock: not available (native action gate unverified).",19,0,0,PAPER);
                    d->text(left,330,"Dive unlock: not available (native action gate unverified).",19,0,0,PAPER);
                    static unsigned trial=0;
                    d->text(left,410,"Capture test",19,0,0,PAPER);
                    const char* trials[]={"Idle / walk","Sprint","Dive"};
                    for(unsigned i=0;i<3;++i)if(namedButton(d,in,left+220+i*128,388,124,trials[i],trial==i,
                        std::string("ship-trace/trial/")+std::to_string(i),"utility"))trial=i;
                    settingSwitch(460,"Trace movement actions",[&]{return shipActionTraceRequested.load();},[&](bool on){
                        if(on&&research)startShipActionTrace(trial);else shipActionTraceRequested=false;
                    });
                    if(button(d,in,left,528,220,"Start new capture",0)&&research)startShipActionTrace(trial);
                    d->text(left,598,shipActionTraceSummary().c_str(),17,0,0,PAPER);
                    d->text(left,638,"Choose a test, start capture, close HFE and use your normal controls.",17,0,0,PAPER);
                    d->text(left,675,"Repeat each test on the ship and in a mission; then export HFE logs.",17,0,0,PAPER);
                    d->text(left,712,research?"Up to 256 transitions per capture. Read-only; off at launch.":"Enable Diagnostics in Settings > Export logs to capture.",17,0,0,PAPER);
                    hoverFinish();return 1;
                }
                if(expansionPanel==ExpansionPanel::Camera){
                    settingSwitch(218,"First-person view",[&]{return fpRequested.load();},setFpv);
                    auto distanceControl=[&](int y,const char* title,const wchar_t* key,std::atomic<int>& value,int low,int high){
                        int cm=value.load();
                        d->text(left,y+22,title,19,0,0,PAPER);
                        if(namedButton(d,in,left+320,y,56,devTunerLabel(-1),cm<=low?-1:0,std::string(title)+"-","utility"))cm=std::max(low,cm-1);
                        if(namedButton(d,in,left+490,y,56,devTunerLabel(1),cm>=high?-1:0,std::string(title)+"+","utility"))cm=std::min(high,cm+1);
                        d->text(left+432,y+22,(std::to_string(cm)+" cm").c_str(),18,0,1,PAPER);
                        if(cm!=value.load()){value=cm;preference(key,cm);}
                    };
                    distanceControl(292,"Eye position back / forward",L"fpEyeCm",eyeCentimeters,-20,60);
                    distanceControl(355,"Eye height above head",L"fpHeightCm",heightCentimeters,-20,50);
                    settingSwitch(425,"Turn body with camera",[&]{return faceCamera.load();},[&](bool on){faceCamera=on;preference(L"fpFaceView",on);});
                    d->text(left,518,"Vehicle first-person view",23,HF_FACE_TITLE,0,ACCENT);
                    const int allBit=16;
                    settingSwitch(550,"All vehicles (experimental)",[&]{return (vehicleViews.load()&allBit)!=0;},[&](bool on){
                        int mask=vehicleViews.load();
                        int next=on?(mask|allBit):(mask&~allBit);vehicleViews=next;preference(L"fpVehicleMask",next);
                    });
                    const char* labels[]={"Fast recon vehicles","Tanks","Exosuits","GATER oil rig"};
                    for(int i=0;i<4;++i){
                        int bit=1<<i,mask=vehicleViews.load();
                        settingSwitch(612+i*62,labels[i],[&]{return (vehicleViews.load()&bit)!=0;},[&](bool on){
                            int next=on?(mask|bit):(mask&~bit);vehicleViews=next;preference(L"fpVehicleMask",next);
                        });
                    }
                    d->text(left,858,"All vehicles overrides individual selections while enabled.",16,0,0,PAPER);
                    d->text(left,888,cameraStatus(),17,0,0,PAPER);
                    hoverFinish();return 1;
                }
                if(expansionPanel==ExpansionPanel::Reload){
                    readJournal();
                    const char* labels[]={"Off","When empty","At 10%","At 25%"};
                    for(int slot=0;slot<2;++slot){
                        auto key=slot?"extended.assist.secondary":"extended.assist.primary";
                        auto id=std::string("Reload assistance|")+key;
                        int mode=desired.count(id)?(int)desired.at(id):0;
                        float y=232+slot*82;
                        d->text(left,y+20,slot?"Secondary weapon":"Primary weapon",19,0,0,PAPER);
                        for(int n=0;n<4;++n)if(namedButton(d,in,left+200+n*120,y,115,labels[n],mode==n,id+std::to_string(n),"utility")){
                            change_tuning("Reload assistance",key,n,n==0);
                            if(n)desired[id]=edits[id]=n;else{desired.erase(id);edits.erase(id);}
                            remaining.erase(id);pending.erase(id);unsaved.insert(id);refreshAppliedFields();
                            if(!writeJournal())strcpy(message,"Reload preference active. Could not save it.");
                        }
                    }
                    d->text(left,442,"Start a solo reload when the held weapon reaches the selected threshold.",17,0,0,PAPER);
                    d->text(left,980,message,18,0,0,PAPER);hoverFinish();return 1;
                }
                settingSwitch(218,"God mode",[&]{return godModeOn();},[&](bool on){setGodMode(on);preference(L"godMode",on);});
                d->text(left,282,"Prevent incoming damage to your solo Helldiver.",17,0,0,PAPER);
                settingSwitch(325,"Global infinite ammo",[&]{return masterAmmoOn();},[&](bool on){resetAmmoPolicy(on?1:0);});
                d->text(left,389,"Changing the default clears weapon exceptions. Set individual overrides on weapon pages.",17,0,0,PAPER);
                settingSwitch(432,"Allow beacon landings anywhere",[&]{return unrestrictedBeacons.load();},[&](bool on){unrestrictedBeacons=on;refreshAppliedFields();preference(L"freeBeacons",on);});
                d->text(left,496,"Relax the landing-surface check for mapped stratagems in solo play.",17,0,0,PAPER);
                settingSwitch(555,"First-person view on foot",[&]{return fpRequested.load();},setFpv);
                settingSwitch(680,"Knockback / ragdoll",[&]{return knockbackOn();},[&](bool on){setKnockback(on);preference(L"knockback",on);});
                d->text(left,744,"Yes: normal reactions. No: suppress received knockback and massive stagger in solo play.",17,0,0,PAPER);
                d->text(left,769,knockbackStatus(),16,0,0,PAPER);
                settingSwitch(850,"Pause mission timer",[&]{return timerWanted.load();},[&](bool on){timerWanted=on;preference(L"timerPause",on);});
                d->text(left,914,timerStatus<0?"Timer unavailable in this session.":"Pause or resume the host mission countdown.",17,0,0,PAPER);
                d->text(left,619,cameraStatus(),17,0,0,PAPER);
            }
            if(controls){
                for(unsigned device=0;device<2;++device){
                    const float ay=370+44*device;
                    const auto name=std::string(device?"Weapon menu (controller)":"Weapon menu (keyboard)")+"   "+(ammoDisplayKeys[device]?keyName(ammoDisplayKeys[device]):"Unassigned");
                    d->text(left,ay+22,name.c_str(),17,0,0,PAPER);
                    const auto id="settings/ammo-display-key/"+std::to_string(device);
                    if(namedButton(d,in,left+320,ay,168,"Mirror binding",0,id+"/assign","utility")){
                        waitingForRelease=true;capturingFpv=false;capturingAmmo=(int)(ammo_wheel::shortcutCount+device);capturing=true;
                    }
                    if(namedButton(d,in,left+500,ay,170,"Clear binding",ammoDisplayKeys[device]?0:-1,id+"/clear","utility")&&ammoDisplayKeys[device])saveDisplayKey(device,0);
                }
                const char* modes[]={"Independent shortcuts","Native ammo control"};
                d->text(left,478,"Ammunition selection mode",18,0,0,PAPER);
                if(button(d,in,left+320,458,350,modes[ammoCycleMode],0,"settings/ammo-cycle-mode")){
                    ammoCycleMode=(ammoCycleMode+1)%2;ammo_native_cycle_mode(ammoCycleMode);preference(L"ammoCycleMode",ammoCycleMode);
                }
                d->text(left,522,"Fire rate, fire mode, scope and other handling controls never select ammo.",15,0,0,PAPER);
                settingSwitch(554,"Arrow key navigation",[&]{return arrowNavigation;},[&](bool on){arrowNavigation=on;preference(L"arrowNav",on);});
                d->text(left,622,"Mirror your game's hold binding; tap reload remains native.",16,0,0,PAPER);
                d->text(left,675,"Ammunition shortcuts",21,HF_FACE_TITLE,0,ACCENT);
                for(unsigned i=0;i<ammoKeys.size();++i){
                    const float ay=700+44*i;
                    std::string name=std::string(ammoActionNames[i])+"    "+(ammoKeys[i]?keyName(ammoKeys[i]):"Unassigned");
                    d->text(left,ay+22,name.c_str(),18,0,0,PAPER);
                    const auto id="settings/ammo-key/"+std::to_string(i);
                    if(namedButton(d,in,left+320,ay,168,"Assign key",0,id+"/assign","utility")){
                        scanPresetKeys();waitingForRelease=true;capturingFpv=false;capturingAmmo=(int)i;capturing=true;
                    }
                    if(namedButton(d,in,left+500,ay,170,"Clear binding",ammoKeys[i]?0:-1,id+"/clear","utility")&&ammoKeys[i])saveAmmoKey(i,0);
                }
                d->text(left,936,"Choose unused game keys. Slots follow the equipped weapon, not the compact wheel order.",15,0,0,PAPER);
                d->text(left,650,"Ctrl+F searches; arrows and Enter navigate the editor.",15,0,0,PAPER);
            }
            if(controls){
                const float y=308;
                std::string label=std::string("First-person shortcut    ")+(fpKey?keyName(fpKey):"Unassigned");
                d->text(left,y+22,label.c_str(),19,0,0,PAPER);
                if(button(d,in,left+320,y,168,"Assign key",0)){waitingForRelease=true;capturingFpv=true;capturing=true;}
                if(button(d,in,left+500,y,170,"Clear binding",0)){fpKey=0;preference(L"fpKey",0);}
            }
        }else if(tab==settings_navigation::ModLibrary){
            using settings_navigation::LibraryPanel;
            d->text(left,172,"Mod library",26,HF_FACE_TITLE,0,ACCENT);
            if(namedButton(d,in,left,190,190,"Mod inventory",libraryPanel==LibraryPanel::Inventory,
                "settings/mod-library/inventory","navigation"))libraryPanel=LibraryPanel::Inventory;
            if(namedButton(d,in,left+202,190,190,"Mod conflicts",libraryPanel==LibraryPanel::Conflicts,
                "settings/mod-library/conflicts","navigation"))libraryPanel=LibraryPanel::Conflicts;
            if(libraryPanel==LibraryPanel::Inventory){
                d->text(left,251,"Active mods in SDK order and registered content; not a field-priority ranking.",18,0,0,PAPER);
                d->text(left,280,"New or unmapped registrations may require a restart. Replacement mods may only affect existing pages.",17,0,0,PAPER);
                static int top=0;static bool loaded=false;
                if(namedButton(d,in,left,304,190,"Refresh inventory",0,"settings/mod-library/refresh-inventory","utility")||!loaded){refreshModInventory();loaded=true;top=0;}
                d->text(left+205,324,(std::to_string(modInventory.size())+" inventory entries").c_str(),17,0,0,PAPER);
                if(in->wheel&&devHit(in,left,358,d->width-left-24,576))top=limit(top+(in->wheel>0?-3:3),(int)modInventory.size()-10);
                top=limit(top,(int)modInventory.size()-10);
                for(int i=0;i<10&&top+i<(int)modInventory.size();++i){
                    const auto& item=modInventory[top+i];float yy=358+i*58;
                    d->clip_push(left,yy,d->width-24,yy+56);
                    d->text(left,yy+13,(item.title+" / "+item.kind).c_str(),18,0,0,item.status=="Mapped tuner page"?ACCENT:PAPER);
                    d->text(left,yy+35,(item.mod+" | "+item.status).c_str(),16,0,0,PAPER);
                    d->clip_pop();
                }
                d->text(left,952,"Armor and texture-only replacements need a supported registration or mapping; no guessed tuners.",17,0,0,PAPER);
            }else{
                d->text(left,251,"Read-only evidence: saved external entries, HFE requests and inspected scalar tuners.",18,0,0,PAPER);
                d->text(left,279,"Loader order may affect priority. Stock editor / Local Stats may outrank HFE.",18,0,0,PAPER);
                d->text(left,307,"Reset releases HFE only. No external files are changed.",18,0,0,PAPER);
                static std::vector<int> candidates;static int top=0;static bool loaded=false;
                if(namedButton(d,in,left,329,190,"Refresh evidence",0,"settings/mod-library/refresh-conflicts","utility")||!loaded||refreshConflictList){
                    refreshConflictList=false;
                    readExternalValues(true);candidates=ownershipCandidates();top=0;loaded=true;
                }
                auto count="Known candidates: "+std::to_string(candidates.size())+" (not an exhaustive scan)";
                d->text(left+205,349,count.c_str(),17,0,0,PAPER);
                if(in->wheel&&devHit(in,left,385,d->width-left-24,528))top=limit(top+(in->wheel>0?-3:3),(int)candidates.size()-8);
                top=limit(top,(int)candidates.size()-8);
                for(int i=0;i<8&&top+i<(int)candidates.size();++i){
                    int index=candidates[top+i];const auto& field=fields[index];auto evidence=ownershipFor(field);
                    auto pg=std::upper_bound(pages.begin(),pages.end(),index,[](int n,const Page& p){return n<p.first;});
                    std::string label=(pg==pages.begin()?std::string():std::string(std::prev(pg)->name)+" / ")+field.label;
                    auto state=hfe::statState(evidence);float yy=385+i*66;
                    unsigned color=state==hfe::StatState::Conflict?HF_RGBA(192,147,231,255):hfe::externalEvidence(evidence)?HF_RGBA(226,173,79,255):PAPER;
                    d->clip_push(left,yy,d->width-24,yy+64);
                    d->text(left,yy+12,(label+" - "+hfe::stateLabel(state)).c_str(),18,0,0,color);
                    d->text(left,yy+34,hfe::evidenceText(evidence).c_str(),16,0,0,PAPER);
                    auto source=evidence.sdkBaseMod.empty()?std::string():("SDK base: "+evidence.sdkBaseMod+"  ");
                    if(evidence.externalFile)source+="Saved evidence: "+evidence.fileSource;
                    d->text(left,yy+53,source.c_str(),15,0,0,PAPER);d->clip_pop();
                }
                if(candidates.empty())d->text(left,405,"No candidates observed yet. Browse tuners or refresh after editing.",18,0,0,PAPER);
                d->text(left,952,"Export logs for read-only loader diagnostics. Mod log presence does not prove a stat owner.",17,0,0,PAPER);
            }
        }else if(tab==13){
            d->text(left,172,"Interface",26,HF_FACE_TITLE,0,ACCENT);
            settingSwitch(220,"Opaque background",[&]{return coverHud;},[&](bool v){coverHud=v;preference(L"opaqueBackdropV2",v);});
            settingSwitch(277,"Show menu logo",[&]{return devLogoVisible;},[&](bool v){devLogoVisible=v;preference(L"userLogo",v);});
            settingSwitch(334,"Show help on hover",[&]{return followHover;},[&](bool v){followHover=v;preference(L"hoverHelp",v);});
            settingSwitch(391,"Remember last tuner",[&]{return rememberNavigation;},[&](bool v){rememberNavigation=v;preference(L"rememberTuner",v);if(!v&&pref[0]){WritePrivateProfileStringW(L"screen",L"lastCatalogPage",nullptr,pref);storedNavigationKey.clear();}});
            if(button(d,in,left,465,320,("Interface scale   "+std::to_string(scalePercent)+"%").c_str(),0)){
                scalePercent=scalePercent==100?75:std::min(100,scalePercent+5);preference(L"scale",scalePercent);
            }
            d->text(left,874,coverHud?"Opaque background is active.":"Live game background is dimmed.",17,0,0,PAPER);
            d->text(left,905,"Native HUD visibility is unchanged by this setting.",17,0,0,PAPER);
            drawAmmoWheelPreview(d,in,left);
            const char* themes[]={"Crimson","Glacier","Amber","Violet","Jade"};
            static bool palette=false;
            if(namedButton(d,in,left,524,364,"Accent theme",palette,"settings/accent","dropdown",themes[theme],ACCENT))palette=!palette;
            if(palette)for(int n=0;n<COUNT(themes);++n){
                if(namedButton(d,in,left,570+n*45,364,themes[n],theme==n,"settings/color/"+std::to_string(n),"utility",nullptr,themeColors[n])){
                    theme=n;preference(L"theme",theme);palette=false;break;
                }
            }
        }else if(tab==10){
            settingSwitch(153,"Menu sounds",[&]{return hoverEnabled.load();},[&](bool v){hoverEnabled=v;if(!v)playPending=0;preference(L"sound",v);});
            auto sourceName=[&](int id)->std::string{return id==0?"Mute":id<COUNT(menuCues)?menuCues[id].label:"WAV / "+samples[id-COUNT(menuCues)].name;};
            static int open=0,top=0;int total=COUNT(menuCues)+(int)samples.size();
            for(int i=1;i<COUNT(menuCues);i++){
                float y=232+(i-1)*60;int src=cueSource[i].load(),gain=cueGain[i].load();
                auto inputCopy=*in;if(open){inputCopy.pressed=0;inputCopy.down=0;}auto rowIn=&inputCopy;
                if(namedButton(d,rowIn,left,y,440,menuCues[i].label,open==i,"audio/"+std::to_string(i),"dropdown",sourceName(src).c_str())){open=i;top=0;}
                if(button(d,rowIn,left+452,y,100,"Preview",0)&&hoverEnabled)playPending=i;
                auto key=L"cue"+std::to_wstring(i)+L"gain";
                bool wav=src>=COUNT(menuCues);int step=wav?10:100;
                if(settingsTunerButton(d,rowIn,left+566,y,46,-1,gain?0:-1)){gain=std::max(0,gain-step);cueGain[i]=gain;WritePrivateProfileStringW(L"audio",key.c_str(),std::to_wstring(gain).c_str(),pref);}
                if(settingsTunerButton(d,rowIn,left+765,y,46,1,gain<100?0:-1)){gain=std::min(100,gain+step);cueGain[i]=gain;WritePrivateProfileStringW(L"audio",key.c_str(),std::to_wstring(gain).c_str(),pref);}
                d->text(left+682,y+20,gain==0?"Muted":wav?(std::to_string(gain)+"%").c_str():"Game mix",18,0,1,PAPER);
            }
            d->text(left,710,"WAV cues have independent volume. Native cues use the game mix.",18,0,0,PAPER);
            d->text(left,744,nativeAudioStatus(),17,0,0,PAPER);
            const char* runnerLabels[]={"Arcade music","Jump / reward","Arcade impact"};
            for(int i=0;i<3;++i){
                float y=776+48*i;int gain=runnerGain[i].load();
                d->text(left,y+22,runnerLabels[i],18,0,0,PAPER);
                if(!open){
                    if(settingsTunerButton(d,in,left+328,y,48,-1,gain?0:-1))gain=std::max(0,gain-10);
                    if(settingsTunerButton(d,in,left+476,y,48,1,gain<100?0:-1))gain=std::min(100,gain+10);
                    if(gain!=runnerGain[i]){runnerGain[i]=gain;WritePrivateProfileStringW(L"audio",(L"runnerGain"+std::to_wstring(i)).c_str(),std::to_wstring(gain).c_str(),pref);}
                }
                d->text(left+426,y+22,(std::to_string(gain)+"%").c_str(),18,0,1,PAPER);
            }
            if(open){
                float px=left+28,py=242;
                if(total>9){
                    if(button(d,in,px+408,py,95,"Previous",top>0?0:-1))top=limit(top-8,total-9);
                    if(button(d,in,px+408,py+45,95,"More",top<total-9?0:-1))top=limit(top+8,total-9);
                }
                if(in->wheel)top=limit(top+(in->wheel>0?-2:2),total-9);
                d->rect(px-3,py-3,px+406,py+std::min(total,9)*43,DARK,ACCENT,1);
                if((in->pressed&HF_MOUSE_LEFT)&&!devHit(in,px,py,406,std::min(total,9)*43)&&!devClickClaimed)open=0;
                for(int n=top;open&&n<std::min(total,top+9);n++){
                    if(namedButton(d,in,px,py+(n-top)*43,400,sourceName(n).c_str(),cueSource[open]==n,"audio/option/"+std::to_string(n),"utility")){
                        int action=open;open=0;cueSource[action]=n;auto key=L"cue"+std::to_wstring(action);
                        WritePrivateProfileStringW(L"audio",key.c_str(),hfjson::Wide(sourceName(n)).c_str(),pref);
                        if(hoverEnabled)playPending=action;
                    }
                }
            }
        }else if(tab==6){reportPanel(d,in,left);
        }else if(tab==settings_navigation::Update){
            d->text(left,170,current_update::title,24,HF_FACE_TITLE,0,ACCENT);
            scrollDoc=current_update::scroll(scrollDoc,in->wheel);
            scrollbar(d,in,current_update::scrollbarId,d->width-44,current_update::count,scrollDoc,current_update::visible);
            for(int i=0;i<current_update::visible && scrollDoc+i<current_update::count;++i){
                const auto& row=current_update::rows[scrollDoc+i];
                const float y=226+33*i;
                if(row.heading){
                    d->text(left,y,row.text,21,HF_FACE_TITLE,0,ACCENT);
                }else{
                    d->rect(left+3,y-3,left+9,y+3,ACCENT,0,0);
                    d->text(left+22,y,row.text,18,0,0,PAPER);
                }
            }
        }else{
            int count=COUNT(credits);
            if(in->wheel)scrollDoc=limit(scrollDoc+(in->wheel>0?-4:4),count-22);
            for(int i=0;i<22 && i+scrollDoc<count;i++)d->text(left,165+33*i,credits[i+scrollDoc],17,0,0,PAPER);
        }
        d->text(left,980,message,19,0,0,PAPER);hoverFinish();return 1;
    }
    if(!searching && !editing && !typingField && !picking && !modal && page>=0)browseHistory.visit(page);
    auto categoryGroup="categories/"+std::to_string(area);
    const auto subs=flowList(categoryGroup,subgroups[area]);
    static int subTop=0,lastArea=-1;static std::string lastSub;
    float tabWidth=143;
    if(area==5)for(const auto& label:subs)
        tabWidth=std::max(tabWidth,float(d->text_width(label.c_str(),19,0))+22.f);
    int capacity=std::max(1,(int)((d->width-136)/tabWidth));
    bool paged=(int)subs.size()>capacity;
    int visibleSubs=paged?capacity:(int)subs.size();
    if(lastArea!=area||lastSub!=sub){
        auto it=std::find(subs.begin(),subs.end(),sub);
        subTop=limit((int)(it-subs.begin()),(int)subs.size()-visibleSubs);
        lastArea=area;lastSub=sub;
    }
    float start=left;
    if(paged){
        if(button(d,in,left,187,40,"<",0))subTop=limit(subTop-1,(int)subs.size()-capacity);
        if(button(d,in,d->width-left-40,187,40,">",0))subTop=limit(subTop+1,(int)subs.size()-capacity);
        start+=44;
    }
    float subWidth=(d->width-2*start)/std::max(1,visibleSubs);
    for(int i=0;i<visibleSubs;i++){
        const auto& label=subs[subTop+i];
        flowSlot(categoryGroup,label,subs,{start+i*subWidth,187,subWidth-2,40});
        bool faction=area==5 && (label=="Automatons"||label=="Illuminate"||label=="Terminids");
        float inset=faction?36.f:0;
        if(faction){ensureArt();drawFactionEmblem(d,label,start+i*subWidth,187);}
        if(namedButton(d,in,start+i*subWidth+inset,187,subWidth-2-inset,label.c_str(),sub==label,"category/"+std::to_string(area)+"/"+label,"navigation")){
            if(hoverEnabled)playPending=7;sub=lastSub=lastGroup[area]=label;search[0]=0;filter();
        }
    }
    auto columns=flowList("columns",{"items","sections","tuners"});
    float available=d->width-left-52-32;
    auto weight=[&](const std::string& col){
        float fallback=col=="items"?.225f:col=="sections"?.16f:.615f;
        auto it=devOverrides.find("layout/weight/"+col);
        return it==devOverrides.end()?fallback:std::clamp(it->second.w,.07f,.85f);
    };
    float totalWeight=weight("items")+weight("sections")+weight("tuners");
    float colX=left,mid=0,midWidth=0;
    y=245;
    devHorizontalTrim(d,"panel/outline","Content frame",{12,234,d->width-44,584},0,ACCENT,1.5f,20);
    for(const auto& col:columns){
        float width=available*weight(col)/totalWeight;
        if(col=="items"){x=colX;side=width;}
        if(col=="sections"){mid=colX;midWidth=width;}
        if(col=="tuners"){right=colX;rw=width;}
        flowSlot("columns",col,columns,{colX,y,width,40});
        if(col!=columns.front())devTrim(d,"divider/"+col,"Column divider",{colX-5,y,2,818-y},ACCENT);
        if(devMode && col!=columns.back()){
            auto next=std::find(columns.begin(),columns.end(),col)+1;
            splitters.push_back({col,*next,colX+width+7,weight(col),weight(*next),available/totalWeight});
        }
        colX+=width+16;
    }
    char text[384];snprintf(text,sizeof text,"%s",*search?search:(searching?"":"Search: type a page or weapon name"));
    float searchX=x,searchWidth=side;
    if(side>=240 && !devMode){
        const bool canBack=browseHistory.canBack()&&!modal&&!picking&&!editing&&!typingField;
        const bool canForward=browseHistory.canForward()&&!modal&&!picking&&!editing&&!typingField;
        if(button(d,in,x,y,36,"<",canBack?0:-1,"history/back")&&canBack){browseTo(browseHistory.back());hoverFinish();return 1;}
        if(button(d,in,x+39,y,36,">",canForward?0:-1,"history/forward")&&canForward){browseTo(browseHistory.forward());hoverFinish();return 1;}
        searchX+=78;searchWidth-=78;
    }
    if(namedButton(d,in,searchX,y,searchWidth,text,searching,"search/items","search")){typingField=false;searching=1;editing=picking=0;}
    if((in->pressed&HF_MOUSE_LEFT)&&!devHit(in,devBox({searchX,y,searchWidth,40},devStyle("search/items","search"))))searching=0;
    auto itemGroup=[&](int i){auto& g=pageRoutes[filtered[i]].group;return g.empty()?sub:g;};
    auto statGroup=[&](int i){return sectionName(fields[pages[page].first+shown[i]]);};
    for(unsigned i=0;i<in->key_count;i++){
        unsigned k=in->keys[i];char *buf=searching?search:number;size_t n=strlen(buf);char ch=0;
        if(!searching && !editing && !typingField && !modal && matches && (k==VK_PRIOR || k==VK_NEXT)){
            auto at=std::find(filtered.begin(),filtered.begin()+matches,page)-filtered.begin();
            int next=limit(int(at)+(k==VK_NEXT?1:-1),matches-1);
            page=filtered[next];lastItem[{area,sub}]=page;firstPage=next;firstField=selected=0;arrange();
            continue;
        }
        if(!searching && !editing)continue;
        if(k==VK_RETURN){if(editing && !replaceOnKey && page>=0)commit(fields.data()+pages[page].first+selected,0);searching=editing=0;continue;}
        if(k==VK_BACK){continue;}
        if(k>='0'&&k<='9')ch=(char)k;
        else if(k>=VK_NUMPAD0 && k<=VK_NUMPAD9)ch=(char)('0'+k-VK_NUMPAD0);
        else if(searching && k>='A'&&k<='Z')ch=(char)tolower((int)k);
        else if(searching && k==VK_SPACE)ch=' ';
        else if(k==VK_OEM_MINUS || k==VK_SUBTRACT)ch='-';
        else if(k==VK_DECIMAL || k==VK_OEM_PERIOD)ch='.';
        if(ch && editing){wheelEdited=false;if(replaceOnKey){n=0;replaceOnKey=false;}}
        if(ch && n<46){buf[n]=ch;buf[n+1]=0;if(searching)filter();}
        if(editing&&page>=0&&*number){
            const auto& f=fields[pages[page].first+selected];char* tail;double parsed=strtod(number,&tail);
            if(auto effect=numericEffect(f)){
                if(ch&&!*tail&&isfinite(parsed))
                    pending[identity(f)]={pages[page].first+selected,double(effect_tuner::closest(*effect,parsed)),false};
            }else if(!*tail&&isfinite(parsed)&&(f.type==HF_TYPE_F32||trunc(parsed)==parsed))
                pending[identity(f)]={pages[page].first+selected,std::clamp(parsed,f.low,f.high),false};
        }
    }
    if(!devMode&&!modal&&(searching||editing)&&repeatBackspace(in,searching?static_cast<const void*>(search):static_cast<const void*>(number))){
        char* buf=searching?search:number;size_t n=strlen(buf);if(n){if(editing)wheelEdited=false;if(editing&&replaceOnKey){buf[0]=0;replaceOnKey=false;}else buf[n-1]=0;if(searching)filter();}
    }
    static unsigned appliedLayoutRevision=0;
    if(appliedLayoutRevision!=layoutRevision){
        appliedLayoutRevision=layoutRevision;int original=page;filter();
        if(original>=0&&std::find(filtered.begin(),filtered.begin()+matches,original)!=filtered.begin()+matches){page=original;arrange();}
    }
    std::map<std::string,std::vector<std::string>> itemOrders;
    if(devMode)for(int i=0;i<matches;++i)itemOrders[pageRoutes[filtered[i]].group].push_back(pages[filtered[i]].name);
    const auto itemScope="items/"+std::to_string(area)+"/"+sub;
    auto itemLines=paneEntries(d,in,dt,0,itemScope,matches,firstPage,x,side,itemGroup);
    if(!itemLines.empty()&&itemLines.front().sticky){
        d->clip_push(x,294,x+side,818);
        paneHeading(d,in,itemScope,itemLines.front(),x,side,true,&paneStates[0]);
        d->clip_pop();
    }
    listClipTop=paneContentTop(itemLines);
    d->clip_push(x,listClipTop,x+side,818);listClipping=true;
    for(const auto& line:itemLines){
        if(line.sticky)continue;
        if(line.header){paneHeading(d,in,itemScope,line,x,side);continue;}
        int i=line.index;float rowY=line.y;
        int p=filtered[i];
        if(devMode)flowSlot(itemScope+"/"+pageRoutes[p].group,pages[p].name,itemOrders[pageRoutes[p].group],{x,rowY,side,40});
        drawPageIcon(d,p,x,rowY);
        if(button(d,in,x+37,rowY,side-37,pages[p].name,page==p,"item/select/"+std::to_string(p))){page=lastItem[{area,sub}]=p;arrange();searching=0;message[0]=0;}
    }
    listClipping=false;listClipTop=294;d->clip_pop();
    if(page<0 && (!pending.empty() || !unsaved.empty()) && button(d,in,d->width-200,845,176,"Apply changes",2))applyPending();
    if(!matches)d->text(x,315,"No matching pages",20,HF_FACE_BODY,0,PAPER);
    if(page>=0){
        const Page *p=pages.data()+page;
        static int seenPage=-1;
        static std::vector<int> lastSlots;
        // A page may own several independent ammunition channels. Track their effective
        // pending/applied counts rather than using the display name of the parent weapon.
        std::vector<int> slots;
        for(int i=0;i<p->count;++i){
            const auto& field=fields[p->first+i];
            if(!field.target||!field.key)continue;
            if(!strcmp(field.key,"extended.ammo.slots"))slots.push_back(addedAmmoSlots(field.target));
            else if(!strcmp(field.key,spray_profiles::countKey))slots.push_back(spraySlots(field.target));
        }
        if(seenPage==page&&slots!=lastSlots){
            int top=paneCurrentIndex(paneStates[2]);
            int topField=top>=0&&top<(int)shown.size()?shown[top]:-1;
            auto keep=selected,wasEditing=editing;arrange();
            if(std::find(shown.begin(),shown.end(),keep)!=shown.end()){selected=keep;editing=wasEditing;}
            auto at=std::find(shown.begin(),shown.end(),topField);
            if(at!=shown.end())firstField=int(at-shown.begin());
            else firstField=limit(top,(int)shown.size()-1);
        }seenPage=page;lastSlots=slots;
        static int sectionTop=0,sectionPage=-1,followedSection=-1;
        const bool diverPage=!strcmp(p->name,"Helldiver");
        auto family=[&](int i){auto name=sectionFamily(sections[i]);return name.empty()?(diverPage?std::string():sections[i]):name;};
        if(sectionPage!=page){sectionTop=std::max(0,section);sectionPage=page;followedSection=-1;}
        devLabel(d,"heading/sections","Stat sections",mid+5,y+20,26,PAPER,HF_FACE_TITLE);
        auto pageScope=std::to_string(page)+"/"+p->name;
        auto secScope="sections/"+pageScope;
        auto statScope="tuners/"+pageScope;
        auto previousQuery=fieldQuery;textKeys(in,fieldQuery,48,typingField);
        if(previousQuery!=fieldQuery)arrange();
        std::string fieldPrompt=(typingField||!fieldQuery.empty())?fieldQuery:("Find a stat in "+std::string(p->name)+":");
        if(namedButton(d,in,right,y,rw,fieldPrompt.c_str(),typingField,"search/stats","search")){
            if(!typingField&&!fieldQuery.empty()){fieldQuery.clear();arrange();}
            typingField=true;searching=editing=0;
        }
        if((in->pressed&HF_MOUSE_LEFT)&&!devHit(in,devBox({right,y,rw,40},devStyle("search/stats","search"))))typingField=false;
        // The previous tuner frame supplies the actual active section, not the clicked destination.
        // Reveal only when it changes so the middle column can still be browsed manually.
        const int revealSection=section!=followedSection?section:-1;
        followedSection=section;
        auto sectionLines=paneEntries(d,in,dt,1,secScope,(int)sections.size(),sectionTop,mid,midWidth,family,false,false,revealSection);
        // Process a navigation click before laying out tuners, without filtering the list.
        // The trim is drawn from the actual scroll position, not the requested destination.
        if(!sectionLines.empty()&&sectionLines.front().sticky){
            d->clip_push(mid,294,mid+midWidth,818);
            paneHeading(d,in,secScope,sectionLines.front(),mid,midWidth,true,&paneStates[1]);
            d->clip_pop();
        }
        listClipTop=paneContentTop(sectionLines);
        d->clip_push(mid,listClipTop,mid+midWidth,818);listClipping=true;
        for(const auto& line:sectionLines){
            if(line.sticky)continue;
            if(line.header){paneHeading(d,in,secScope,line,mid,midWidth);continue;}
            int index=line.index;float rowY=line.y;auto name=sectionFamily(sections[index]);
            if(devMode)flowSlot("stat sections/"+std::string(p->name),sections[index],sections,{mid,rowY,midWidth,40});
            auto label=name.empty()?sections[index]:sections[index].substr(name.size()+3);
            if(namedButton(d,in,mid,rowY,midWidth,label.c_str(),section==index?5:0,"section/select/"+sections[index])){
                auto target=sections[index];
                if(!fieldQuery.empty()){fieldQuery.clear();arrange();}
                auto at=std::find_if(shown.begin(),shown.end(),[&](int i){return sectionName(fields[p->first+i])==target;});
                if(at!=shown.end()){firstField=int(at-shown.begin());tunerJump=true;}
                typingField=searching=false;
            }
        }
        listClipping=false;listClipTop=294;d->clip_pop();
        if(auto obj=pageObjects.find(page);obj!=pageObjects.end()){
            const auto& item=*obj->second;
            if(support_equipment::isCallIn(item)){
                auto summary=support_equipment::description(item);
                d->clip_push(x,830,d->width-342,868);
                d->text(x,846,summary.c_str(),17,0,0,PAPER);
                d->clip_pop();
            }else if(item.id.rfind("mod/",0)==0)
                d->text(x,846,item.detail.c_str(),17,0,0,ACCENT);
        }
        if(shown.empty())d->text(right,315,"No matching fields",20,0,0,PAPER);
        static float popY=0,popX=0,popW=0;
        auto statLines=paneEntries(d,in,dt,2,statScope,(int)shown.size(),firstField,right,rw,statGroup,true,tunerJump);
        tunerJump=false;
        const bool sticky=!statLines.empty()&&statLines.front().sticky;
        int top=sticky?statLines.front().index:paneCurrentIndex(paneStates[2]);
        section=-1;
        if(top>=0&&top<(int)shown.size()){
            auto at=std::find(sections.begin(),sections.end(),statGroup(top));
            if(at!=sections.end())section=int(at-sections.begin());
        }
        std::map<std::string,std::vector<std::string>> fieldGroups;
        if(devMode)for(int local:shown){
            const auto& f=fields[p->first+local];fieldGroups[sectionName(f)].push_back(identity(f));
        }
        // Cache catalog-based notes per arranged page; no live reads or tuner writes.
        static unsigned notesRevision=~0u;
        static std::map<std::string,section_notes::Note> sectionNotes;
        if(notesRevision!=paneRevision){
            notesRevision=paneRevision;sectionNotes.clear();
            for(int local:shown){
                const auto& field=fields[p->first+local];auto& note=sectionNotes[sectionName(field)];
                if(field.native)section_notes::collect(note,*field.native,nativeCatalog,p->name);
                else note.unmappedShared=note.unmappedShared||field.shared!=0;
            }
            for(auto& entry:sectionNotes)entry.second.purpose=section_notes::purpose(entry.first,entry.second.statusSlots);
        }
        std::string hoveredHeader;
        bool oneClicked=false,familyClicked=false;
        const auto clipboardFamily=vehicleClipboardPage>=0?vehicleClass(pages[vehicleClipboardPage].name):std::string();
        auto vehicleStat=[&](const Field& field){
                const auto* row=field.native;
                return row && row->object && row->object->category=="vehicles" && row->Live()
                    && !row->shared && !field.shared && (!row->Whole()||
                        (row->component=="HealthComponentData"&&row->type==HF_TYPE_I32&&row->label=="Health"))
                    && !row->Valued() && !row->toggle
                    && row->pick.empty() && row->choice.empty() && !row->code && !field.count
                    && field.low<=field.high
                    && vehicle_ui::sharedTargets(nativeCatalog,*row).empty();
            };

        auto drawTunerHeader=[&](const PaneEntry& line){
            const auto& note=sectionNotes[line.group];
            tunerSectionBand(d,statScope,line,right,rw,note);
            if(in->y>=294&&in->y<818&&devHit(in,right,line.y,rw,20)){
                hoveredHeader=line.group;auto detail=section_notes::detail(note);
                if(!detail.empty())hoveredHeader+="  |  "+detail;
            }
        };
        // Draw the sticky band once, then clip scrolling controls below its visible edge.
        // Its natural successor remains in the scrolling list until it takes over.
        if(sticky){
            d->clip_push(right,294,right+rw,818);
            drawTunerHeader(statLines.front());
            d->clip_pop();
        }
        listClipTop=paneContentTop(statLines);
        HfInput tunerInput=*in;
        if(tunerInput.y<listClipTop||tunerInput.y>=818){
            tunerInput.y=-10000;tunerInput.pressed=0;
        }
        d->clip_push(right,listClipTop,right+rw,818);listClipping=true;
        for(const auto& line:statLines){
            if(line.sticky)continue;
            if(line.header){drawTunerHeader(line);continue;}
            if(line.y+40<=listClipTop)continue;
            const HfInput* in=&tunerInput;
            int i=line.index;float rowY=line.y;
            const Field*f=fields.data()+p->first+shown[i];HfField key=descriptor(f);HfLiveValue v{};
            if(devMode)flowSlot("fields/"+std::string(p->name)+"/"+line.group,identity(*f),fieldGroups[line.group],{right,rowY,rw,40});
            auto hoverBox=devBox({right,rowY,rw,40},devStyle("field/"+std::string(p->name)+"/"+identity(*f),"row"));
            if(devHit(in,hoverBox)){
                hoverField=f;
            }
            int ok=1;bool original=false,queueMovement=false;int mode=0;
            if(planetary(*f)){mode=(!strcmp(f->component,"WarEffect")?war::get:planets::get)((unsigned)f->ref,f->key);ok=mode!=-2;}
            else if(faction_batch::isControl(*f)){v.now.number=v.base.number=1;v.now.type=v.base.type=HF_TYPE_F32;}
            else if(f->native)ok=stockAccess(*f->native,v,nullptr,false);
            else if(f->target){
                MovementReadback movement;
                if(read_movement_value(f->target,f->key,movement)){
                    bool configured=read_tuning(f->target,f->key,&v.now.number);
                    if(!configured && movement.available)v.now.number=movement.current;
                    else if(!configured && movement.templateKnown)v.now.number=movement.templateValue;
                    ok=configured||movement.available||movement.templateKnown;
                    queueMovement=!ok&&f->type==HF_TYPE_F32&&!f->count;
                    if(movement.stockKnown)v.base.number=movement.stock;
                    else if(movement.baselineKnown)v.base.number=movement.baseline;
                }else{
                    v.now.number=f->base;original=!read_tuning(f->target,f->key,&v.now.number);
                }
            }
            else ok=api->get_live(owner,f->ref,&key,&v);
            bool canReset=ok||desired.count(identity(*f))||edits.count(identity(*f))||pending.count(identity(*f));
            if(canReset&&hoverField==f&&(in->pressed&HF_MOUSE_RIGHT)){selected=shown[i];commit(f,1);}
            if(ok)rememberScalarBaseline(*f,v);
            auto evidence=ownershipFor(*f,&v,ok!=0);
            auto rowLabel=hfe::ownershipPrefix(evidence)+f->label;
            if(shodan_reload::field(f->component,f->ref,f->offset))rowLabel+=" [reload ref]";
            auto draft=pending.find(identity(*f));bool staged=draft!=pending.end();
            if(staged && !draft->second.reset){v.now.number=draft->second.value;mode=(int)v.now.number;original=false;}
            if(!staged&&!f->native&&f->key&&!strcmp(f->key,"extended.StratagemDefinition.multiple_vehicle"))
                v.now.number=((uint32_t)v.now.number&HF_TRAIT_VEHICLE)==0;
            bool armorBase=f->target && f->key && !strcmp(f->key,"extended.armor.passive");
            const auto effect=numericEffect(*f);
            const bool slideScaleRow=f->key&&strstr(f->key,".effect_oxygenator_");
            if(staged&&draft->second.reset&&(effect||slideScaleRow))v.now.number=0;
            const bool boostRow=f->key&&(!strcmp(f->key,"extended.armor.effect_slide_boost")||armor_menu::slide==f->key);
            const bool automatic=boostRow&&automaticSlide(f->target);
            if(automatic){v.now.number=1;canReset=false;}
            const bool shareReset=!automatic&&armor_share::restoreDefault(v.now.number,staged&&draft->second.reset);
            const bool showingArmorBase=armorBase&&shareReset;
            const int observedArmorBase=showingArmorBase?basePassiveFor(f->target):-1;
            if(showingArmorBase&&observedArmorBase>=0)v.now.number=observedArmorBase;
            char val[96];
            if(ok){if(f->type==HF_TYPE_F32)snprintf(val,sizeof val,"%s",hfe::tunerNumber(v.now.number).c_str());else snprintf(val,sizeof val,"%.0f",v.now.number);}else {
                auto why=equipmentStatus.find(f->native);
                snprintf(val,sizeof val,"%s",why!=equipmentStatus.end()&&why->second?why->second:"Unavailable");
            }
            if(ok && planetary(*f)){const char* names[]={"Original","Surge x10","Suppress"};const char* mods[]={"Original",f->high==1?"Added":"+40 seconds",""," +10 seconds","+20 seconds","+60 seconds"};strcpy(val,mode<0?"Mixed":!strcmp(f->component,"WarEffect")?mods[mode]:names[mode]);}
            else if(ok && f->count){for(int j=0;j<f->count;j++){auto& c=options[f->options+j];if(c.value==v.now.number){snprintf(val,sizeof val,"%s",c.label);break;}}}
            else if(original)snprintf(val,sizeof val,"%s",hfe::tunerNumber(f->base).c_str());
            // A catalog or community reference is useful even before the live record
            // becomes readable, but it never makes a disabled editor writable.
            if(!ok&&!staged){
                if(f->native&&f->native->hasBase)
                    snprintf(val,sizeof val,"Stock: %s (live unavailable)",hfe::tunerNumber(f->native->base).c_str());
                else {MovementReadback reference;
                    if(read_movement_value(f->target,f->key,reference)&&reference.referenceKnown)
                        snprintf(val,sizeof val,"Ref: %s (live unavailable)",hfe::tunerNumber(reference.reference).c_str());
                }
            }
            if(f->native && ammo_ui::factory(ammo_ui::role(*f->native))){
                auto id=ammo_ui::factoryId(*f->native);
                if(!ok && id && !staged){
                    auto name=ammo_ui::namedRound(*f->native);
                    if(name.empty()){
                        for(int j=0;j<f->count;++j)if(options[f->options+j].value==id){name=options[f->options+j].label;break;}
                    }
                    if(name.empty())name="Projectile "+std::to_string(id);
                    snprintf(val,sizeof val,"%s (catalog default)",name.c_str());
                }else if(ok && !v.now.number)strcpy(val,"No projectile assigned");
            }else if(f->key && ammo_ui::bindingKey(f->key) && ok && !v.now.number)strcpy(val,"Not assigned");
            if(f->native&&f->native->choice=="pod"&&!ok&&!f->native->options.empty())
                snprintf(val,sizeof val,"%s (catalog)",f->native->options.front().label.c_str());
            if(faction_batch::isControl(*f))snprintf(val,sizeof val,"%sx",hfe::tunerNumber(v.now.number).c_str());
            if(effect)snprintf(val,sizeof val,"%s",effect_tuner::format(*effect,effect_tuner::amount(*effect,v.now.number)).c_str());
            const bool binary=f->target&&f->key&&!f->native&&effect_tuner::binary(f->key);
            const bool check=binary||(!planetary(*f)&&((f->native&&f->native->toggle)||(f->low==0&&f->high==1&&f->type!=HF_TYPE_F32)));
            if(showingArmorBase&&observedArmorBase<0)strcpy(val,"Original (unverified)");
            else if(showingArmorBase&&observedArmorBase==0)strcpy(val,"Standard Issue");
            if(check && !automatic && staged && draft->second.reset){double stock;if(originalValue(*f,stock,&v,ok!=0))v.now.number=stock;}
            if(binary&&ok)strcpy(val,v.now.number==2?"On":v.now.number==1?"Off":"Default");
            else if(check && ok)strcpy(val,v.now.number?"Yes":"No");

            if(!staged && f->target && !strcmp(f->target,"Helldiver")){
                MovementReadback sample;double request=0;
                if(read_movement_value(f->target,f->key,sample)){
                    if(read_tuning(f->target,f->key,&request)){
                        const auto status=hfe::movementStatus(sample,request);
                        if(!sample.available)snprintf(val,sizeof val,"%s (%s)",hfe::tunerNumber(request).c_str(),sample.templateKnown?hfe::movementStatusText(status):"waiting for record");
                        else snprintf(val,sizeof val,"%s (%s %s)",hfe::tunerNumber(request).c_str(),sample.activeRecord?"active":"record",hfe::tunerNumber(sample.current).c_str());
                    }else if(!sample.available && sample.templateKnown)
                        snprintf(val,sizeof val,"%s (template)",hfe::tunerNumber(sample.templateValue).c_str());
                }
            }
            if(staged && draft->second.reset)strcpy(val,"Release HFE override");
            std::string rowId="field/"+std::string(p->name)+"/"+identity(*f);DevStyle rowBase;auto rowStyle=devStyle(rowId,"row",rowBase);
            auto row=devBox({right,rowY,rw,40},rowStyle,16,16);
            float yy=row.y,rx=row.x;
            devRegister(rowId,"row",f->label,row,rowBase);if(rowStyle.hidden)continue;devRowHeight=row.h-40;
            bool numeric=!check&&!planetary(*f)&&(!f->count||effect);

            capControl=true;
            bool applied=desired.count(identity(*f))||edits.count(identity(*f));
            bool merged=devMerge&&!numeric&&!check;
            const bool ammoAction=!numeric && !check && f->key && (!strcmp(f->key,"extended.ammo.third") || !strcmp(f->key,"extended.ammo.fourth") || !strcmp(f->key,"extended.ammo.firstExtra"));
            const bool armorAction=armorBase;
            const bool cycleAction=f->target && f->key && !strcmp(f->key,"extended.ammo.slots");
            const bool shareAction=f->target&&f->key&&!f->native&&!armor_share::destination(f->key).empty();
            const bool copyAction=!devMode&&numeric&&vehicleStat(*f);
            const bool classAction=copyAction&&!vehicleClipboard.empty()&&vehicleClipboardSection==line.group&&
                !clipboardFamily.empty()&&clipboardFamily!="Other vehicles";
            const auto layout=tunerLayout(rx,row.w,numeric,copyAction?(classAction?190.f:84.f):cycleAction?62.f:ammoAction?56.f:armorAction?232.f:shareAction?120.f:0.f,shareAction);
            const float shareWidth=armorAction?(layout.actionWidth-2)*.5f:layout.actionWidth;
            const float labelWidth=layout.labelWidth,valueX=rx+labelWidth,resetX=layout.resetX;
            const float stepWidth=layout.stepPitch,valueEnd=layout.valueEnd;
            if(copyAction){
                const float start=valueEnd+4*stepWidth;
                const float copyWidth=classAction?layout.actionWidth*.39f:layout.actionWidth;
                const bool ready=!modal&&!editing&&!picking&&!typingField;
                const int before=hoverNow;
                if(namedButton(d,in,start,yy,copyWidth,"Copy",ready&&ok?0:-1,rowId+"/copy-stat","utility")&&ready&&ok){
                    oneClicked=true;selected=shown[i];
                }
                if(classAction&&namedButton(d,in,start+copyWidth+2,yy,layout.actionWidth-copyWidth-2,
                    ("To "+clipboardFamily).c_str(),ready?0:-1,rowId+"/paste-class","utility")&&ready){
                    familyClicked=true;selected=shown[i];
                }
                if(before!=hoverNow)hoveredHeader="Copy takes this stat including its staged value. To class stages the clipboard on matching vehicles of the source class. Shared records and pending targets are skipped. Apply or Discard.";
            }
            if(cycleAction){
                const bool enabled=ok && !staged && v.now.number>0;
                if(namedButton(d,in,valueEnd+4*stepWidth,yy,layout.actionWidth,"Cycle",enabled?0:-1,rowId+"/cycle","utility")&&enabled){
                    strcpy(message,ammo_use(p->name,support_ammo::cycleRequest)?"HFE cycle queued.":"No matching equipped weapon or configured extras.");
                }
            }
            if(ammoAction){
                const bool canUse=ok && !staged && v.now.number>0;
                if(namedButton(d,in,valueEnd,yy,layout.actionWidth,"Use",canUse?0:-1,rowId+"/use","utility")&&canUse){
                    strcpy(message,ammo_use(p->name,(uint32_t)v.now.number)?"HFE ammunition selection queued.":"Selection unavailable for the equipped weapon.");
                }
            }
            if(armorAction){
                const char* destination=val;switch((int)v.now.number){
                    case 0:destination=observedArmorBase==0?"Standard Issue":"Original (unverified)";break;
                    case 1:destination="Extra Padding";break;
                    case 2:destination="Scout";break;
                    case 3:destination="Fortified";break;
                    case 5:destination="Electrical Conduit";break;
                    case 6:destination="Engineering Kit";break;
                    case 7:destination="Med-Kit";break;
                    case 8:destination="Servo-Assisted";break;
                    case 9:destination="Democracy Protects";break;
                    case 10:destination="Reinforced Epaulettes";break;
                    case 11:destination="Inflammable";break;
                    case 12:destination="Peak Physique";break;
                    case 13:destination="Advanced Filtration";break;
                    case 14:destination="Unflinching";break;
                    case 15:destination="Acclimated";break;
                    case 16:destination="Siege-Ready";break;
                    case 17:destination="Integrated Explosives";break;
                    case 18:destination="Gunslinger";break;
                    case 19:destination="Adreno-Defibrillator";break;
                    case 20:destination="Ballistic Padding";break;
                    case 21:destination="Desert Stormer";break;
                    case 31:destination="Feet First";break;
                    case 32:destination="Reduced Signature";break;
                    case 33:destination="Rock-Solid";break;
                    case 34:destination="Supplemental Adrenaline";break;
                    case 35:destination="Concussive Padding, Reinforced";break;
                    case 36:destination="Concussive Padding, Grenadier";break;
                    case 37:destination="Concussive Padding, Hazmat";break;
                    case 38:destination="Oxygenator";break;
                    case 39:destination="Kinetic Displacement Mitigation";break;
                    case 40:destination="Blunt-Force Mitigation";break;
                    case 41:destination="True Grit";break;
                }
                int target=-1;for(int n=0;n<(int)pages.size();n++)if(perkKey(pages[n].name)==perkKey(destination) && !_stricmp(cats[pages[n].category],"Armor perks")){target=n;break;}
                if(namedButton(d,in,valueEnd,yy,shareWidth,shareWidth>=99?"Edit passive":"Edit",target<0?-1:0,rowId+"/perk","utility")&&target>=0){
                    area=pageRoutes[target].area;sub=lastGroup[area]=pageRoutes[target].sub;lastItem[{area,sub}]=target;
                    search[0]=0;filter();page=target;arranged=-2;arrange();capControl=false;listClipping=false;listClipTop=294;d->clip_pop();return 1;
                }
            }
            auto activate=[&](){selected=shown[i];searching=0;editing=0;
                if(check)pending[identity(*f)]={p->first+selected,binary?(v.now.number==2?1.:2.):(v.now.number?0.:1.),false};
                else if(!numeric){if(hoverEnabled)playPending=7;picking=1;choiceTop=0;choiceCursor=-1;choiceQuery.clear();choiceFocus=true;auto anchor=devBox({merged?rx:valueX,yy,merged?valueEnd-rx-2:valueEnd-valueX-2,row.h},devStyle(rowId+(merged?"/merged":"/value"),merged?"dropdown":"stat value"));popY=std::clamp(anchor.y+anchor.h+1,12.f,600.f);popW=std::clamp(anchor.w,230.f,d->width-48);popX=std::clamp(anchor.x,24.f,d->width-popW-24);}
                else{snprintf(number,sizeof number,effect||f->type==HF_TYPE_F32?"%.9g":"%.0f",effect?effect_tuner::amount(*effect,v.now.number):v.now.number);editing=1;editingBox=devBox({valueX,yy,valueEnd-valueX-2,row.h},devStyle(rowId+"/value","stat value"));replaceOnKey=true;wheelEdited=false;}};
            if(numeric){
                bool focus=editing&&selected==shown[i];
                // Keep the input buffer precise; only the automatic presentation is rounded.
                auto adjusted=focus?(replaceOnKey||wheelEdited?hfe::tunerNumber(v.now.number):std::string(number)):std::string(val);
                if(queueMovement&&!focus&&!staged)adjusted="Set value (waiting for record)";
                auto comparison=v;
                bool typed=false;
                if(focus&&!replaceOnKey&&!wheelEdited){
                    char* tail=nullptr;double parsed=std::strtod(number,&tail);
                    if(tail!=number && !*tail && std::isfinite(parsed)){comparison.now.number=parsed;typed=true;}
                }
                if(staged&&!draft->second.reset&&!ok)adjusted=hfe::tunerNumber(draft->second.value)+" (pending)";
                auto display=tunerValueLabel(*f,comparison,ok!=0,adjusted.c_str(),staged||applied||typed);
                if(effect){
                    display=effect_tuner::display(*effect,v.now.number);
                    if(focus&&!replaceOnKey&&!wheelEdited){
                        auto split=display.find("  |  ");
                        display=(split==std::string::npos?std::string():display.substr(0,split+5))+number;
                    }
                }
                if(namedButton(d,in,rx,yy,valueEnd-rx-2,rowLabel.c_str(),(!ok&&!queueMovement)?-1:focus?4:staged?2:applied?3:shown[i]==selected,rowId+"/number","number row",display.c_str())&&(ok||queueMovement)){
                    activate();
                    if(queueMovement&&!staged){number[0]=0;replaceOnKey=false;}
                    editingBox={rx,yy,valueEnd-rx-2,row.h};
                }
            }else if(merged){if(namedButton(d,in,rx,yy,valueEnd-rx-2,rowLabel.c_str(),!ok?-1:staged?2:applied?3:shown[i]==selected,rowId+"/merged","dropdown",val)&&ok)activate();}
            else if(namedButton(d,in,rx,yy,labelWidth-2,rowLabel.c_str(),staged?2:applied?3:shown[i]==selected,rowId+"/label","stat label")){selected=shown[i];editing=searching=0;}
            static int sliding=-1;if(!(in->down&HF_MOUSE_LEFT))sliding=-1;
            const auto sliderBounds=effect_tuner::sliderRange(effect,f->low,f->high);
            if(numeric && ok && sliderBounds.visible() && (!f->native||(f->native->hasMin&&f->native->hasMax))){
                auto labelBox=devBox({rx,yy,labelWidth-2,row.h},devStyle(rowId+"/label","stat label"));labelBox.w=std::max(10.f,std::min(labelBox.w,rx+labelWidth-2-labelBox.x));DevStyle sb;sb.fill=HF_RGBA(91,85,95,255);sb.accent=HF_RGBA(254,254,252,254);sb.radius=3;sb.border=0;
                auto sid=rowId+"/slider";auto st=devStyle(sid,"slider",sb);auto slider=devBox({labelBox.x+8,labelBox.y+labelBox.h-8,labelBox.w-16,4},st,12,2);
                devRegister(sid,"slider","Slider track and thumb",{slider.x,slider.y-5,slider.w,slider.h+10},sb);
                if(!st.hidden){float lo=slider.x,hi=slider.x+slider.w,cy=slider.y+slider.h/2;
                    if((in->pressed&HF_MOUSE_LEFT)&&devHit(in,lo,slider.y-5,slider.w,slider.h+10))sliding=p->first+shown[i];
                    const double minimum=sliderBounds.low;
                    const double maximum=sliderBounds.high;
                    if(sliding==p->first+shown[i]){
                        double n=minimum+(maximum-minimum)*std::clamp((in->x-lo)/(hi-lo),0.f,1.f);
                        if(effect)n=effect_tuner::closest(*effect,n);
                        else if(f->type!=HF_TYPE_F32)n=std::round(n);
                        pending[identity(*f)]={sliding,n,false};selected=shown[i];editing=0;v.now.number=n;}
                    const double position=effect?effect_tuner::amount(*effect,v.now.number):v.now.number;
                    float thumb=lo+(hi-lo)*std::clamp((position-minimum)/(maximum-minimum),0.,1.);devDrawShape(d,slider,st.fill,st.outline,st.border,st.radius);d->circle(thumb,cy,std::max(2.f,st.radius),st.accent,st.outline,st.border);}
            }
            if(!merged&&!numeric){
                if(automatic){
                    namedButton(d,in,valueX,yy,valueEnd-valueX-2,"Auto On",1,rowId+"/auto","utility");
                }else if(check&&ok){
                    float half=(valueEnd-valueX-4)/2;
                    for(int state=0;state<2;state++){
                        // These two Set effects reserve 0 for inheritance, 1 for Off and 2 for On.
                        const double slot=binary?state+1:state;
                        const bool pressed=binary?v.now.number==slot:(v.now.number!=0)==(state!=0);
                        const char* caption=(boostRow||binary)?(state?"On":"Off"):(state?"Yes":"No");
                        if(namedButton(d,in,valueX+state*(half+2),yy,half,caption,pressed,rowId+(state?"/yes":"/no"),"yes/no")){
                            selected=shown[i];searching=editing=0;
                            pending[identity(*f)]={p->first+selected,slot,boostRow&&!state};
                        }
                    }
                }else{
                    auto vid=rowId+"/value";
                    if(namedButton(d,in,valueX,yy,valueEnd-valueX-2,editing&&selected==shown[i]?number:val,!ok?-1:editing&&selected==shown[i]?4:staged?2:applied?3:0,vid,"stat value")&&ok)activate();
                }
            }
            if(numeric){
                const char* ids[]={"/minus10","/minus","/plus","/plus10"};
                const int multiples[]={-10,-1,1,10};
                for(int n=0;n<4;n++)if(namedButton(d,in,valueEnd+n*stepWidth,yy,layout.stepButtonWidth,devTunerLabel(multiples[n]),ok?0:-1,rowId+ids[n],"step button")&&ok){
                    selected=shown[i];editing=0;double step=f->type==HF_TYPE_F32?.1:1.;
                    const double next=effect?effect_tuner::step(*effect,int(v.now.number),multiples[n]):std::clamp(v.now.number+step*multiples[n],f->low,f->high);
                    pending[identity(*f)]={p->first+selected,next,false};
                }
            }
            if(shareAction){
                const float shareX=valueEnd+(numeric?4*stepWidth:armorAction?shareWidth+2:0.f);
                if(namedButton(d,in,shareX,yy,shareWidth,shareWidth>=101?"Share effect":"Share",0,rowId+"/share","utility")){
                    if(!ok||!armor_share::transferable(f->key,v.now.number,shareReset))
                        strcpy(message,armorBase?"This passive requires its original armor package.":"This effect value is unavailable.");
                    else{
                        editing=searching=0;typingField=false;
                        startShare(*f,v.now.number,val,shareReset);
                    }
                }
            }
            if(namedButton(d,in,resetX,yy,layout.resetWidth,"Reset",canReset?0:-1,rowId+"/reset","reset button")&&canReset){selected=shown[i];commit(f,1);}
            capControl=false;
            devRowHeight=0;
        }
        listClipping=false;listClipTop=294;d->clip_pop();
        const Field*f=fields.data()+p->first+selected;
        if(area==6&&pageRoutes[page].group=="Faction fronts")d->text(right,965,"Applies to planets owned by this faction when you press Apply.",18,0,0,PAPER);
        if(!strcmp(p->name,"Helldiver")){
            if(section>=0&&sections[section]=="Size & geometry")d->text(right,965,diverScaleStatus(),18,0,0,PAPER);
            else d->text(right,965,("Live solo health   "+healthObservation()).c_str(),18,0,0,PAPER);
        }
        if(!strcmp(p->name,"Mission timer"))d->text(right,965,timerStatus==1?"Timer paused":timerStatus<0?"Timer unavailable in this mission":timerWanted?"Waiting for a supported host mission":"Normal countdown",18,0,0,PAPER);
        if(!strcmp(p->name,"Camera and visuals"))d->text(left,965,cameraStatus(),18,0,0,ACCENT);
        std::string apply=pending.empty()&&!unsaved.empty()?"Retry save":"Apply ("+std::to_string(pending.size())+")";
        if(namedButton(d,in,d->width-200,845,176,apply.c_str(),editing||!pending.empty()||!unsaved.empty()?2:0,"footer/apply","utility")){
            if(editing&&replaceOnKey)editing=0;if(editing)commit(f,0);if(!editing)applyPending();
        }
        if(namedButton(d,in,d->width-326,845,118,"Discard",0,"footer/discard","utility")){pending.clear();stagedPreset.clear();editing=0;}
        // SHODAN-style section copying using HFE's own staging and typed catalog.
        // Exclude shared records, choices, references and unreadable fields.
        auto objectIt=pageObjects.find(page);
        if(!devMode && objectIt!=pageObjects.end() && objectIt->second->category=="vehicles"
           && section>=0 && section<(int)sections.size() && x+302<d->width-326){
            const auto group=oneClicked||familyClicked?sectionName(*f):sections[section];
            const int beforeVehicle=hoverNow;
            auto copyable=[&](const Field& field){return vehicleStat(field)&&sectionName(field)==group;};
            auto copyKey=[&](const Field& field){
                return section_copy::Key{group,field.label,field.component,field.type,field.native->unit};
            };
            const bool ready=!modal&&!picking&&!editing&&!typingField;
            const bool sectionClicked=button(d,in,x,845,140,"Copy section",ready?0:-1,"vehicle/copy-section")&&ready;
            if(sectionClicked||oneClicked){
                vehicleClipboard.clear();vehicleClipboardSection=group;vehicleClipboardPage=page;
                for(int j=0;j<p->count;++j){
                    const auto& source=fields[p->first+j];if(!copyable(source)||(oneClicked&&j!=selected))continue;
                    HfLiveValue sample{};if(!readScalar(source,sample))continue;
                    auto draft=pending.find(identity(source));double value=sample.now.number;
                    if(draft!=pending.end()){if(draft->second.reset){if(!originalValue(source,value,&sample,true))continue;}else value=draft->second.value;}
                    vehicleClipboard.add(copyKey(source),value);
                }
                snprintf(message,sizeof message,"Copied %zu numeric fields from this section.",vehicleClipboard.size());
            }
            const bool pasteReady=ready&&!vehicleClipboard.empty()&&vehicleClipboardSection==group;
            // SHODAN copy_section also supports copying to multiple vehicle pages.
            // Keep every destination in HFE's pending transaction for review before applying.
            auto pasteVehicle=[&](int targetPage){
                const auto object=pageObjects.find(targetPage);
                if(object==pageObjects.end()||object->second->category!="vehicles")return 0;
                const auto& destination=pages[targetPage];
                std::map<section_copy::Key,int> targets;std::set<section_copy::Key> ambiguous;
                for(int j=0;j<destination.count;++j){
                    const auto& target=fields[destination.first+j];if(!copyable(target))continue;
                    auto k=copyKey(target);if(!targets.emplace(k,destination.first+j).second)ambiguous.insert(k);
                }
                int stagedCount=0;
                for(const auto& entry:targets){
                    if(ambiguous.count(entry.first))continue;
                    const auto& target=fields[entry.second];double value;
                    HfLiveValue sample{};if(!readScalar(target,sample))continue;
                    if(!vehicleClipboard.get(entry.first,target.low,target.high,target.type!=HF_TYPE_F32,value))continue;
                    auto id=identity(target);if(pending.count(id))continue;
                    pending[id]={entry.second,value,false};++stagedCount;
                    sessionCapture.record("vehicle_section_paste",id,target.label,"staged",value);
                }
                return stagedCount;
            };
            if(button(d,in,x+146,845,150,"Paste section",pasteReady?0:-1,"vehicle/paste-section")&&pasteReady){
                const int count=pasteVehicle(page);
                snprintf(message,sizeof message,"Staged %d matching fields. Review and Apply to commit.",count);
            }
            if(x+430<d->width-326){
                const bool allClicked=button(d,in,x+302,845,124,"Paste all",pasteReady?0:-1,"vehicle/paste-all")&&pasteReady;
                familyClicked=familyClicked&&pasteReady;
                if(allClicked||familyClicked){
                    int total=0,vehicles=0;
                    for(const auto& candidate:pageObjects){
                        if(candidate.first==vehicleClipboardPage || candidate.first<0 || candidate.first>=(int)pages.size())continue;
                        if(familyClicked&&vehicleClass(pages[candidate.first].name)!=clipboardFamily)continue;
                        const int count=pasteVehicle(candidate.first);
                        if(count){total+=count;++vehicles;}
                    }
                    snprintf(message,sizeof message,"Staged %d fields across %d vehicles. Review and Apply.",total,vehicles);
                }
            }
            if(hoverNow!=beforeVehicle)hoveredHeader="Copy section takes compatible values including staged edits. Use Copy beside a single value or paste to the source class in the tuner. Shared records and pending destinations are skipped. Review, then Apply or Discard.";
        }
        auto info=followHover&&hoverField?hoverField:f;
        auto observed=faction_batch::isControl(*info)?std::string("Multiplier from stock"):scalarSummary(*info);auto heading=sectionName(*info);if(info->native)heading+="    "+info->native->object->id;if(!observed.empty())heading+="    "+observed;
        devLabel(d,"heading/detail",heading.c_str(),x,870,20,ACCENT,HF_FACE_TITLE);
        auto description=std::string(info->help);
        if(info->native){
            auto status=equipmentStatus.find(info->native);
            if(status!=equipmentStatus.end()&&status->second)description=std::string(status->second)+". "+description;
        }
        if(info->native && support_equipment::isCallIn(*info->native->object)){
            const auto& row=*info->native;
            const auto detail=support_equipment::fieldHelp(row);
            if(description.empty())description=detail;
            else if(!detail.empty()&&description.find(detail)==std::string::npos&&
                    (support_equipment::statusField(row)||!row.note.empty()))description+="  "+detail;
            description+="  "+support_equipment::evidence(row);
        }
        if(info->native){
            auto mounts=vehicle_ui::sharedTargets(nativeCatalog,*info->native);
            if(!mounts.empty()){
                std::string notice="Same stat also changes ";
                for(auto it=mounts.begin();it!=mounts.end();++it){
                    if(it!=mounts.begin())notice+=", ";
                    notice+=*it;
                }
                description=notice+". Edit once.  "+description;
            }
        }
        if(info->native&&info->native->object&&!info->native->object->modDescription.empty())
            description+="  Mod description: "+info->native->object->modDescription;
        if(basicScalar(*info)){
            auto evidence=ownershipFor(*info);
            auto notice=hfe::conflictNotice(evidence);
            if(!notice.empty())description=notice+"  "+description;
        }
        RecordKey related{info->component,info->ref};
        if(info->native && !info->native->pick.empty()){
            const auto& pick=info->native->pick;
            const char* table=pick=="projectile"?"ProjectileSettings":pick=="explosion"?"ExplosionSettings":pick=="status"?"StatusEffectSettings":nullptr;
            if(table){
                HfLiveValue actualValue{};auto staged=pending.find(identity(*info));
                bool selectedValue=staged!=pending.end() && !staged->second.reset;
                if(selectedValue || stockAccess(*info->native,actualValue,nullptr,false)){
                    double value=selectedValue?staged->second.value:actualValue.now.number;
                    if(value>=0 && value<=UINT32_MAX)related={table,uint64_t(value)};
                    if(pick=="status"){
                        auto opt=nativeCatalog.Reference(pick,value);
                        if(opt){
                            description+="  Effect: "+opt->label+".";
                            if(!opt->note.empty())description+=" "+opt->note;
                        }
                    }
                }
            }
        }
        // A native jump to a selected field's known record, keeping the same pending transaction.
        // The button is hidden on vehicle pages where the section clipboard occupies this footer.
        if(!modal && !picking && !editing && !typingField && !devMode && info==f &&
           pageObjects.count(page) && pageObjects.at(page)->category!="vehicles" &&
           related.second && x+184<d->width-326){
            int destination=-1;
            for(const auto& entry:pageObjects){
                const auto* obj=entry.second;
                const char* component=shodan_record_controls::componentFor(obj->category);
                if(entry.first==page||!component||related.first!=component)continue;
                if(std::any_of(obj->rows.begin(),obj->rows.end(),[&](const auto* row){
                    return row->component==related.first&&row->ref==related.second;
                })){destination=entry.first;break;}
            }
            if(destination>=0&&button(d,in,x,845,174,"Open record",0,"footer/open-record")){
                browseTo(destination);return 1;
            }
        }
        if(const auto* reload=shodan_reload::field(info->component,info->ref,info->offset)){
            HfLiveValue sample{};auto staged=pending.find(identity(*info));
            if(staged!=pending.end()&&!staged->second.reset)
                description+="  "+shodan_reload::describe(*reload,staged->second.value);
            else if(staged==pending.end()&&readScalar(*info,sample))
                description+="  "+shodan_reload::describe(*reload,sample.now.number);
            else description+="  SHODAN default animation reference: "+hfe::tunerNumber(reload->animationSeconds)+" s.";
        }
        auto recordIt=consumers.find(related);
        if(recordIt!=consumers.end()){
            const auto* users=&recordIt->second;
            std::string record=related.first+" #"+std::to_string(related.second);
            description+="  Shared record: "+record+"  |  "+*users->begin()+(users->size()>1?" and "+std::to_string(users->size()-1)+" more.":".");
        }
        if(info->native && info->native->object && !info->native->object->sourceDetail.empty())
            description+="  Source reference: "+info->native->object->sourceDetail;
        if(info->native&&!info->native->unit.empty())description+="  Unit: "+info->native->unit+".";
        if(!numericEffect(*info)&&!info->count&&info->high>info->low&&info->low>-1e12&&info->high<1e12){char range[96];snprintf(range,sizeof range,"  Range %s to %s.",hfe::tunerNumber(info->low).c_str(),hfe::tunerNumber(info->high).c_str());description+=range;}
        if(info->key&&!strcmp(info->key,"extended.armor.passive")){
            const char* sync[]={"","Waiting for the worn slot to update. ","Worn kit and passive slot matched. ",
                "Waiting for readable solo armor data. ","Another request owns the worn slot. ",
                "Package required. Re-equip the original armor to reload its passive. "};
            description=std::string(sync[std::min(armorPassiveSyncStatus(),5u)])+description;
        }
        if(info->target&&info->key&&!info->native&&!armor_share::destination(info->key).empty())
            description+="  Share effect copies this value. Sharing a default resets only this setting on selected sets. Stage, then Apply.";
        if(auto spec=numericEffect(*info))
            description+="  Range "+effect_tuner::format(*spec,spec->values[0])+" to "+effect_tuner::format(*spec,effect_range::maximum(*spec))+
                ". Step "+effect_tuner::format(*spec,1./effect_range::units(*spec))+".";
        if(info->key&&effect_tuner::binary(info->key))description+="  Reset uses your equipment and clears both buttons.";
        if(!hoveredHeader.empty())description=hoveredHeader;
        helpText(d,x,907,d->width-x-24,description.c_str());
        if(modal&&!sharing){

            float px=popX,py=popY;
            float pw=popW;int count=planetary(*f)?(!strcmp(f->component,"WarEffect")?(f->high==1?2:5):3):f->count;
            auto& query=choiceQuery;
            if(actual->pressed&HF_MOUSE_LEFT)choiceFocus=devHit(actual,px,py,pw,38);
            textKeys(actual,query,48,choiceFocus);
            std::vector<int> found;auto label=[&](int j)->const char*{
                static const char* enemies[]={"Original","Surge x10","Suppress"},*effects[]={"Original","+40 seconds","+10 seconds","+20 seconds","+60 seconds"};
                if(!planetary(*f))return options[f->options+j].label;
                if(strcmp(f->component,"WarEffect"))return enemies[j];return f->high==1&&j==1?"Add":effects[j];};
            for(int j=0;j<count;j++){std::string name=label(j);if(query.empty()||std::search(name.begin(),name.end(),query.begin(),query.end(),[](unsigned char a,unsigned char b){return tolower(a)==tolower(b);})!=name.end())found.push_back(j);}
            int cap=std::min(7,(int)found.size());float head=38,ph=head+cap*41+5;
            choiceTop=limit(choiceTop+(actual->wheel>0?-3:actual->wheel<0?3:0),(int)found.size()-cap);
            bool selectByKey=false;
            for(unsigned k=0;arrowNavigation && k<actual->key_count && !found.empty();++k){
                auto key=actual->keys[k];
                if(key==VK_UP || key==VK_DOWN){
                    choiceCursor=choiceCursor<0?choiceTop:limit(choiceCursor+(key==VK_DOWN?1:-1),(int)found.size()-1);
                    choiceTop=std::clamp(choiceTop,std::max(0,choiceCursor-cap+1),choiceCursor);
                }else if(key==VK_RETURN && choiceCursor>=0 && choiceCursor<(int)found.size())selectByKey=true;
            }
            d->rect(px-2,py-2,px+pw,py+ph,HF_RGBA(24,26,31,255),ACCENT,2);
            d->rect(px,py,px+pw-2,py+36,devSearchFill,choiceFocus?ACCENT:PAPER,choiceFocus?2:1);
            std::string display=query;if(choiceFocus && (GetTickCount64()/500)%2==0)display+="|";
            if(!choiceFocus && query.empty())display="Filter choices";
            d->text(px+8,py+18,display.c_str(),18,0,0,PAPER);
            bool close=(actual->pressed&HF_MOUSE_LEFT)&&(actual->x<px||actual->x>=px+pw||actual->y<py||actual->y>=py+ph);
            for(int i=0;i<cap;i++){int j=found[choiceTop+i];if((selectByKey && choiceCursor==choiceTop+i) || button(d,actual,px,py+head+i*41,pw-2,label(j),choiceCursor==choiceTop+i || (!planetary(*f)&&pending.count(identity(*f))&&!pending.at(identity(*f)).reset&&options[f->options+j].value==pending.at(identity(*f)).value))){
                {double v=planetary(*f)?(!strcmp(f->component,"WarEffect")&&j>=2?j+1:j):options[f->options+j].value;pending[identity(*f)]={p->first+selected,v,false};}
                close=true;break;}}
            if(close){picking=0;query.clear();choiceTop=0;}
        }

    }
    d->text(x,950,message,16,0,0,PAPER);
    if(sharing)drawShare(d,actual);
    hoverFinish();
    return 1;
}
// Poll independently of the editor being open. No per-frame log or gameplay mutation.
static void captureTick(HfMod* mod,float,void*){
    if(!sessionCapture.active())return;
    static ULONGLONG next=0,nextScan=0;
    static unsigned previousState=~0u,previousRole=~0u;
    static std::string previousCamera,previousScale;
    auto now=GetTickCount64();if(now<next)return;next=now+250;
    std::unique_lock<std::recursive_mutex> lock(editorMutex,std::try_to_lock);
    if(!lock.owns_lock()||!sessionCapture.active())return;
    unsigned scene=api->game_state(mod);HfSession context{};api->session(mod,&context);
    bool changed=scene!=previousState||context.role!=previousRole;
    if(changed){
        sessionCapture.record("game_state",std::to_string(scene),"",context.role==HF_SESSION_SOLO?"solo":"non-solo");
        previousState=scene;previousRole=context.role;
    }
    if(context.role==HF_SESSION_SOLO&&(scene==HF_STATE_SHIP||scene==HF_STATE_MISSION)){
        std::string camera=cameraStatus();
        std::string scale=diverScaleStatus();
        if(changed||scale!=previousScale){sessionCapture.record("model_scale_state","","",scale);previousScale=std::move(scale);}
        if(changed||camera!=previousCamera){sessionCapture.record("camera_state","","",camera);previousCamera=std::move(camera);}
        if(research&&(changed||now>=nextScan)){nextScan=now+30000;
            if(!stockAttempted&&scene==HF_STATE_SHIP)prepareBrowser();
            discover();
        }
        if(research&&stockAttempted){captureCatalogCheckpoint();captureResearchValues(scene);}
    }
    captureCheckpoint(changed);
    captureReport(changed);
}
HF_MOD_EXPORT int hellforge_mod_init(const HfApi *hf,HfMod *mod){
    if(hf->version<17 || hf->size<offsetof(HfApi,stats_source)+sizeof(hf->stats_source) || !hf->stats_source || !hf->add_screen || strcmp(hf->build_id(),"25480438"))return 1;
    api=hf;owner=mod;ownFolder=hfjson::Wide(hf->mod_folder(mod));filter();
    for(const auto& part:fs::path(ownFolder))if(!_wcsicmp(part.c_str(),L".synced"))syncedCopy=true;
    planets::locate(hf->mod_folder(mod));
    if(planets::path.empty())planets::locate(hf->logs_folder(mod));
    
    HfModInfo info{};info.size=sizeof info;
    for(unsigned i=0;hf->mods(mod,i,&info);i++)if(info.id && (!strcmp(info.id,"hellforge.extended") || !strcmp(info.id,"hfe.movement-refresh"))){
        hf->log(mod,"Disable the 0.8.7 gameplay addon before enabling this edition.");return 1;}
    for(unsigned i=0;hf->mods(mod,i,&info);i++)if(info.id && info.folder && !strcmp(info.id,"hellforge.editor"))stockFolder=hfjson::Wide(info.folder);
    if(stockFolder.empty() && !planets::path.empty())stockFolder=(planets::path.parent_path()/L"mods"/L"hellforge.editor").wstring();



    if(init_gameplay(hf,mod))return 1;
    loadRunnerMusic(fs::path(ownFolder)/L"assets");
    loadSamples(fs::path(ownFolder)/L"assets"/L"sounds");
    wchar_t folder[MAX_PATH];DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",folder,MAX_PATH);
    if(n && n+48<MAX_PATH)swprintf(pref,MAX_PATH,L"%ls\\HellForge-Expansion-Screen.ini",folder);
    if(n && n+65<MAX_PATH){
        // HellForge copies the session's LocalAppData back to userdata/environment at clean exit.
        auto previous=fs::path(pref);auto dir=fs::path(folder)/L"HellForge Expansion Settings";
        std::error_code ec;fs::create_directories(dir,ec);auto file=dir/L"screen.ini";
        if(!ec){if(!fs::exists(file,ec)){
            auto old=planets::path.empty()?previous:planets::path.parent_path()/L"expansion-settings"/L"screen.ini";
            if(!CopyFileW(old.c_str(),file.c_str(),TRUE))CopyFileW(previous.c_str(),file.c_str(),TRUE);
        }wcscpy(pref,file.c_str());}
    }
    // Studio saves its own local design; diagnostics never copy to Downloads.
    devExportFolder=nullptr;
    devBundledPath=fs::path(ownFolder)/L"assets"/L"expansion-design.txt";
#ifdef HFE_RELEASE_UI
    devLoad(true);
#else
    devLoad();
#endif
    theme=std::clamp((int)GetPrivateProfileIntW(L"screen",L"theme",0,pref),0,4);
    devLogoVisible=GetPrivateProfileIntW(L"screen",L"userLogo",devLogoVisible,pref)!=0;
    devYesNo=true;
    hoverEnabled=pref[0]?GetPrivateProfileIntW(L"screen",L"sound",1,pref)!=0:1;

    followHover=GetPrivateProfileIntW(L"screen",L"hoverHelp",1,pref)!=0;
    rememberNavigation=GetPrivateProfileIntW(L"screen",L"rememberTuner",1,pref)!=0;
    coverHud=GetPrivateProfileIntW(L"screen",L"opaqueBackdropV2",0,pref)!=0;
    tacticalMinimap=GetPrivateProfileIntW(L"screen",L"tacticalMinimap",0,pref)!=0;
    scalePercent=std::clamp((int)GetPrivateProfileIntW(L"screen",L"scale",100,pref),75,100);
    unsigned key=pref[0]?GetPrivateProfileIntW(L"screen",L"key",VK_F7,pref):VK_F7;
    openKey=key>0 && (key<255 || (key>=256 && key<272)) && key!=VK_ESCAPE && key!=VK_F8?key:VK_F7;
    wchar_t lastName[80]{};GetPrivateProfileStringW(L"screen",L"lastPreset",L"",lastName,80,pref);
    activeName=fs::path(lastName).u8string();
    for(int i=0;i<3;++i)runnerGain[i]=std::clamp((int)GetPrivateProfileIntW(L"audio",(L"runnerGain"+std::to_wstring(i)).c_str(),runner_music::defaultGain[i],pref),0,100);
    for(int i=1;i<COUNT(menuCues);i++){
        auto key=L"cue"+std::to_wstring(i);wchar_t name[260]{};
        GetPrivateProfileStringW(L"audio",key.c_str(),L"",name,260,pref);
        const int defaults[]={0,0,4,3,4,5,7,4};int selected=defaults[i];
        if(*name){auto saved=hfjson::Wide("Mute");if(saved==name)selected=0;
          for(int j=1;j<COUNT(menuCues);j++)if(hfjson::Wide(menuCues[j].label)==name)selected=j;
          for(size_t j=0;j<samples.size();j++)if(hfjson::Wide("WAV / "+samples[j].name)==name)selected=COUNT(menuCues)+(int)j;}
        cueSource[i]=selected;cueGain[i]=std::clamp((int)GetPrivateProfileIntW(L"audio",(key+L"gain").c_str(),100,pref),0,100);
    }
    hf_on_game_thread(mod,flushMenuAudio,nullptr);
    setKnockback(GetPrivateProfileIntW(L"screen",L"knockback",1,pref)!=0);
    setGodMode(GetPrivateProfileIntW(L"screen",L"godMode",0,pref)!=0);setMasterAmmo(GetPrivateProfileIntW(L"screen",L"masterAmmo",0,pref)!=0);
    masterPolicy=GetPrivateProfileIntW(L"screen",L"masterPolicy",masterAmmoOn()?1:-1,pref);
    arrowNavigation=GetPrivateProfileIntW(L"screen",L"arrowNav",1,pref)!=0;
    timerWanted=GetPrivateProfileIntW(L"screen",L"timerPause",0,pref)!=0;
    fpRequested=GetPrivateProfileIntW(L"screen",L"fpEnabled",0,pref)!=0;
    unrestrictedBeacons=GetPrivateProfileIntW(L"screen",L"freeBeacons",0,pref)!=0;
    heightCentimeters=std::clamp((int)GetPrivateProfileIntW(L"screen",L"fpHeightCm",0,pref),-20,50);
    vehicleViews=GetPrivateProfileIntW(L"screen",L"fpVehicleMask",0,pref)&31;
    faceCamera=GetPrivateProfileIntW(L"screen",L"fpFaceView",1,pref)!=0;
    eyeCentimeters=std::clamp((int)GetPrivateProfileIntW(L"screen",L"fpEyeCm",24,pref),-20,60);
    unsigned shortcut=GetPrivateProfileIntW(L"screen",L"fpKey",0,pref);
    fpKey=shortcut>7 && shortcut<255 && shortcut!=openKey && shortcut!=VK_ESCAPE && shortcut!=VK_F8 && shortcut!=VK_F9?shortcut:0;
    std::wstring presetKeyBuffer(8192,L'\0');
    for(unsigned k=1;k<preset_library::keyLimit;++k){
        if(!preset_library::usableKey(k))continue;
        auto nread=GetPrivateProfileStringW(L"presetKeys",std::to_wstring(k).c_str(),L"",presetKeyBuffer.data(),8192,pref);
        if(!nread||nread>=8191)continue;
        auto group=preset_library::parseGroup(fs::path(presetKeyBuffer.substr(0,nread)).u8string());
        if(!group.empty())presetBindings[k]=std::move(group);
    }
    if(!presetBindings.empty())scanPresetKeys();
    // Preferences are local controls, not part of weapon-stat presets.
    ammoKeys.fill(0);
    for(unsigned i=0;i<ammoKeys.size();++i){
        const unsigned key=GetPrivateProfileIntW(L"ammoKeys",ammoKeyNames[i],i==ammo_wheel::cycleShortcut?VK_F10:0,pref);
        if(ammo_wheel::validShortcut(key)&&key!=openKey&&key!=fpKey&&!presetBindings.count(key)&&!ammoKeyUsed(key))ammoKeys[i]=key;
    }
    ammoCycleMode=GetPrivateProfileIntW(L"screen",L"ammoCycleMode",1,pref)?1u:0u;
    ammo_native_cycle_mode(ammoCycleMode);
    for(unsigned device=0;device<2;++device){
        // Default mirror of ordinary reload/weapon-menu hold; saved zero still disables it.
        const unsigned key=GetPrivateProfileIntW(L"screen",device?L"ammoDisplayPad":L"ammoDisplayKey",device?268u:unsigned('R'),pref);
        if(ammo_wheel::validShortcut(key)&&((key>=256)==(device==1))&&key!=openKey&&key!=fpKey&&!ammoKeyUsed(key)&&!presetBindings.count(key))ammoDisplayKeys[device]=key;
    }
    ammoDisplayX=std::clamp((unsigned)GetPrivateProfileIntW(L"screen",L"ammoDisplayX",50,pref),20u,90u);
    ammoDisplayY=std::clamp((unsigned)GetPrivateProfileIntW(L"screen",L"ammoDisplayY",50,pref),20u,80u);
    ammoDisplayScale=std::clamp((unsigned)GetPrivateProfileIntW(L"screen",L"ammoDisplayScale",100,pref),50u,150u);
    ammoDisplayDelay=std::clamp((unsigned)GetPrivateProfileIntW(L"screen",L"ammoDisplayDelay",350,pref),100u,1000u);
    research=GetPrivateProfileIntW(L"screen",researchPreference(),hfecapture::diagnosticsDefault?1:0,pref)!=0;
    // Ignore legacy opt-in to raw logs; structured technical diagnostics only.
    sessionCapture.detail(true);sessionCapture.enable(research);
    hfecapture::researchEnabled=research;
    api->log(owner,"HFE session capture initialized (%s, research %s).",hfecapture::profile,research?"on":"off");
    if(research){sessionCapture.record("session_start",hfecapture::profile,"","capture enabled");captureCheckpoint(true);captureReport(true);}
    if(hf_on_game_thread(mod,captureTick,nullptr)!=0)api->log(owner,"HFE automatic session logging callback registration failed.");
    bindingInit();hf_on_game_thread(mod,syncAmmoDefaults,nullptr);hf_on_game_thread(mod,timerTick,nullptr);hf_on_game_thread(mod,restoreTick,nullptr);
    HfScreen screen={sizeof screen,"Expansion field editor",0,HF_SCREEN_MODAL,nullptr,scaledDraw,
        openedScreen,nullptr};
    screenId=hf->add_screen(mod,&screen);
    HfScreen ammoDisplay={sizeof ammoDisplay,"HFE passive ammo column",0,0,nullptr,drawAmmoDisplay,nullptr,nullptr};
    ammoDisplayScreen=hf->add_screen(mod,&ammoDisplay);
    if(ammoDisplayScreen<=0){ammoDisplayScreen=0;hf->log(mod,"HFE passive ammo display unavailable; native selector and shortcuts remain independent.");}
    hf->log(mod,"HFE ammo-column runtime v2: screen=%d keyboard=%u controller=%u cycle=%u mode=%u",ammoDisplayScreen,ammoDisplayKeys[0],ammoDisplayKeys[1],ammoKeys[ammo_wheel::cycleShortcut],ammoCycleMode);
    HfScreen presetHud={sizeof presetHud,"HFE preset notification",0,0,nullptr,drawPresetNotice,nullptr,nullptr};
    presetNoticeScreen=hf->add_screen(mod,&presetHud);
    if(presetNoticeScreen<=0){presetNoticeScreen=0;hf->log(mod,"HFE preset notifications unavailable.");}
    return !screenId || hf_on_game_thread(mod,watchBinding,nullptr)!=0;
}

extern "C" HF_MOD_EXPORT int hellforge_mod_unload(const HfApi*,HfMod*,uint32_t){
    openedScreen(nullptr,0);
    {std::lock_guard<std::recursive_mutex> lock(editorMutex);
     if(sessionCapture.active()){sessionCapture.record("session_end","","","unload");captureCheckpoint(true);captureReport(true);}
      hfecapture::researchEnabled=false;sessionCapture.enable(false);}
    playPending=0;runnerAudioTick(true);cleanSamples(true);
    if(bindingWire){UnmapViewOfFile(const_cast<const LONG*>(bindingWire));bindingWire=nullptr;}
    return 0;
}
