// Run the native editor's apply path with a deterministic SDK field and host role.
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include "hellforge_mod.h"
#include "../../src/session_capture.h"
#include "../../src/movement_readback.h"
static hfecapture::Journal sessionCapture;
enum {HF_APPLIES_NOW=1,HF_APPLIES_RESPAWN,HF_APPLIES_MISSION};
enum {HF_SESSION_SOLO,HF_SESSION_JOINER,HF_STATS_HOST,HF_LIVE_SHARED=1,HF_LIVE_BASE=2,HF_TRAIT_VEHICLE=4};
struct HfSession {int role;};
struct HfField {const char* component;int build;uint16_t offset;uint8_t size,type,unused;};
struct HfValue {unsigned type;double number;};
struct HfLiveValue {HfValue base,now;const char* mod;};
struct HfStat {const char *kind,*component;uint64_t resource,record;unsigned offset,type;};
struct TestObject {std::string id;};
struct Native {TestObject* object=nullptr;bool hasModDefault=false;double modDefault=0;std::string choice,statKind,statComponent;uint64_t statResource,statRecord;unsigned offset,type;bool hasBase=false;double base=0;bool Stat()const{return true;}};
struct Field {const char* component;uint64_t ref;unsigned offset,type;const char* target;const char* key;const char* timing;bool shared;Native* native;double base=0;const char* label="Test scalar";};
static int owner,role=HF_SESSION_SOLO,writeCount;
static bool loseReadback=false;
static bool readable=true,held=false,timerWanted;
static double current=100,base=100;
static const char* baseMod=nullptr;
static int scaleRequests=0;static float queuedScale=0;static bool queuedReset=false,modelRecord=false;
static void queueDiverScale(float value,bool reset){++scaleRequests;queuedScale=value;queuedReset=reset;}
static unsigned lastFlags;
static std::map<std::string,double> edits;
static char message[256];
static std::string identity(const Field& f){return f.key?f.key:"addressed scalar";}
static bool planetary(const Field&){return false;}
namespace planets {static bool apply(unsigned,const char*,int){return false;}}
namespace war {static bool apply(unsigned,const char*,int){return false;}}
static void change_tuning(const char*,const char*,double,bool){}
static MovementReadback movementSample;
static bool read_movement_value(const char* target,const char*,MovementReadback& out){
    if(!target || strcmp(target,"Helldiver"))return false;
    out=movementSample;return true;
}
static bool read_tuning(const char*,const char*,double*){return false;}
static void refreshAppliedFields(){}
struct Stub {
 const char* (*last_log)(int)=nullptr;
 void log(int,const char*,...){}
 void session(int,HfSession* s){s->role=role;}
 int stats_source(int){return HF_STATS_HOST;}
 int get_live(int,uint64_t,HfField*,HfLiveValue* v){v->now.number=current;v->base.number=base;v->mod=baseMod;return readable;}
 int set_live(int,uint64_t,HfField*,const HfValue* v,unsigned flags){
    ++writeCount;lastFlags=flags;if(!held || (flags&HF_LIVE_BASE))current=v?v->number:base;return HF_APPLIES_NOW;
 }
 int set_stat(int,HfStat*,const HfValue*,unsigned){return 0;}
} stub;
static Stub* api=&stub;
static int stockAccess(const Native&,HfLiveValue& live,const double* value,bool reset){
    if(!readable)return 0;
    if(modelRecord&&!held){if(reset)current=base;else if(value)current=*value;}
    if(value&&loseReadback)readable=false;
    live.now.number=current;live.base.number=base;live.mod=baseMod;return HF_APPLIES_NOW;
}
#include "../../src/coop_policy.h"
#include "../../src/apply.inc"
int main(){
 sessionCapture.enable(true);
 Field movement{"",0,0,HF_TYPE_F32,"Helldiver","test-movement","now",false,nullptr};
 assert(originalLabel(movement)=="Stock: unknown");
 assert(scalarSummary(movement)=="Record unavailable");
 movementSample.templateKnown=true;movementSample.templateValue=0;
 assert(scalarSummary(movement)=="Template only; active record unverified");
 movementSample.available=true;movementSample.activeRecord=true;movementSample.current=0;
 assert(scalarSummary(movement)=="Active record observed");

 Field health{"HealthComponent",17,4,HF_TYPE_U32,nullptr,"health","now",false,nullptr};
 assert(scalarSummary(health)=="Stock: 100   Live 100   SDK base 100  (loader reports game base)");
 assert(applyValue(health,5000,false)&&current==5000&&edits.at("health")==5000);
 assert(applyValue(health,0,true)&&current==100&&lastFlags==0&&edits.empty());
 held=true;current=5000;bool missing=false;
 assert(!applyValue(health,7500,false,&missing)&&!missing&&current==5000&&edits.empty());
 assert(strstr(message,"5000"));
 {auto snapshot=sessionCapture.snapshot();auto& last=snapshot.Find("events")->items.back();
  assert(last.GetString("kind")=="tuner_readback"&&last.GetString("status")=="mismatch");
  assert(last.GetNumber("requested_value")==7500&&last.GetNumber("observed_value")==5000&&last.GetNumber("baseline_value")==100);}
 edits["health"]=5000;
 assert(applyValue(health,0,true,&missing)&&!missing&&edits.empty()&&current==5000&&lastFlags==0);
 base=250;baseMod="external.editor";
 Native stock{};stock.hasBase=true;stock.base=100;health.native=&stock;
 double original=0;assert(originalValue(health,original)&&original==100);
 assert(scalarSummary(health).find("Stock: 100")!=std::string::npos);
 base=900;current=900;assert(originalValue(health,original)&&original==100);
 stock.hasBase=false;assert(!originalValue(health,original));
 Field oxygen{"PassiveModifier",608,8,HF_TYPE_F32,nullptr,"perk.movement_speed","now",true,nullptr};
 int beforeOxygen=writeCount;
 assert(!applyValue(oxygen,0,false)&&writeCount==beforeOxygen);
 assert(!applyValue(oxygen,-1,false)&&writeCount==beforeOxygen);
 // Most shipped rows contain no catalog base. A successful SDK game-base
 // read restores stock even when the live value is different or edited.
 baseMod=nullptr;base=100;current=900;
 assert(originalValue(health,original)&&original==100);
 assert(scalarSummary(health).find("Stock: 100   Live 900")!=std::string::npos);
 HfLiveValue sample{};sample.base.number=0;sample.now.number=900;
 assert(originalValue(health,original,&sample,true)&&original==0);
 assert(!originalValue(health,original,&sample,false));
 // Display rounding is independent of stored values and the stock comparison.
 assert(hfe::tunerNumber(0.899999976)=="0.9");
 assert(hfe::tunerNumber(1.23456789)=="1.235");
 assert(hfe::tunerNumber(-1.23456789)=="-1.235");
 assert(hfe::tunerNumber(0.00049)=="0.00049");
 assert(hfe::tunerNumber(-0.00049)=="-0.00049");
 assert(hfe::tunerNumber(0.00051)=="0.001");
 assert(hfe::tunerNumber(9.9999)=="10");
 assert(hfe::tunerNumber(123456789)=="123456789");
 assert(hfe::originalText(0.123456789)=="Stock: 0.123");
 // Numeric row presentation: default hidden, differing live/staged value shown.
 sample.base.number=100;sample.now.number=100;
 assert(tunerValueLabel(health,sample,true,"100")=="100");
 sample.now.number=250;
 assert(tunerValueLabel(health,sample,true,"250")=="Stock: 100  |  250");
 assert(tunerValueLabel(health,sample,true,"Release HFE override")=="Stock: 100  |  Release HFE override");
 sample.now.number=100;
 assert(tunerValueLabel(health,sample,true,"100")=="100");
 sample.base.number=0;sample.now.number=1;
 assert(tunerValueLabel(health,sample,true,"1")=="Stock: 0  |  1");
 assert(tunerValueLabel(health,sample,false,"Unavailable")=="Unavailable");
 sample.mod="external.editor";
 assert(tunerValueLabel(health,sample,true,"1")=="1");
 assert(tunerValueLabel(health,sample,true,"1",true)=="Stock: unknown  |  1");
 assert(tunerValueLabel(health,sample,false,"1 (pending)",true)=="Stock: unknown  |  1 (pending)");
 // Typed baseline read remains usable after the loader loses its stock provenance.
 Field remembered{"HealthComponent",99,4,HF_TYPE_U32,nullptr,"remembered","now",false,nullptr};
 HfLiveValue first{};first.now.type=first.base.type=HF_TYPE_U32;
 first.now.number=first.base.number=80;rememberScalarBaseline(remembered,first,true);
 first.now.number=150;first.base.number=std::nan("");first.mod="external.editor";
 assert(tunerValueLabel(remembered,first,true,"150",true)=="Stock: 80  |  150");
 Field external{"HealthComponent",100,4,HF_TYPE_U32,nullptr,"external","now",false,nullptr};
 first.base.number=125;rememberScalarBaseline(external,first,true);
 assert(tunerValueLabel(external,first,true,"150",true)=="Reset base: 125  |  150");
 edits["external"]=150;first.base.number=150;rememberScalarBaseline(external,first);
 assert(tunerValueLabel(external,first,true,"150",true)=="Reset base: 125  |  150");
 edits.erase("external");
 first.base.number=std::nan("");
 assert(tunerValueLabel(external,first,true,"150",true)=="Reset base: 125  |  150");
 sample.mod=nullptr;sample.base.number=.1;sample.now.number=double(float(.1));
 health.type=HF_TYPE_F32;
 assert(tunerValueLabel(health,sample,true,"0.1")=="0.1");
 sample.now.number=.2;
 assert(tunerValueLabel(health,sample,true,"0.2")=="Stock: 0.1  |  0.2");
 health.type=HF_TYPE_U32;
 sample.mod="other.mod";assert(!originalValue(health,original,&sample,true));
 sample.mod=nullptr;sample.base.number=std::nan("");assert(!originalValue(health,original,&sample,true));
 readable=false;assert(!originalValue(health,original));readable=true;
 stock.choice="rowcopy";assert(!originalValue(health,original));stock.choice.clear();
 TestObject custom{"mod/test"};stock.object=&custom;stock.hasModDefault=true;stock.modDefault=150;
 assert(originalLabel(health)=="Mod default: 150" && !originalValue(health,original));
 sample.mod=nullptr;sample.now.number=150;
 assert(tunerValueLabel(health,sample,true,"150")=="150");
 sample.now.number=200;
 assert(tunerValueLabel(health,sample,true,"200")=="Mod default: 150  |  200");
 stock.hasModDefault=false;assert(originalLabel(health)=="Mod default: unknown");
 assert(tunerValueLabel(health,sample,true,"200")=="200");
 movementSample.stockKnown=true;movementSample.stock=.1;sample.now.number=double(float(.1));
 assert(tunerValueLabel(movement,sample,true,"0.1")=="0.1");
 sample.now.number=.2;
 assert(tunerValueLabel(movement,sample,true,"0.2")=="Stock: 0.1  |  0.2");
 movementSample.stockKnown=false;movementSample.baselineKnown=true;movementSample.baseline=.2;
 assert(tunerValueLabel(movement,sample,true,"0.2")=="0.2");
 sample.now.number=.5;
 assert(tunerValueLabel(movement,sample,true,"0.5")=="Base (observed): 0.2  |  0.5");
 // HFE-only slots are capacity, never vanilla stock; preserve reset defaults.
 Field extras{"",0,0,HF_TYPE_U32,"Test weapon","extended.ammo.slots","now",false,nullptr,3};
 sample.now.number=3;
 assert(!originalValue(extras,original,&sample,true));
 assert(originalLabel(extras)=="HFE default: 3");
 assert(tunerValueLabel(extras,sample,true,"3")=="3");
 sample.now.number=0;
 assert(tunerValueLabel(extras,sample,true,"0")=="HFE default: 3  |  0");
 extras.base=2;sample.now.number=1;
 assert(tunerValueLabel(extras,sample,true,"1")=="HFE default: 2  |  1");
 extras.key="extended.ammo.firstExtra";extras.base=0;
 assert(!originalValue(extras,original,&sample,true));
 assert(originalLabel(extras)=="HFE default: 0");
 extras.key="extended.ammo.third";assert(!originalValue(extras,original,&sample,true));
 extras.key="extended.ammo.fourth";assert(!originalValue(extras,original,&sample,true));
 health.native=nullptr;baseMod=nullptr;base=100;
 held=false;readable=false;int writes=writeCount;
 assert(!applyValue(health,700,false,&missing)&&missing&&writeCount==writes);
 readable=true;role=HF_SESSION_JOINER;
 assert(!applyValue(health,600,false)&&writeCount==writes);
 role=HF_SESSION_SOLO;health.key=nullptr;
 assert(applyValue(health,900,false)&&current==900); // historical rows can omit a key
 Native native{};
 Field booster{"",0,4,HF_TYPE_F32,nullptr,"status.incoming_damage_scale","boot",true,&native};
 base=.9;current=.5;edits[booster.key]=current;
 assert(applyValue(booster,0,true) && !edits.count(booster.key) && current==.5);
 assert(strstr(message,"next launch"));
 readable=false;edits[booster.key]=.5;
 assert(!applyValue(booster,0,true) && edits.count(booster.key));
 readable=true;role=HF_SESSION_SOLO;
 Field spray{"SprayWeaponComponentData",17,200,HF_TYPE_U32,nullptr,"spray.damage_profile","respawn",false,nullptr};
 writes=writeCount;
 assert(!applyValue(spray,38,false)&&writeCount==writes);
 assert(!applyValue(spray,15.5,false)&&writeCount==writes);
 role=HF_SESSION_JOINER;
 assert(!applyValue(spray,15,false)&&writeCount==writes);
 role=HF_SESSION_SOLO;
 assert(applyValue(spray,15,false)&&current==15);
 assert(applyValue(spray,0,true)&&current==base);
 Field bookmark{"",0,0,HF_TYPE_U32,"Torcher",spray_profiles::slotKeys[0],"now",false,nullptr};
 Field count{"",0,0,HF_TYPE_U32,"Torcher",spray_profiles::countKey,"now",false,nullptr};
 writes=writeCount;
 assert(applyValue(bookmark,15,false)&&current==base&&writeCount==writes);
 assert(applyValue(bookmark,0,true)&&current==base&&writeCount==writes);
 assert(applyValue(count,3,false)&&current==base&&writeCount==writes);
 assert(!applyValue(count,4,false)&&!applyValue(count,1.5,false)&&writeCount==writes);
 health.type=HF_TYPE_U16;assert(descriptor(&health).size==2);
 health.type=HF_TYPE_U64;assert(descriptor(&health).size==8);
 readable=true;modelRecord=true;base=current=1;held=false;
 Field model{"UnitComponentData",UINT64_C(0x4D1C334D294DFA97),8,HF_TYPE_F32,nullptr,"unit.scale_min","respawn",false,&native};
 assert(applyValue(model,2,false)&&scaleRequests==1&&queuedScale==2&&!queuedReset);
 held=true;assert(!applyValue(model,3,false)&&scaleRequests==1);
 held=false;assert(applyValue(model,0,true)&&scaleRequests==2&&queuedScale==1&&queuedReset);
 model.key="unit.radius";model.offset=16;
 assert(applyValue(model,2,false)&&scaleRequests==2);
 Native equipment{};equipment.type=HF_TYPE_U8;equipment.offset=196;
 Field grip{"EquipmentComponentData",7,196,HF_TYPE_U8,nullptr,"shodan.weapon.one_handed","respawn",false,&equipment};
 base=current=0;
 assert(descriptor(&grip).size==1);
 assert(applyValue(grip,1,false)&&current==1);
 assert(applyValue(grip,0,false)&&current==0);
 assert(applyValue(grip,0,true)&&current==base);
 role=HF_SESSION_JOINER;
 assert(!applyValue(grip,1,false)&&current==0);
 role=HF_SESSION_SOLO;
 bool unavailable=false;readable=false;
 assert(!applyValue(grip,1,false,&unavailable)&&unavailable);
 readable=true;loseReadback=true;
 assert(!applyValue(grip,1,false)&&!edits.count(identity(grip)));
 assert(blockedScalarRequests.count(identity(grip)));
 Field spawn{"EnemyRosterLevel11",11,0,HF_TYPE_F32,nullptr,"spawn.weight_11","mission",true,&equipment};
 stub.last_log=[](int){return "live edit of 000000000000000b EnemyRosterLevel11.weight (line 0) not applied: the last spawn weight of its enemy";};
 bool protectedSpawn=false;
 assert(!applyValue(spawn,0,false,&unavailable,&protectedSpawn)&&protectedSpawn);
 readable=true;loseReadback=false;current=1;protectedSpawn=false;
 assert(applyValue(spawn,0,false,&unavailable,&protectedSpawn)&&!protectedSpawn&&current==0);
}
