// Pinned build: the SDK exposes the entity component table pointers. SHODAN's
// LDLD header identifies the type and payload length. Modified layouts fail closed.
using TypedSlot=hfe::ComponentSlot;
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
    const unsigned size=bytes-tail;
    if(!stride||size<stride+16||size>4096u*(stride+32u))return 0;
    const unsigned limit=(size-stride)/16u;
    std::vector<TypedSlot> bucket(limit<8192u?limit:8192u);
    if(api->read(table,bucket.data(),bucket.size()*sizeof(TypedSlot)))return 0;
    const unsigned offset=hfe::componentOffset(bucket,size,stride,diver);
    return offset?table+offset:0;
}
