#include <algorithm>
#include <cassert>
#include <cmath>
#include <set>
#include <string>
#include <vector>
#include "hellforge_overlay.h"
static unsigned paneRevision=0;
static bool devClickClaimed=false;
static bool devHit(const HfInput* i,float x,float y,float w,float h){
    return i->x>=x && i->x<x+w && i->y>=y && i->y<y+h;
}
static void scrollbar(const HfDraw*,const HfInput*,int,float,int,int&,int){}
static std::string lastHeading;
static void sectionBand(const HfDraw*,const std::string&,const std::string& label,float,float,float){lastHeading=label;}
#include "../../src/pane.inc"
#include "../../src/section_notes.h"
static void checkSectionNotes(){
    catalog::Catalog catalog;catalog::Object owner,other,record,privateCopy;
    owner.name="Stoker";other.name="Torcher";record.name="Damage record";record.category="damage";privateCopy.name="Private copy";
    catalog::Row row;row.object=&owner;row.component="DamageInfo";row.ref=42;row.offset=8;row.type=1;row.link="same";row.shared=true;
    row.also={"Stoker","Coyote","Coyote"};row.alsoIf={"Coyote","Conditional"};
    auto sibling=row;sibling.object=&other;auto raw=row;raw.object=&record;auto remap=row;remap.object=&privateCopy;remap.ref=43;
    catalog.byLink["same"]={&row,&sibling,&raw,&remap};
    section_notes::Note n;section_notes::collect(n,row,catalog,"Stoker");
    assert(n.shared.size()==2&&n.shared.count("Torcher")&&n.shared.count("Coyote"));
    assert(section_notes::conditionalOnly(n)==std::set<std::string>{"Conditional"});
    n.purpose=section_notes::purpose("Burning",false);
    auto full=section_notes::detail(n);assert(full.find("Torcher")!=std::string::npos&&full.find("Conditional")!=std::string::npos&&full.find("Private copy")==std::string::npos);
    section_notes::Note many;many.shared={"Alpha","Beta","Gamma","Delta","Epsilon"};
    auto compact=section_notes::compact(many,[](const std::string& s){return s.size()<=34;});
    assert(compact.find("+")!=std::string::npos&&compact.size()<=34);
    assert(section_notes::purpose("Underbarrel / Status effects",true).find("numbered slots")!=std::string::npos);
    assert(section_notes::purpose("Unknown section",false).empty());
    section_notes::Note unknown;unknown.unmappedShared=true;assert(section_notes::detail(unknown).find("not mapped")!=std::string::npos);
}
int main(){
    checkSectionNotes();
    HfInput pointer{};int anchor=0;
    int visits=0;
    auto render=[&](){return paneEntries(nullptr,&pointer,1.f/60,0,"primary",36,anchor,10,200,[&](int i)->std::string{++visits;return i<3?"Rifles":"Other";});};
    auto lines=render();assert(lines.front().header && lines.front().y==294 && lines[1].y==316);
    render();assert(visits==36);
    pointer.x=12;pointer.y=299;pointer.pressed=HF_MOUSE_LEFT;
    paneHeading(nullptr,&pointer,"primary",lines[0],10,200);
    lines=render();assert(lines[1].header && lines[1].group=="Other");
    pointer.pressed=0;pointer.wheel=-1;render();assert(paneStates[0].position>0 && paneStates[0].position<paneStates[0].target);
    pointer.wheel=0;for(int frame=0;frame<60;++frame)render();assert(paneStates[0].position==paneStates[0].target);
    int tunerAnchor=0;
    closedGroups.insert("tuners/Handling");
    auto tuners=[&](bool jump=false){return paneEntries(nullptr,&pointer,1.f/60,2,"tuners",20,tunerAnchor,500,300,[](int i)->std::string{return i<4?"Handling":i<18?"Factory ammunition":"Programmable ammunition";},true,jump);};
    lines=tuners();assert(lines.front().index==0&&lines.front().header&&lines.front().y==294);
    assert(lines[1].index==0&&!lines[1].header&&lines[1].y==316);
    assert(paneStates[2].lines.size()==23&&paneCurrentIndex(paneStates[2])==0);
    assert(std::count_if(paneStates[2].lines.begin(),paneStates[2].lines.end(),[](const PaneEntry& e){return e.header;})==3);
    assert(std::count_if(paneStates[2].lines.begin(),paneStates[2].lines.end(),[](const PaneEntry& e){return !e.header;})==20);
    auto previousClosed=closedGroups;auto previousRevision=paneRevision;
    devClickClaimed=false;pointer.x=510;pointer.y=300;pointer.pressed=HF_MOUSE_LEFT;
    paneHeading(nullptr,&pointer,"tuners",lines.front(),500,300,false);
    assert(lastHeading=="Handling"&&closedGroups==previousClosed&&paneRevision==previousRevision&&!devClickClaimed);
    pointer.pressed=0;
    assert(tuners().size()==lines.size());
    tunerAnchor=18;tuners(true);
    for(int frame=0;frame<60;++frame)tuners();
    assert(paneCurrentIndex(paneStates[2])==18&&paneStates[2].position==18*44+2*22);
    lines=tuners();assert(lines.front().header&&lines.front().group=="Programmable ammunition"&&lines.front().y==294);
    pointer.x=12;pointer.y=310;pointer.wheel=1;tuners();
    assert(paneStates[2].position==18*44+2*22); // stats/items wheel never moves tuners
    pointer.x=510;tuners();assert(paneStates[2].position<18*44+2*22);
    pointer.wheel=0;tuners(true); // repeat click on the same section
    for(int frame=0;frame<60;++frame)tuners();
    assert(paneCurrentIndex(paneStates[2])==18);
    tunerAnchor=0;tuners(true);for(int frame=0;frame<60;++frame)tuners();
    assert(paneCurrentIndex(paneStates[2])==0);
    // Sticky bands follow the scroll, get pushed out by the next band and reverse.
    auto atPosition=[&](float position){paneStates[2].position=paneStates[2].target=position;return tuners();};
    const float second=4*44+22,third=18*44+2*22;
    lines=atPosition(80);assert(lines.front().sticky&&lines.front().group=="Handling"&&lines.front().y==294);
    assert(std::count_if(lines.begin(),lines.end(),[](const PaneEntry& e){return e.header&&e.group=="Handling";})==1);
    lines=atPosition(second-10);assert(lines.front().sticky&&lines.front().y==284);
    auto next=std::find_if(lines.begin(),lines.end(),[](const PaneEntry& e){return e.header&&e.group=="Factory ammunition";});
    assert(next!=lines.end()&&next->y==304&&!next->sticky);
    lines=atPosition(second);assert(lines.front().sticky&&lines.front().group=="Factory ammunition"&&lines.front().y==294);
    lines=atPosition(second+150);assert(lines.front().sticky&&lines.front().group=="Factory ammunition"&&lines.front().y==294);
    lines=atPosition(third-5);assert(lines.front().sticky&&lines.front().y==279);
    lines=atPosition(third);assert(lines.front().sticky&&lines.front().group=="Programmable ammunition"&&lines.front().y==294);
    lines=atPosition(second-10);assert(lines.front().sticky&&lines.front().group=="Handling"&&lines.front().y==284);
    lines=atPosition(0);assert(lines.front().sticky&&lines.front().y==294);
    auto itemLines=render();assert(itemLines.front().sticky&&itemLines.front().group=="Other");
    // The middle column still supports the same collapsible groups as items.
    int statAnchor=0;pointer.x=300;pointer.y=300;pointer.pressed=HF_MOUSE_LEFT;devClickClaimed=false;
    auto stats=[&](){return paneEntries(nullptr,&pointer,1.f/60,1,"stats",4,statAnchor,300,150,[](int i)->std::string{return i<2?"Damage":"Ammo";});};
    lines=stats();assert(lines.front().header&&lines.front().sticky&&lines[1].index==0&&!lines[1].header);
    paneHeading(nullptr,&pointer,"stats",lines.front(),300,150);
    assert(lastHeading=="+  Damage"&&closedGroups.count("stats/Damage")&&devClickClaimed);
    pointer.pressed=0;lines=stats();assert(lines[1].header&&lines[1].group=="Ammo");
    // Both navigation panes pin independently and can collapse/reopen a pinned group.
    for(int col=0;col<2;++col){
        paneStates[col]={};int selected=0;const std::string scope="sticky-nav/"+std::to_string(col);
        auto nav=[&](){return paneEntries(nullptr,&pointer,1.f/60,col,scope,48,selected,10,200,[](int i)->std::string{return i<16?"First":i<32?"Second":"Third";});};
        nav();auto& state=paneStates[col];const float boundary=16*44+22;
        state.position=state.target=100;lines=nav();assert(lines.front().sticky&&lines.front().group=="First"&&paneContentTop(lines)==314);
        assert(std::none_of(lines.begin(),lines.end(),[](const PaneEntry& e){return !e.header&&e.y+40<=314;}));
        state.position=state.target=boundary-10;lines=nav();assert(lines.front().y==284&&paneContentTop(lines)==304);
        state.position=state.target=boundary+100;lines=nav();assert(lines.front().group=="Second"&&lines.front().y==294);
        const auto otherPosition=paneStates[1-col].position;
        pointer.x=12;pointer.y=300;pointer.pressed=HF_MOUSE_LEFT;devClickClaimed=false;
        paneHeading(nullptr,&pointer,scope,lines.front(),10,200,true,&state);
        assert(closedGroups.count(scope+"/Second")&&state.position==boundary&&state.target==boundary);
        pointer.pressed=0;lines=nav();assert(lines.front().sticky&&lines.front().group=="Second");
        assert(std::none_of(lines.begin(),lines.end(),[](const PaneEntry& e){return !e.header&&e.group=="Second";}));
        pointer.pressed=HF_MOUSE_LEFT;devClickClaimed=false;
        paneHeading(nullptr,&pointer,scope,lines.front(),10,200,true,&state);
        pointer.pressed=0;lines=nav();assert(!closedGroups.count(scope+"/Second")&&lines.front().group=="Second");
        assert(std::any_of(lines.begin(),lines.end(),[](const PaneEntry& e){return !e.header&&e.group=="Second";}));
        assert(paneStates[1-col].position==otherPosition);
        state.position=state.target=boundary-10;lines=nav();assert(lines.front().group=="First"&&lines.front().y==284);
    }
    // Section scroll-follow reveals the whole active button in either direction,
    // expands its group if needed, and leaves manual browsing alone between changes.
    paneStates[1]={};int followAnchor=0;pointer={};
    auto follow=[&](int reveal=-1){return paneEntries(nullptr,&pointer,1.f/60,1,"follow",48,followAnchor,300,150,
        [](int i)->std::string{return i<16?"First":i<32?"Second":"Third";},false,false,reveal);};
    auto settleFollow=[&](){for(int i=0;i<90;++i)follow();};
    auto fullyVisible=[&](int index){auto rows=follow();return std::any_of(rows.begin(),rows.end(),[&](const PaneEntry& e){
        return !e.header&&e.index==index&&e.y>=paneContentTop(rows)&&e.y+40<=818;});};
    follow(0);assert(fullyVisible(0));
    auto& followState=paneStates[1];const float startTarget=followState.target;
    follow(2);assert(followState.target==startTarget);
    closedGroups.insert("follow/Third");++paneRevision;
    follow(47);assert(!closedGroups.count("follow/Third")&&followState.target>startTarget);
    settleFollow();assert(fullyVisible(47));
    const float endTarget=followState.target;
    pointer.x=310;pointer.y=400;pointer.wheel=1;follow();pointer.wheel=0;
    assert(followState.target<endTarget);const float manualTarget=followState.target;
    settleFollow();assert(followState.target==manualTarget);
    follow(0);settleFollow();assert(fullyVisible(0)&&followState.target==0);
    assert(paneStates[2].position==0); // sidebar tracking does not move tuners
    // A named group must not keep its title over ungrouped navigation rows.
    paneStates[1]={};int mixedAnchor=0;
    auto mixed=[&](){return paneEntries(nullptr,&pointer,1.f/60,1,"mixed",48,mixedAnchor,10,200,[](int i)->std::string{return i<16?"Named":i<32?"":"Next";});};
    mixed();paneStates[1].position=paneStates[1].target=16*44+22-10;
    lines=mixed();assert(lines.front().sticky&&lines.front().y==284);
    paneStates[1].position=paneStates[1].target=16*44+22;lines=mixed();assert(!lines.front().sticky&&paneContentTop(lines)==294);
}
