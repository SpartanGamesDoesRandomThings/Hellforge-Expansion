// Resolve physical aliases only on a button press, never per frame.
struct FactionResult {int staged,shared,skipped;};
static FactionResult stageFaction(const std::string& faction,faction_batch::Metric metric,double tenths,bool reset){
    std::set<std::string> names,seen,occupied;
    std::map<std::string,std::string> saved;
    for(const auto& obj:nativeCatalog.objects)
        if(obj->category==faction&&obj->faction==faction)names.insert(obj->name);
    for(const auto& entry:pending){
        const auto* row=fields[entry.second.index].native;
        if(row)occupied.insert(row->link);
    }
    for(const auto& entry:desired){
        auto found=lookup.find(entry.first);
        if(found==lookup.end())continue;
        const auto* row=fields[found->second].native;
        if(row&&!saved.emplace(row->link,entry.first).second)occupied.insert(row->link);
    }
    int staged=0,shared=0,skipped=0;
    for(int i=0;i<(int)fields.size();++i){
        const auto& field=fields[i];const auto* r=field.native;
        if(!r||field.count||!faction_batch::matches(*r,faction,metric))continue;
        const auto id=identity(field);
        auto prior=saved.find(r->link);
        if(prior!=saved.end()&&prior->second!=id)continue;
        if(!seen.insert(r->link).second)continue;
        if(!faction_batch::isolated(nativeCatalog,*r,names)){++shared;continue;}
        if(occupied.count(r->link)){++skipped;continue;}
        double value=0;
        if(reset){
            if(prior==saved.end()&&!edits.count(id))continue;
        }else{
            HfLiveValue sample{};double base=0;
            if(!readScalar(field,sample)||sample.base.type!=field.type||sample.now.type!=field.type||
               !std::isfinite(sample.now.number)||!originalValue(field,base,&sample,true)||
               !faction_batch::scale(base,tenths,field.type!=HF_TYPE_F32,field.low,field.high,value)||
               !validStageField(i,value)){++skipped;continue;}
            if(value==sample.now.number)continue;
        }
        pending[id]={i,value,reset};++staged;
    }
    snprintf(message,sizeof message,"%s: %d staged, %d shared outside faction, %d unavailable or busy.",
             faction_batch::name(faction),staged,shared,skipped);
    return {staged,shared,skipped};
}
