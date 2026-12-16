#pragma once
#include "hellforge_mod.h"
#include <cstddef>
#include <map>

// Only for an unavailable SDK field read. The component accessor excludes
// shared and ambiguous records. Never write through an address saved earlier.
namespace grip_access {
static_assert(sizeof(HfEquipment)==232 && offsetof(HfEquipment,one_handed)==196);
struct Override { uintptr_t record; uint8_t original,last; };
struct Records {
    std::map<uint64_t,Override> held;
    const char* status="";

    int access(const HfApi* api,HfMod* owner,uint64_t ref,HfLiveValue& live,const double* change,bool reset){
        status="grip_missing";
        if(!ref|| !api->component_record || !api->read || !api->write)return 0;
        auto it=held.find(ref);
        uint32_t stride=0;
        const auto record=api->component_record("EquipmentComponentData",ref,&stride);
        if(!record)return 0;
        status="grip_layout";
        if(stride!=sizeof(HfEquipment))return 0;
        const auto at=record+offsetof(HfEquipment,one_handed);
        uint8_t now=0;
        status="grip_invalid";
        if(api->read(at,&now,1)||now>1)return 0;
        if(it!=held.end()&&(record!=it->second.record||now!=it->second.last)){
            // The game rebuilt the record or a different owner replaced the value.
            held.erase(it);
            if(reset)return HF_APPLIES_RESPAWN;
            it=held.end();
            if(change){status="grip_changed";return 0;}
        }
        const auto base=it==held.end()?now:it->second.original;
        live.now={HF_TYPE_U8,double(now),0};
        live.base={HF_TYPE_U8,double(base),0};
        live.mod=nullptr;
        if(!change&&!reset)return HF_APPLIES_RESPAWN;
        if(reset&&it==held.end())return HF_APPLIES_RESPAWN;
        if(!reset){
            HfSession session{};api->session(owner,&session);
            if(session.role!=HF_SESSION_SOLO||(*change!=0&&*change!=1))return 0;
        }
        const auto target=reset?base:static_cast<uint8_t>(*change);
        status="grip_write";
        if(now!=target){
            uint8_t check=0;
            if(api->component_record("EquipmentComponentData",ref,&stride)!=record||stride!=sizeof(HfEquipment)||
               api->read(at,&check,1)||check!=now||api->write(at,&target,1))return 0;
            if(api->read(at,&check,1)||check!=target){
                // Preserve ownership for a later reset if verification was interrupted.
                held[ref]={record,base,target};
                status="grip_unconfirmed";
                return 0;
            }
        }
        if(reset)held.erase(ref);
        else held[ref]={record,base,target};
        live.now.number=target;
        return HF_APPLIES_RESPAWN;
    }
    void release(const HfApi* api,HfMod* owner){
        for(auto it=held.begin();it!=held.end();){
            const auto ref=(it++)->first;
            HfLiveValue v{};access(api,owner,ref,v,nullptr,true);
        }
    }
};
}
