// Capture the local avatar's health independently of the editable spawn template.
struct Vitals {uint32_t entity=0;int hp=0,max=0;uint32_t life=0;};
static std::mutex vitalsLock;
static Vitals latestVitals;
std::string healthObservation(){
    std::lock_guard<std::mutex> guard(vitalsLock);
    return latestVitals.entity?std::to_string(latestVitals.hp)+" / "+std::to_string(latestVitals.max):"No live solo avatar sample";
}
void observeArmorHealth(uint32_t,uint32_t,int,int);
static void observeHealth(HfMod* mod,uint32_t entity){
    auto api=HF_API(mod);auto manager=hf_global_HealthManager(mod);
    HfHealthManager hdr{};Vitals current;static uint32_t lastIndex=0;
    if(entity && manager && !api->read((uintptr_t)manager,&hdr,sizeof hdr) && hdr.count && hdr.count<=65536 && hdr.records && hdr.ext && hdr.descriptors){
        auto matches=[&](uint32_t index){
            uintptr_t desc=0;uint32_t id=0;
            return index<hdr.count && !api->read((uintptr_t)hdr.descriptors+index*sizeof(void*),&desc,sizeof desc) && desc &&
                !api->read(desc+8,&id,4)&&id==entity;
        };
        if(!matches(lastIndex)){lastIndex=0;while(lastIndex<hdr.count && !matches(lastIndex))++lastIndex;}
        if(lastIndex<hdr.count){
            auto row=(uintptr_t)hdr.records+lastIndex*0x1b8;
            if(!api->read(row+0x14,&current.hp,4)&&!api->read(row+0x19c,&current.life,4)&&
               !api->read((uintptr_t)hdr.ext+lastIndex*0x1c+0x14,&current.max,4))current.entity=entity;
        }
    }
    observeArmorHealth(current.entity,current.life,current.hp,current.max);
    std::lock_guard<std::mutex> guard(vitalsLock);latestVitals=current;
}
