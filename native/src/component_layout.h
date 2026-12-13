#pragma once
#include <cstdint>
#include <vector>

namespace hfe {
struct ComponentSlot { uint64_t key; uint32_t index,pad; };
static_assert(sizeof(ComponentSlot)==16);
// A table can reserve records without indexing them. Accept only one layout
// consistent with both the payload extent and the SDK's linear probing rule.
inline unsigned componentOffset(const std::vector<ComponentSlot>& slots,unsigned bytes,
                                unsigned stride,uint64_t key){
    if(!stride||!key)return 0;
    unsigned found=0,used=0,high=0,hits=0,index=0;
    for(unsigned n=1;n<=slots.size()&&n<=8192;++n){
        const auto& s=slots[n-1];
        if(s.key){
            if(s.pad||s.index>=4096)break;
            ++used;
            if(s.index>=high)high=s.index+1;
            if(s.key==key){++hits;index=s.index;}
        }
        const unsigned prefix=n*16;
        if(prefix>=bytes||hits>1)break;
        if(hits!=1||n>2*used||(bytes-prefix)%stride)continue;
        const unsigned count=(bytes-prefix)/stride;
        if(count<high||count>4096||count>used+2)continue;
        bool valid=true;
        for(unsigned i=0;i<n&&valid;++i){
            const auto& item=slots[i];
            if(!item.key)continue;
            if(item.key!=key&&item.index==index){valid=false;break;}
            for(unsigned j=unsigned(item.key%n);j!=i;j=(j+1)%n)
                if(!slots[j].key||slots[j].key==item.key){valid=false;break;}
        }
        if(!valid)continue;
        if(found)return 0;
        found=prefix+index*stride;
    }
    return found;
}
}
