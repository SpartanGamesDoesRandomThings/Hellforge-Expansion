static bool automaticSlide(const char* target){
    const bool local=!strcmp(target,"Helldiver");
    for(auto key: {local?"extended.diver.effect_oxygenator_speed":"extended.armor.effect_oxygenator_speed",
                   local?"extended.diver.effect_oxygenator_duration":"extended.armor.effect_oxygenator_duration"}){
        auto draft=pending.find(std::string(target)+"|"+key);
        double value=0;
        if(draft!=pending.end())value=draft->second.reset?0:draft->second.value;
        else read_tuning(target,key,&value);
        if(value>0&&value<=effect_range::slideMax)return true;
    }
    return false;
}
static void stageSlideCleanup(){
    // Retire an older manual boost when the last multiplier is explicitly cleared.
    // An isolated, manual boost remains valid until the user edits the slide controls.
    for(const auto& item:pending){
        const auto& field=fields[item.second.index];
        if(!field.target||!field.key||!strstr(field.key,".effect_oxygenator_")||
           (!item.second.reset&&item.second.value>0)||automaticSlide(field.target))continue;
        const char* key=!strcmp(field.target,"Helldiver")?"extended.diver.effect_slide_boost":"extended.armor.effect_slide_boost";
        const auto id=std::string(field.target)+"|"+key;
        auto found=lookup.find(id);
        // A reset shared onto an already-default multiplier must leave a
        // standalone manual boost on that recipient alone.
        double previous=0;
        if(!read_tuning(field.target,field.key,&previous)||previous<=0)continue;
        double manual=0;
        if(found!=lookup.end()&&!pending.count(id)&&read_tuning(field.target,key,&manual)&&manual>0)
            pending.emplace(id,Draft{found->second,0,true});
    }
}
