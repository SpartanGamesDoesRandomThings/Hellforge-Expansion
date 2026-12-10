// Each column scrolls its own sequence of headers and full-height controls.
// All section bands are sticky; fixedHeaders disables collapse for tuners only.
struct PaneEntry {int index;float y;bool header;std::string group;bool sticky=false;};
struct PaneState {float position=0,target=0;int anchor=-1;std::string scope;std::vector<PaneEntry> lines;float height=0;int count=-1;unsigned revision=0;bool fixedHeaders=false;float lastGroupStart=0;};
static PaneState paneStates[3];
static std::set<std::string> closedGroups;
// Reuse the actual section band and its ID; the approaching band pushes it offscreen.
static bool paneStickyHeader(const PaneState& state,PaneEntry& header){
    const auto& lines=state.lines;
    auto next=std::upper_bound(lines.begin(),lines.end(),state.position,
        [](float top,const PaneEntry& line){return top<line.y;});
    auto active=next;
    while(active!=lines.begin()){
        --active;
        if(active->group.empty())return false; // ungrouped entries have no sticky title
        if(active->header){
            header=*active;header.sticky=true;header.y=294;
            auto incoming=std::find_if(next,lines.end(),[](const PaneEntry& line){return line.header||line.group.empty();});
            if(incoming!=lines.end())header.y=std::min(header.y,294+incoming->y-state.position-20);
            return true;
        }
    }
    return false;
}
template<class Group> static std::vector<PaneEntry> paneEntries(const HfDraw* d,const HfInput* in,float dt,int column,
    const std::string& scope,int count,int& anchor,float x,float width,Group group,bool fixedHeaders=false,bool jump=false,int revealIndex=-1){
    auto& state=paneStates[column];
    // Follow the active section only on request; manual navigation remains independent.
    if(!fixedHeaders&&revealIndex>=0&&revealIndex<count){
        const auto name=group(revealIndex);
        if(!name.empty()&&closedGroups.erase(scope+"/"+name))++paneRevision;
    }
    if(state.scope!=scope || state.count!=count || state.revision!=paneRevision || state.fixedHeaders!=fixedHeaders){
        state.lines.clear();state.height=0;state.lastGroupStart=0;state.fixedHeaders=fixedHeaders;std::string previous;bool closed=false;
        for(int i=0;i<count;++i){
            auto name=group(i);
            if(i==0 || name!=previous){
                state.lastGroupStart=state.height;
                if(!name.empty()){state.lines.push_back({i,state.height,true,name});state.height+=22;}
                closed=!fixedHeaders&&!name.empty() && closedGroups.count(scope+"/"+name);
                previous=name;
            }
            if(!closed){state.lines.push_back({i,state.height,false,name});state.height+=44;}
        }
        state.revision=paneRevision;state.count=count;
    }
    const auto& lines=state.lines;
    // A short final section must still be reachable at the top of the tuner pane.
    float height=fixedHeaders?std::max(state.height,state.lastGroupStart+524.f):state.height;
    if(state.scope!=scope||anchor!=state.anchor||jump){
        bool newScope=state.scope!=scope;
        state.scope=scope;state.anchor=anchor;state.target=0;
        for(const auto& line:lines)if(line.index==anchor){state.target=line.y;break;}
        if(newScope||!fixedHeaders)state.position=state.target;
    }
    float maximum=std::max(0.f,height-524);
    if(revealIndex>=0&&revealIndex<count){
        auto row=std::find_if(lines.begin(),lines.end(),[&](const PaneEntry& e){return !e.header&&e.index==revealIndex;});
        if(row!=lines.end()){
            // Reserve space for a pinned header and reveal the entire 40px button.
            const float inset=row->group.empty()?0.f:22.f;
            const float low=row->y+40.f-524.f,high=row->y-inset;
            state.target=std::clamp(state.target,low,high);
        }
    }
    if(in->wheel && devHit(in,x,294,width+13,524))state.target-=in->wheel*71;
    state.target=std::clamp(state.target,0.f,maximum);
    state.position=std::clamp(state.position,0.f,maximum);
    int offset=(int)std::round(state.position),before=offset;
    scrollbar(d,in,11+column,x+width+1,(int)height,offset,524);
    if(offset!=before){state.position=state.target=(float)offset;}
    else state.position+=(state.target-state.position)*(1-std::exp(-18.f*std::clamp(dt,0.f,.2f)));
    if(std::abs(state.target-state.position)<.25f)state.position=state.target;
    std::vector<PaneEntry> visible;
    PaneEntry sticky{};const bool pinned=paneStickyHeader(state,sticky);
    if(pinned)visible.push_back(sticky);
    auto start=std::lower_bound(lines.begin(),lines.end(),state.position-44.f,
        [](const PaneEntry& line,float top){return line.y<top;});
    for(auto it=start;it!=lines.end();++it){
        auto line=*it;
        if(pinned&&line.header&&line.index==sticky.index)continue; // no duplicate natural band
        line.y+=294-state.position;
        if(line.y+(line.header?20:40)<=(pinned?std::max(294.f,sticky.y+20):294.f))continue;
        if(line.y>=818)break;
        visible.push_back(std::move(line));
    }
    return visible;
}
static float paneContentTop(const std::vector<PaneEntry>& lines){
    return !lines.empty()&&lines.front().sticky?std::max(294.f,lines.front().y+20):294.f;
}
// The first row intersecting the top edge defines the active section. Ignore
// headers and the four-pixel gap between controls.
static int paneCurrentIndex(const PaneState& state){
    auto it=std::lower_bound(state.lines.begin(),state.lines.end(),state.position,
        [](const PaneEntry& line,float top){return line.y+(line.header?20.f:40.f)<=top;});
    for(;it!=state.lines.end();++it)if(!it->header)return it->index;
    return -1;
}
static void paneHeading(const HfDraw* d,const HfInput* in,const std::string& scope,const PaneEntry& line,float x,float w,bool collapsible=true,PaneState* state=nullptr){
    auto key=scope+"/"+line.group;
    if(!collapsible){sectionBand(d,key,line.group,x,line.y,w);return;}
    if(in->y>=294&&in->y<818&&devHit(in,x,line.y,w,20)&&(in->pressed&HF_MOUSE_LEFT)&&!devClickClaimed){
        if(!closedGroups.erase(key)){
            closedGroups.insert(key);
            // Collapsing a pinned group deep in its rows must not jump into the next group.
            if(line.sticky&&state){
                auto natural=std::find_if(state->lines.begin(),state->lines.end(),[&](const PaneEntry& e){return e.header&&e.index==line.index;});
                if(natural!=state->lines.end())state->position=state->target=natural->y;
            }
        }
        ++paneRevision;devClickClaimed=true;
    }
    sectionBand(d,key,(closedGroups.count(key)?"+  ":"−  ")+line.group,x,line.y,w);
}
