// Replay the three panes from production faction definitions, including a saved
// order with an individual first. The palette and text metrics are illustrative.
#include "../../src/list_layout.inc"
#include "../../src/detail_help.inc"
#include "../../src/faction_pages.h"
struct PreviewField {
    const char *label="",*section="",*target="",*component="",*key="",*timing="",*help="";
    unsigned offset=0,type=0;
    double low=0,high=0,base=0;
};
struct PreviewPage {const char* name;int first,count,category;};
static bool factionPreview=false;
static int editorPreview(const HfDraw* d,const HfInput* input,float dt){
    std::vector<PreviewField> fields(1);
    std::vector<PreviewPage> pages={{"Alpha Commander",0,1,0},{"Bile Spewer",0,1,0},{"Bile Titan",0,1,0}};
    std::vector<const char*> cats={"Terminids","Automatons","Illuminate"};
    std::deque<std::string> notes;
    faction_batch::append(fields,pages,cats,[&](std::string s){notes.push_back(s);return notes.back().c_str();},5);
    check(pages.size()==6,"Missing faction pages");
    for(int n=0;n<3;++n){
        std::vector<int> order={0,1,2,3+n};
        faction_batch::pinFirst(fields,pages,order.begin(),order.end());
        check(order[0]==3+n&&order[1]==0&&pages[3+n].count==7,"Faction ordering or tuner count");
    }
    const float available=d->width-108,side=available*.27f,mid=24+side+16,mw=available*.22f;
    const float right=mid+mw+16,rw=available-side-mw;
    devCornerTrim(d,"preview","F7",{12,30,d->width-24,970},HF_RGBA(14,13,13,250),ACCENT,devOuterFrameBorder,devOuterFrameLeg);
    d->text(24,62,"HELLFORGE EXPANSION",24,1,0,PAPER);
    d->text(24,157,"Enemies",20,1,0,ACCENT);
    d->text(24,208,"Terminids",19,1,0,PAPER);
    d->text(24,265,"Search items",18,0,0,PAPER);
    d->text(mid,265,"Stat sections",21,1,0,PAPER);
    d->text(right,265,"Find a stat in All Terminids",18,0,0,PAPER);
    std::vector<std::string> sections;
    const auto page=pages[3];
    for(int i=0;i<page.count;++i){
        const auto& field=fields[page.first+i];
        check(field.low==0&&field.base==1&&field.high==10&&*field.help,"Invalid multiplier");
        if(sections.empty()||sections.back()!=field.section)sections.emplace_back(field.section);
    }
    check(sections.size()==3,"Missing stat section");
    for(int column=0;column<3;++column){
        float x=column==0?24:column==1?mid:right,w=column==0?side:column==1?mw:rw;
        const int count=column==0?4:column==1?int(sections.size()):page.count;
        auto group=[&](int i)->std::string{
            if(column==0)return "Terminids";
            if(column==1)return sections[i];
            return fields[page.first+i].section;
        };
        int first=0,rows=0;
        auto lines=paneEntries(d,input,dt,column,"preview/"+std::to_string(column),count,first,x,w,group,column==2);
        for(const auto& line:lines){
            if(line.header){sectionBand(d,"preview/heading",line.group,x,line.y,w);continue;}
            const int i=line.index;float y=line.y;
            check(y>=294&&y+40<=818,"Tuner outside list");++rows;
            if(column<2){
                if(i==0)devDrawColumnSelection(d,{x,y,w,40},HF_RGBA(32,32,39,1),ACCENT,0);
                d->text(x+10,y+20,column==0?pages[i==0?3:i-1].name:sections[i].c_str(),17,0,0,PAPER);
            }else{
                auto layout=tunerLayout(x,w,true,0);
                auto label=fields[page.first+i].label;
                check(x+12+d->text_width(label,17,0)<layout.valueEnd-54,"Label overlaps value");
                d->text(x+10,y+20,label,17,0,0,PAPER);
                d->text(layout.valueEnd-8,y+20,"1x",17,0,2,PAPER);
                d->rect(x+10,y+36,x+layout.labelWidth-10,y+39,PAPER,0,0);
                const char* buttons[]={"<<","<",">",">>","Reset"};
                for(int j=0;j<5;++j){
                    float a=j==4?layout.resetX:layout.valueEnd+j*layout.stepPitch;
                    float b=j==4?layout.resetWidth:layout.stepButtonWidth;
                    d->rect(a,y,a+b,y+40,DARK,HF_RGBA(53,51,61,255),1);
                    d->text(a+b/2,y+20,buttons[j],15,0,1,PAPER);
                }
            }
        }
        check(rows==count,"Not all batch controls visible");
    }
    d->text(24,878,"Spawning",18,1,0,ACCENT);
    helpText(d,24,907,d->width-48,fields[page.first].help);
    return 1;
}
