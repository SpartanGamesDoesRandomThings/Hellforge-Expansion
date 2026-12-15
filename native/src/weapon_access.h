#pragma once
#include "hellforge_lua.h"
#include <cstring>
namespace weapon_access {
inline bool slot(double n){return n==1||n==3;}
inline bool grip(double n){return n==0||n==1;}
struct Bridge {
    decltype(&hellforge_lua_info) info=nullptr;
    decltype(&hellforge_lua_mod) acquire=nullptr;
    decltype(&hellforge_lua_get) get=nullptr;
    decltype(&hellforge_lua_set) set=nullptr;
    decltype(&hellforge_lua_clear) clear=nullptr;
    HfMod* handle=nullptr;
    const char* ready(){
        if(!info||!acquire||!get||!set||!clear)return "Loader bridge missing";
        HfLuaInfo state{};state.size=sizeof state;
        if(!info(&state)||state.bridge!=HF_LUA_BRIDGE_VERSION||state.sdk<17||
           !state.build||std::strcmp(state.build,"25480438"))return "Loader build mismatch";
        if(!(state.ready&2))return "Waiting for equipment data";
        if(!handle)handle=acquire("hfe.weapon-options");
        return handle?nullptr:"Loader registration failed";
    }
    int access(bool armory,uint64_t ref,double original,HfLiveValue& live,const double* change,bool reset,const char*& reason){
        reason=ready();if(reason)return 0;
        const auto* component=armory?"LoadoutEntryComponentData":"EquipmentComponentData";
        const unsigned offset=armory?4:196,type=armory?HF_TYPE_U32:HF_TYPE_U8;
        if(reset)return clear(handle,component,ref,offset,type);
        HfLuaValue sample{};
        int result=get(handle,component,ref,offset,type,&sample);
        if(!result||sample.type!=type){reason=armory?"No armory record":"No grip record";return 0;}
        auto valid=armory?slot:grip;
        const bool own=sample.holder&&!std::strcmp(sample.holder,"lua.hfe.weapon-options");
        if(!valid(sample.now)||!valid(sample.base)||(change&&!valid(*change))||
           (armory&&!own&&sample.base!=original)){reason="Unexpected equipment value";return 0;}
        live.now={type,sample.now,0};live.base={type,own&&armory?original:sample.base,0};
        live.mod=own&&armory?nullptr:sample.holder;
        if(!change)return result;
        if(sample.holder&&!own){reason="Controlled by another mod";return 0;}
        return set(handle,component,ref,offset,type,*change,0,0);
    }
};
}
