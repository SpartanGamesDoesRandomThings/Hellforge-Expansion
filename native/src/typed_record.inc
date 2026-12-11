// Pinned build: the SDK exposes the entity component table pointers. SHODAN's
// LDLD header identifies the type and payload length. Modified layouts fail closed.
struct TypedSlot { uint64_t key; uint32_t index, pad; };
uintptr_t typedRecord(const char* name,uint32_t kind,unsigned stride,unsigned tail,int& slot)
{
    uint32_t actual=0;
    uintptr_t official=api->component_record(name,diver,&actual);
    if (official) return actual==stride ? official : 0;
    auto entities=hf_global_EntityManager(owner);
    if (!entities) return 0;
    auto header=[&](unsigned i,uintptr_t& table,uint32_t& bytes) {
        uint32_t h[4]={},index=0;
        return read(uintptr_t(&entities->component_tables)+8*i,table) && table>=32 &&
            read(table-32,index) && index==i && read(table-24,h) &&
            h[0]==0x444c444c && h[1]==1 && h[2]==kind && (bytes=h[3])>tail;
    };
    uintptr_t table=0; uint32_t bytes=0;
    if (slot<0 || !header(unsigned(slot),table,bytes)) {
        slot=-1;
        for (unsigned i=0;i<324;++i) if (header(i,table,bytes)) {slot=int(i);break;}
        if (slot<0) return 0;
    }
    unsigned size=bytes-tail, per=stride+2*sizeof(TypedSlot), count=size/per;
    if (!count || count>4096 || size%per) return 0;
    std::vector<TypedSlot> bucket(2*count);
    if (api->read(table,bucket.data(),bucket.size()*sizeof(TypedSlot))) return 0;
    unsigned idx=count,used=0;
    for (auto& e:bucket) {
        // Empty buckets have no record index; ignore their unused payload.
        if (!e.key) continue;
        if (e.pad || e.index>=count) return 0;
        ++used;
        if (e.key==diver) {if (idx!=count) return 0;idx=e.index;}
    }
    if (idx==count || used!=count) return 0;
    for (auto& e:bucket) if (e.key && e.key!=diver && e.index==idx) return 0;
    return table+bucket.size()*sizeof(TypedSlot)+idx*stride;
}
