#include "../require-assertions.h"
#include <cstdio>
#include <cstdlib>
#include "../../src/ammo.cpp"
static HfApi testApi{};
HfApi* HF_API(HfMod*){return &testApi;}
static uint32_t indexNow=0,modulo=3;
static uint32_t value(void*,uint32_t,uint32_t){return indexNow;}
static void step(void*,uint32_t,uint32_t){indexNow=(indexNow+1)%modulo;}
static struct {uint64_t ref=123;uint32_t entity=42;uint8_t pad[8]{};uint8_t flags=1;} desc;
static char data[256]{};
static unsigned refreshes=0;
void* hf_global_ProjectileWeapons(HfMod*){return data;}
HfFn_ProjectileWeaponRateSeed hf_fn_ProjectileWeaponRateSeed(HfMod*){return [](void* manager,const uint8_t* entity){
 assert(manager==data && entity==(uint8_t*)&desc);++refreshes;
};}
void* hf_global_WeaponDatas(HfMod*){return data;}
void* hf_global_WeaponManager(HfMod*){return nullptr;}
HfFn_WeaponFunctionValue hf_fn_WeaponFunctionValue(HfMod*){return value;}
HfFn_WeaponFunctionPress hf_fn_WeaponFunctionPress(HfMod*){return step;}
HfFn_EntityDescriptor hf_fn_EntityDescriptor(HfMod*){return [](uint32_t)->void*{return &desc;};}
HfFn_WeaponDataRecord hf_fn_WeaponDataRecord(HfMod*){return [](void*)->void*{return data;};}
int hf_hook_WeaponProjectileType(HfMod*,HfFn_WeaponProjectileType,HfFn_WeaponProjectileType* out,int){*out=[](uint64_t,uint32_t){return 90u;};return 0;}
int hf_hook_ProjectileFire(HfMod*,HfFn_ProjectileFire,HfFn_ProjectileFire*,int){return 0;}
int main(){
 api=&testApi;
 ammo_native_cycle_mode(0); // retain independent-mode regression coverage
 static int role=HF_SESSION_SOLO;testApi.session=[](HfMod*,HfSession*s){s->role=role;};
 static bool readable=true;testApi.read=[](uintptr_t p,void* b,size_t n){if(!readable)return 1;memcpy(b,(void*)p,n);return 0;};
 testApi.get_live=[](HfMod*,uint64_t,const HfField*,HfLiveValue*v){v->now.number=0;return true;};
 static bool resident=false;testApi.load_package=[](HfMod*,uint64_t){return resident?(int)HF_PACKAGE_RESIDENT:99;};
 resource=123;weapon=42;names[123]="Sample";
 labels[140]="A";labels[141]="B";labels[142]="C";
 physicalSlots[123]=ammo_wheel::decodeSlots(3,{140,141,142},[](uint32_t){return true;});
 auto shot=[](){ammo_tick(nullptr,1);return nextRound?firedType(0,42):90u;};
 auto choice=[](size_t i){
    auto v=ammo_equipped_preview();auto list=v.choices();
    if(i>=list.size()){
        std::fprintf(stderr,"Selector fixture: choice %zu unavailable (%zu choices, entity %u, active %u, pending %u).\n",
                     i,list.size(),v.entity,v.activeExtra,v.pendingExtra);
        std::abort();
    }
    return ammo_wheel::Request{v.context(),list[i]};
 };
 ammo_rate_changed(resource);assert(shot()==90&&refreshes==1);
 for(unsigned side=0;side<2;++side)for(unsigned function:{1u,2u,3u,4u,5u,8u}){
  memset(data,0,sizeof data);memcpy(data+184+4*side,&function,4);indexNow=0;modulo=(function==8||function==4)?2:3;
  clear();remembered.clear();assert(shot()==90);
  for(unsigned i=0;i<modulo;++i){step(nullptr,42,function);assert(shot()==90);}
  for(unsigned expected:{140u,141u,142u,90u}){
    ammo_advance_standard();assert(shot()==expected);assert(indexNow==0);assert(firedType(0,48)==90);
  }
  ammo_advance();assert(shot()==140);
  step(nullptr,42,function);assert(shot()==((function==8||function==4)?90u:140u));
  assert(indexNow==1);
 }
 // HFE donors use primary handling; native secondary remains independent.
 memset(data,0,sizeof data);unsigned binding=8;memcpy(data+184,&binding,4);
 indexNow=1;clear();remembered.clear();assert(shot()==90);
 assert(ammo_request_extra(choice(2)));assert(shot()==141&&indexNow==0);
 assert(!ammo_equipped_preview().factoryEffective());
 static unsigned fireCalls=0;static uint32_t firedProjectile=0;
 nextFire=[](void*,uint32_t,uint8_t,uint64_t,uint32_t,uint32_t type,uint64_t,uint32_t,float,float,float){++fireCalls;firedProjectile=type;};
 fire(nullptr,42,0,0,0,90,0,0,0,0,0);
 assert(fireCalls==1&&firedProjectile==141);
 fire(nullptr,48,0,0,0,90,0,0,0,0,0);
 assert(fireCalls==2&&firedProjectile==90);
 assert(ammo_request_extra(choice(0)));assert(shot()==90&&indexNow==0);
 step(nullptr,42,8);assert(shot()==90&&indexNow==1); // native secondary is untouched
 assert(ammo_equipped_preview().factoryEffective());
 fire(nullptr,42,0,0,0,90,0,0,0,0,0);
 assert(fireCalls==3&&firedProjectile==90);
 auto stale=choice(1);++revision;assert(shot()==90);assert(!ammo_request_extra(stale));
 assert(ammo_request_extra(choice(1)));++revision;assert(shot()==90); // queued then invalidated
 // Native ammo changes take precedence over queued selection.
 assert(ammo_request_extra(choice(1)));indexNow=0;assert(shot()==90);
 // A pending first donor can be cancelled by choosing native, even before it loads.
 packages[140]=54;assert(ammo_request_extra(choice(1)));assert(shot()==90);
 assert(ammo_equipped_preview().pendingExtra==140&&ammo_equipped_preview().current().origin==ammo_wheel::Origin::extra);
 assert(ammo_equipped_preview().factoryEffective()&&ammo_equipped_preview().effective().origin==ammo_wheel::Origin::factory);
 assert(ammo_request_extra(choice(0)));assert(shot()==90);resident=true;assert(shot()==90);
 packages.clear();resident=false;
 // Loading preserves current active override until the requested package is resident.
 assert(ammo_request_extra(choice(1)));assert(shot()==140);
 packages[141]=55;assert(ammo_request_extra(choice(2)));assert(shot()==140);
 // Returning to the active extra must cancel a different pending package.
 assert(ammo_request_extra(choice(1)));assert(shot()==140);
 assert(ammo_equipped_preview().pendingExtra==0);
 resident=true;assert(shot()==140);resident=false;
 assert(ammo_request_extra(choice(2)));assert(shot()==140);
 resident=true;assert(shot()==141);assert(shot()==141);
 resident=false;packages[142]=56;assert(ammo_request_extra(choice(3)));assert(shot()==141);
 indexNow=1;assert(shot()==90);resident=true;assert(shot()==90);packages.clear();
 // Existing editor Use/Cycle routes through the same stable choices.
 ammo_use("Other weapon",140);assert(shot()==90);
 ammo_use("Sample",999);assert(shot()==90);
 ammo_use("Sample",support_ammo::cycleRequest);assert(shot()==140);
 ammo_use("Sample",142);assert(shot()==142);
 // Re-equipping in the same local avatar session restores the last extra;
 // stale requests for an old entity or revision are rejected.
 auto oldRequest=choice(1);HfWeaponEvent ev{};ev.resource=123;ev.entity=43;
 ammo_advance(); // must not advance the newly equipped entity

 ammo_weapon(&ev);desc.entity=43;ammo_tick(nullptr,1);
 assert(ammo_selected_projectile()==142&&firedType(0,42)==90&&firedType(0,43)==142);
 assert(!ammo_request_extra(oldRequest));
 ev.entity=42;ammo_weapon(&ev);desc.entity=42;assert(shot()==142);
 // F10 issued before a native-mode change is discarded rather than applied
 // after the game chooses a factory mode.
 ammo_advance();indexNow=1;assert(shot()==90);assert(shot()==90);
 ammo_advance();assert(shot()==140);
 // A slot edit invalidates queued shortcuts and any old selection.
 ammo_advance();auto edited=physicalSlots[123];edited.configured[0]=141;
 physicalSlots[123]=edited;remembered.erase(resource);invalidateOwner(false);
 assert(shot()==90);physicalSlots[123].configured[0]=140;
 invalidateOwner(false);assert(shot()==90);
 ammo_advance();assert(shot()==140);
 // Disabling slots or an invalid recipient clears active/pending state.
 physicalSlots[123].enabled=0;assert(shot()==90);
 physicalSlots[123].enabled=3;assert(shot()==90);
 ammo_advance();assert(shot()==140);
 role=HF_SESSION_SOLO+1;assert(shot()==90&&!ammo_equipped_preview().available());
 role=HF_SESSION_SOLO;assert(shot()==90);
 ammo_advance();assert(shot()==140);
 readable=false;assert(shot()==90&&!ammo_equipped_preview().available());
 readable=true;assert(shot()==140); // same session remembered choice
 ammo_tick(nullptr,0);assert(!ammo_equipped_preview().available()&&!ammo_selected_projectile());
 assert(shot()==90);
 // Native control now advances the existing selector, not a second wheel.
 ammo_native_cycle_mode(1);indexNow=0;modulo=2;clear();remembered.clear();assert(shot()==90);
 step(nullptr,42,8);assert(shot()==90);
 step(nullptr,42,8);assert(shot()==140);
 step(nullptr,42,8);assert(shot()==141);
 step(nullptr,42,8);assert(shot()==142);
 step(nullptr,42,8);assert(shot()==90);
 assert(indexNow==0); // HFE cycle restores primary before returning to native
 step(nullptr,42,8);assert(shot()==90);
 step(nullptr,42,8);assert(shot()==140);
 assert(ammo_request_extra(choice(0)));assert(shot()==90);
 // Changing non-ammo functions or reseeding fire rate must never cycle or clear.
 binding=2;memcpy(data+184,&binding,4);indexNow=0;modulo=3;assert(shot()==90);
 assert(ammo_request_extra(choice(1)));assert(shot()==140);
 for(unsigned i=0;i<6;++i){step(nullptr,42,2);assert(shot()==140);}
 ammo_native_cycle_mode(2);assert(shot()==140); // old saved legacy mode migrates to actual ammo
 for(unsigned function:{1u,2u,3u,5u,6u,7u,9u}){
    binding=function;memcpy(data+184,&binding,4);step(nullptr,42,function);assert(shot()==140);
 }
 ammo_rate_changed(resource);auto oldRefresh=refreshes;assert(shot()==140&&refreshes==oldRefresh+1);
 // Halt's Magazine selector is an actual ammunition source.
 binding=4;memcpy(data+184,&binding,4);indexNow=0;modulo=2;
 assert(shot()==140);
 assert(ammo_request_extra(choice(0)));assert(shot()==90);
 step(nullptr,42,4);assert(shot()==90);step(nullptr,42,4);assert(shot()==140);
 assert(ammo_equipped_preview().nativeFunctionType==4);
 // A rate refresh can coincide with an observed index change; rebaseline without advancing.
 ammo_rate_changed(resource);indexNow=1;assert(shot()==140&&indexNow==0);
 assert(ammo_equipped_preview().activeExtra==140);
 packages[141]=55;resident=false;assert(ammo_request_extra(choice(2)));assert(shot()==140);
 ammo_rate_changed(resource);indexNow=1;assert(shot()==140&&indexNow==0);
 assert(ammo_equipped_preview().pendingExtra==141);
 // Invalidating only the pending slot must preserve a different active donor.
 physicalSlots[123].configured[1]=0;
 assert(shot()==140&&ammo_equipped_preview().pendingExtra==0);
 physicalSlots[123].configured[1]=141;
 assert(shot()==140); // republish the equipped snapshot after restoring a slot
 assert(ammo_request_extra(choice(2)));resident=true;assert(shot()==141&&indexNow==0);
 // Native cycle selects alternate normally after HFE ends; no handling write.
 assert(ammo_request_extra(choice(0)));assert(shot()==90&&indexNow==0);
 step(nullptr,42,4);assert(shot()==90&&indexNow==1);
 assert(ammo_request_extra(choice(1)));assert(shot()==140&&indexNow==0);
 std::vector<uint32_t> choices;
 for(double n:{140.,140.,141.,142.,143.,-1.,1.5})support_ammo::append(choices,n,[](uint32_t){return true;});
 assert((choices==std::vector<uint32_t>{140,141,142}));
}
