// Read-only view adapter. No loader writes or external file mutations.
static std::set<std::string> observedOwnership;
static hfe::StatEvidence ownershipFor(const Field& f,const HfLiveValue* sample=nullptr,bool readable=false){
    hfe::StatEvidence e;if(!basicScalar(f))return e;
    const auto id=identity(f);e.float32=f.type==HF_TYPE_F32;
    if(f.native&&f.native->hasModDefault)e.modDefault=f.native->modDefault;
    HfLiveValue read{};
    if(!sample){readable=readScalar(f,read);sample=&read;}
    double stock=0;if(originalValue(f,stock,sample,readable))e.stock=stock;
    e.readable=readable;
    if(readable){
        if(std::isfinite(sample->now.number))e.live=sample->now.number;
        if(std::isfinite(sample->base.number))e.sdkBase=sample->base.number;
        if(sample->mod)e.sdkBaseMod=sample->mod;
    }
    auto ext=externalValues.find(id);if(ext!=externalValues.end()){
        e.externalFile=ext->second;auto source=externalSources.find(id);
        if(source!=externalSources.end())e.fileSource=source->second;
    }
    auto applied=edits.find(id),saved=desired.find(id),failed=blockedScalarRequests.find(id);
    if(applied!=edits.end())e.requested=applied->second;else if(saved!=desired.end())e.requested=saved->second;
    if(failed!=blockedScalarRequests.end())e.blocked=failed->second;
    auto draft=pending.find(id);if(draft!=pending.end()){
        e.resetPending=draft->second.reset;if(!e.resetPending)e.staged=draft->second.value;
    }
    auto state=hfe::statState(e);
    if(hfe::externalEvidence(e)||state==hfe::StatState::Conflict||state==hfe::StatState::Unattributed)
        observedOwnership.insert(id);
    else observedOwnership.erase(id);
    return e;
}
static std::vector<int> ownershipCandidates(){
    std::set<int> unique;
    auto add=[&](const std::string& id){auto it=lookup.find(id);if(it!=lookup.end()&&basicScalar(fields[it->second]))unique.insert(it->second);};
    for(const auto& e:externalValues)add(e.first);
    for(const auto& e:desired)add(e.first);
    for(const auto& e:edits)add(e.first);
    for(const auto& e:pending)add(e.first);
    for(const auto& id:observedOwnership)add(id);
    return {unique.begin(),unique.end()};
}
