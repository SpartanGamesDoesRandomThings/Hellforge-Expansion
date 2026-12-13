#pragma once
#include <cstdint>
#include <deque>
#include <algorithm>

// One sample interval can include several hits, healing or other health changes.
// These records describe net HP changes, never a computed mitigation percentage.
namespace armor_samples {
struct Sample {
    uint32_t kit=0,kind=0,hits=0;
    int before=0,after=0,maximum=0;
    int64_t incoming=0,submitted=0;
    unsigned slot=0;
    bool local=false;
};
struct Trace {
    std::deque<Sample> history;
    Sample pending{};
    uint32_t avatar=0,life=0;
    bool mixed=false;
    uint32_t evicted=0;
    void hit(uint32_t target,uint32_t kit,unsigned slot,bool local,uint32_t kind,int amount,int submitted){
        if(!avatar||target!=avatar||!kit||amount<=0)return;
        if(pending.hits&&(pending.kit!=kit||pending.slot!=slot||pending.local!=local||pending.kind!=kind))mixed=true;
        if(pending.hits>=1024){mixed=true;return;}
        pending.kind=kind;pending.slot=slot;pending.kit=kit;pending.local=local;
        ++pending.hits;pending.incoming+=amount;pending.submitted+=submitted;
    }
    void observe(uint32_t entity,uint32_t state,int hp,int maximum){
        if(!mixed&&pending.hits&&avatar==entity&&state==life&&maximum==pending.maximum&&hp>=0&&hp<=maximum){
            pending.after=hp;
            if(history.size()==64){
                // A long stream of 1 HP ticks previously erased every other setting.
                // Prefer replacing an older sample for the same condition.
                auto prior=std::find_if(history.begin(),history.end(),[&](const Sample& s){
                    return s.kit==pending.kit&&s.slot==pending.slot&&s.local==pending.local&&
                        s.kind==pending.kind&&(s.before==1)==(pending.before==1);
                });
                history.erase(prior==history.end()?history.begin():prior);
                if(evicted!=UINT32_MAX)++evicted;
            }
            history.push_back(pending);
        }
        avatar=hp>0&&hp<=maximum?entity:0;life=state;
        pending={};pending.before=hp;pending.maximum=maximum;mixed=false;
    }
};
}
