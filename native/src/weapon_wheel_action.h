#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <string>

namespace ammo_wheel {
// Read-only input layout for 25480438. See research/RESEARCH-LOG.md for
// HellForge Mod Bindings Menu and HD2Runtime layout evidence.
struct WheelAction {
    static constexpr uintptr_t ownerCell=0x347CF18, labels=0x26438A0;
    static constexpr unsigned stride=97, missing=13*stride;
    unsigned open=missing,up=missing,down=missing;
    bool ambiguous=false;
    bool mapped()const{return open!=missing&&!ambiguous;}
    void add(unsigned index,const char* text){
        if(index>=missing||!text)return;
        std::string name;
        for(;*text;++text){
            unsigned char c=*text;
            if(c==' '||c=='\t')continue;
            if(c>='A'&&c<='Z')c+='a'-'A';
            name+=char(c);
        }
        unsigned* slot=nullptr;
        if(name=="openweaponwheel")slot=&open;
        if(name=="weaponwheelup")slot=&up;
        if(name=="weaponwheeldown")slot=&down;
        if(!slot)return;
        if(*slot!=missing&&*slot!=index){
            if(slot==&open)ambiguous=true;
            *slot=missing+1;return;
        }
        *slot=index;
    }
    template<typename Read,typename Text>
    bool discover(uintptr_t base,uintptr_t owner,Read read,Text text){
        *this={};
        struct Header {uint64_t records;uint32_t capacity,empty,multiplier;};
        Header h{};
        if(!read(owner+686800,&h,20)||h.records!=owner+695128||h.capacity!=256||
           h.empty!=UINT32_MAX||h.multiplier!=8)return false;
        // Only query text for actual bound controls, never arbitrary IDs.
        struct Record {uint32_t code,count;uint8_t mappings[320];};
        static_assert(sizeof(Record)==328);
        std::array<Record,16> block{};
        for(unsigned i=0;i<256;i+=block.size()){
            if(!read(h.records+i*sizeof(Record),block.data(),sizeof block))return false;
            for(const auto& r:block){
                unsigned group=r.code>>16,action=r.code&65535;
                if(group>12||action>=stride||!r.count||r.count>16)continue;
                const unsigned index=group*stride+action;
                uint32_t id=0;
                if(!read(base+labels+4*index,&id,sizeof id))return false;
                if(id&&id!=UINT32_MAX)add(index,text(id));
            }
        }
        return mapped();
    }
    template<typename Read>
    bool sample(uintptr_t owner,Read read,bool& held,bool& pad,unsigned& directions)const{
        auto state=[&](unsigned index,uint8_t& bit){
            return index<missing&&read(owner+808+32*index,&bit,1)&&bit<=1;
        };
        uint8_t active=0,device=0,u=0,d=0;
        if(!mapped()||!state(open,active)||!read(owner+0xE1AD5,&device,1)||device>1)return false;
        held=active!=0;pad=device!=0;directions=0;
        if(held&&state(up,u)&&state(down,d))directions=u|(d<<1);
        return true;
    }
};
}
