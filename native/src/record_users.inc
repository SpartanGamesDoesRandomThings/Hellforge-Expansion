using RecordKey=std::pair<std::string,uint64_t>;
static std::map<RecordKey,std::set<std::string>> consumers;
static void indexConsumers(const catalog::Catalog& data){
    consumers.clear();
    for(const auto& row:data.rows){
        if(row.component!="ProjectileSettings" && row.component!="ExplosionSettings" &&
           row.component!="DamageInfo" && row.component!="StatusEffectSettings" &&
           row.component!="ArcSettings" && row.component!="BeamSettings")continue;
        auto& names=consumers[{row.component,row.ref}];
        names.insert(row.also.begin(),row.also.end());
        if(!row.object)continue;
        const auto& cat=row.object->category;
        if((cat=="projectiles" && row.component=="ProjectileSettings") ||
           (cat=="explosions" && row.component=="ExplosionSettings") ||
           (cat=="statuses" && row.component=="StatusEffectSettings") ||
           (cat=="damage" && row.component=="DamageInfo"))continue;
        names.insert(row.object->name);
    }
    for(auto it=consumers.begin();it!=consumers.end();)if(it->second.empty())it=consumers.erase(it);else ++it;
}
