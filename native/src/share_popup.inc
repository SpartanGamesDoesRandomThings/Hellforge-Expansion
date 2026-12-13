// This dialog owns a private selection. Only Stage writes to the editor's
// regular pending map, so closing or deselecting never discards earlier edits.
static armor_share::Dialog sharePopup;
static void startShare(const Field& source,double value,const char* display,bool reset=false){
    auto& popup=sharePopup;
    popup.close();
    popup.key=armor_share::destination(source.key);
    if(popup.key.empty())return;
    popup.reset=reset;
    popup.value=reset?0:value;
    popup.title=std::string(source.label)+"   /   "+(reset?"Restore each armor's default":display);
    for(const auto& kit:armor_share::kits){
        if(!strcmp(kit.name,source.target))continue;
        const auto found=lookup.find(std::string(kit.name)+"|"+popup.key);
        if(found==lookup.end())continue;
        const auto& field=fields[found->second];
        if(field.type!=source.type||field.count!=source.count||(!reset&&(value<field.low||value>field.high)))continue;
        if(!reset&&field.count){
            bool valid=false;
            for(int j=0;j<field.count;++j)if(options[field.options+j].value==value){valid=true;break;}
            if(!valid)continue;
        }
        // Read explicit overrides only. Base passive and global bonuses are not additions.
        double saved=0;
        const bool added=read_tuning(kit.name,popup.key.c_str(),&saved)&&saved>0;
        const auto draft=pending.find(found->first);
        const bool staged=draft!=pending.end();
        const bool clearing=staged&&(draft->second.reset||draft->second.value==0);
        const bool automatic=popup.key=="extended.armor.effect_slide_boost"&&automaticSlide(kit.name);
        popup.targets.push_back({kit.name,kit.weight,found->second,added,staged,clearing,automatic});
    }
    std::sort(popup.targets.begin(),popup.targets.end(),[](const auto& a,const auto& b){
        return a.weight!=b.weight?a.weight<b.weight:naturalLess(a.name.c_str(),b.name.c_str());
    });
    if(popup.targets.empty()){
        popup.close();
        strcpy(message,"No other armor supports this setting.");
    }
}
static void drawShare(const HfDraw* d,const HfInput* input){
    auto& popup=sharePopup;
    for(unsigned k=0;k<std::min(input->key_count,16u);++k)if(input->keys[k]==VK_ESCAPE){popup.close();return;}
    const float w=std::min(760.f,float(d->width)-48.f),x=(d->width-w)*.5f,y=87;
    const float left=x+20,inner=w-40;
    d->rect(0,0,d->width,990,HF_RGBA(0,0,0,170),0,0);
    d->rect(x,y,x+w,y+798,HF_RGBA(22,22,28,255),ACCENT,2);
    d->clip_push(x+4,y+4,x+w-4,y+794);
    d->text(left,y+28,"Share effect",24,0,HF_FACE_TITLE,PAPER);
    const auto count=std::to_string(popup.chosen.size())+" selected";
    d->text(left+inner-138,y+28,count.c_str(),17,0,0,PAPER);
    d->clip_push(left,y+44,left+inner,y+75);
    d->text(left,y+59,popup.title.c_str(),18,0,0,PAPER);
    d->clip_pop();
    if(input->pressed&HF_MOUSE_LEFT)popup.typing=devHit(input,left,y+82,inner-162,40);
    auto old=popup.query;
    textKeys(input,popup.query,40,popup.typing);
    if(old!=popup.query)popup.first=0;
    auto filterText=popup.query+(popup.typing?"|":"");
    if(filterText.empty())filterText="Filter by armor name or weight";
    namedButton(d,input,left,y+82,inner-162,filterText.c_str(),popup.typing,"share/filter","search");
    if(namedButton(d,input,left+inner-156,y+82,156,popup.addedOnly?"Show all":"Added only",popup.addedOnly,"share/added","utility")){
        popup.addedOnly=!popup.addedOnly;popup.first=0;
    }
    std::vector<const armor_share::Target*> visible;
    for(const auto& target:popup.targets){
        if(popup.addedOnly&&!target.added&&!target.automatic)continue;
        auto text=target.name+" "+armor_share::label(target.weight);
        if(popup.query.empty()||containsQuery(text.c_str(),popup.query.c_str()))visible.push_back(&target);
    }
    const int total=int(visible.size());
    const float half=(inner-8)*.5f;
    if(namedButton(d,input,left,y+132,half,"Select all matches",total?0:-1,"share/all","utility"))
        for(auto t:visible)if(!t->automatic)popup.chosen.insert(t->index);
    if(namedButton(d,input,left+half+8,y+132,half,"Clear selection",popup.chosen.empty()?-1:0,"share/clear","utility"))
        {popup.chosen.clear();popup.reverts.clear();}
    constexpr int capacity=10;
    const int last=std::max(0,total-1)/capacity*capacity;
    popup.first=std::clamp(popup.first+(input->wheel<0?3:input->wheel>0?-3:0),0,last);
    const int end=std::min(total,popup.first+capacity);
    float top=y+182;
    if(!total)d->text(left,top+28,"No matching armor sets.",17,0,0,PAPER);
    for(int i=popup.first;i<end;++i){
        const auto& target=*visible[i];
        if(i==popup.first||visible[i-1]->weight!=target.weight){
            auto label=armor_share::label(target.weight);
            sectionBand(d,std::string("share/class/")+label,label,left,top,inner);
            top+=23;
        }
        const bool chosen=popup.chosen.count(target.index)!=0;
        auto row="share/kit/"+target.name;
        const bool revert=popup.reverts.count(target.index)!=0;
        const char* status=revert?"Reverting":target.automatic?"Auto boost":target.clearing?"Reset staged":target.added?"Added":target.staged?"Pending":"";
        const bool nameClick=namedButton(d,input,left,top,inner-322,target.name.c_str(),target.automatic?-1:chosen,row,"stat label");
        d->text(left+inner-314,top+20,status,15,0,0,(target.added||target.automatic)?HF_RGBA(128,236,176,255):PAPER);
        if(target.automatic){top+=42;continue;}
        if(target.added&&!target.clearing&&!popup.reset&&
           namedButton(d,input,left+inner-202,top,96,revert?"Undo":"Revert",revert,row+"/revert","utility")){
            if(revert)popup.toggle(target.index);
            else{popup.chosen.insert(target.index);popup.reverts.insert(target.index);}
        }
        const bool toggle=namedButton(d,input,left+inner-102,top,102,chosen?"Cancel":popup.reset?"Revert":"Select",chosen,row+"/select","utility");
        if(nameClick||toggle)popup.toggle(target.index);
        top+=42;
    }
    if(namedButton(d,input,left,y+680,104,"Previous",popup.first?0:-1,"share/prev","utility"))
        popup.first=std::max(0,popup.first-capacity);
    const auto range=std::to_string(total?popup.first+1:0)+" - "+std::to_string(end)+" of "+std::to_string(total);
    d->text(left+119,y+701,range.c_str(),16,0,0,PAPER);
    if(namedButton(d,input,left+inner-104,y+680,104,"Next",end<total?0:-1,"share/next","utility"))
        popup.first=std::min(last,popup.first+capacity);
    d->text(left,y+735,popup.key=="extended.armor.effect_slide_boost"?"Auto boost stays on until both slide multipliers are reset.":popup.reset?"Only this setting resets on selected sets. Active Helldiver overrides still take priority.":"Select copies this value. Revert clears only this effect. Stage, then Apply.",15,0,0,PAPER);
    const bool cancel=namedButton(d,input,left,y+748,half,"Cancel all",0,"share/cancel","utility");
    const bool stage=namedButton(d,input,left+half+8,y+748,half,popup.reset?"Stage resets":!popup.reverts.empty()?"Stage changes":"Stage selected",popup.chosen.empty()?-1:2,"share/stage","utility");
    d->clip_pop();
    if(cancel){popup.close();return;}
    if(stage&&!popup.chosen.empty()){
        const auto staged=popup.stage([&](const armor_share::Target& target,double value,bool reset){
            const auto id=target.name+"|"+popup.key;
            auto found=lookup.find(id);
            if(found==lookup.end()||found->second!=target.index)return false;
            pending[id]={target.index,value,reset};
            sessionCapture.record(reset?"tuner_stage_reset":"tuner_stage",id,fields[target.index].label,"staged",
                                  reset?std::nullopt:std::optional<double>(value));
            return true;
        });
        snprintf(message,sizeof message,"Staged for %d armor sets. Choose Apply to save.",staged);
    }
}
