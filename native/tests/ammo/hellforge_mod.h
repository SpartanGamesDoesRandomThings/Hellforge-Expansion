#pragma once
#include <cstdint>
#include <cstddef>
struct HfMod{};
struct HfValue{double number;};
struct HfLiveValue{HfValue base,now;};
struct HfField{const char* comp;int build,offset,size,type,zero;};
struct HfSession{int role;};
struct HfWeaponEvent{uint32_t entity;uint64_t resource;};
enum { HF_TYPE_U32,HF_UI_OVERLAY,HF_PACKAGE_RESIDENT,HF_SESSION_SOLO };
using HfFn_WeaponProjectileType=uint32_t(*)(uint64_t,uint32_t);
using HfFn_ProjectileFire=void(*)(void*,uint32_t,uint8_t,uint64_t,uint32_t,uint32_t,uint64_t,uint32_t,float,float,float);
using HfFn_WeaponFunctionValue=uint32_t(*)(void*,uint32_t,uint32_t);
using HfFn_WeaponFunctionPress=void(*)(void*,uint32_t,uint32_t);
using HfFn_EntityDescriptor=void*(*)(uint32_t);
using HfFn_WeaponDataRecord=void*(*)(void*);
struct HfApi{
 unsigned version,size;
 int (*ui_open)(HfMod*,const char*,int);int (*ui_set)(HfMod*,int,const char*,const char*,const char*);int(*ui_close)(HfMod*,int);
 bool(*get_live)(HfMod*,uint64_t,const HfField*,HfLiveValue*);
 int(*load_package)(HfMod*,uint64_t);void(*log)(HfMod*,const char*,...);
 const char*(*mod_folder)(HfMod*);void(*session)(HfMod*,HfSession*);int(*read)(uintptr_t,void*,size_t);
};
HfApi* HF_API(HfMod*);
inline auto hf_fn_MagazineCapacity(HfMod*){return (int(*)(void*,unsigned))nullptr;}
inline auto hf_fn_MagazineRounds(HfMod*){return hf_fn_MagazineCapacity(nullptr);}
inline auto hf_fn_AddMagazineRounds(HfMod*){return (void(*)(void*,unsigned,int))nullptr;}
void* hf_global_WeaponManager(HfMod*);
void* hf_global_WeaponDatas(HfMod*);
int hf_hook_ProjectileFire(HfMod*,HfFn_ProjectileFire,HfFn_ProjectileFire*,int);
int hf_hook_WeaponProjectileType(HfMod*,HfFn_WeaponProjectileType,HfFn_WeaponProjectileType*,int);
HfFn_WeaponFunctionValue hf_fn_WeaponFunctionValue(HfMod*);
HfFn_WeaponFunctionPress hf_fn_WeaponFunctionPress(HfMod*);
HfFn_EntityDescriptor hf_fn_EntityDescriptor(HfMod*);
HfFn_WeaponDataRecord hf_fn_WeaponDataRecord(HfMod*);

using HfFn_ProjectileWeaponRateSeed=void(*)(void*,const uint8_t*);
HfFn_ProjectileWeaponRateSeed hf_fn_ProjectileWeaponRateSeed(HfMod*);
void* hf_global_ProjectileWeapons(HfMod*);
