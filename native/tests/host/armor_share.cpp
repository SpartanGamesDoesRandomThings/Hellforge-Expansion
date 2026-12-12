// Replay actual popup selection and staging against the SDK drawing interface.
#include "hellforge_overlay.h"
#include "../../src/armor_share.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <map>
#define ACCENT HF_RGBA(254,0,0,255)
#define PAPER HF_RGBA(241,239,243,255)
constexpr unsigned VK_ESCAPE=27;
struct Field {const char *target,*key,*label;int type,count,options;double low,high;};
struct Choice {double value;};
struct Draft {int index;double value;bool reset;};
static std::vector<Field> fields;
static Choice options[]={{0},{1},{2},{3}};
static std::map<std::string,int> lookup;
static std::map<std::string,Draft> pending;
static char message[192];
static struct Capture {void record(const char*,const std::string&,const char*,const char*,double){}} sessionCapture;
static bool naturalLess(const char* a,const char* b){return strcmp(a,b)<0;}
static bool containsQuery(const char* name,const std::string& query){return strstr(name,query.c_str())!=nullptr;}
static bool devHit(const HfInput*,float,float,float,float){return false;}
static void textKeys(const HfInput*,std::string&,size_t,bool&){}
static std::string click;
static std::set<std::string> seen,headers;
static void sectionBand(const HfDraw*,const std::string&,const char* group,float,float,float){headers.insert(group);}
static bool namedButton(const HfDraw*,const HfInput*,float x,float y,float width,const char*,int active,const std::string& id,const char*){
    assert(x>=0&&x+width<=1320&&y+40<=885);
    if(id.find("share/kit/")==0&&id.find("/select")==std::string::npos)seen.insert(id);
    return active>=0&&click==id;
}
#include "../../src/share_popup.inc"
static void frame(const std::string& id="",bool escape=false){
    HfDraw d{};d.width=1320;d.height=1080;
    d.rect=[](float,float,float,float,HfColour,HfColour,float){};
    d.text=[](float,float,const char*,float,uint32_t,uint32_t,HfColour){return 0.f;};
    d.clip_push=[](float,float,float,float){};
    d.clip_pop=[](){};
    HfInput input{};
    if(escape){input.keys[0]=VK_ESCAPE;input.key_count=1;}
    click=id;
    drawShare(&d,&input);
}
int main(){
    using namespace armor_share;
    const char* key="extended.armor.effect_armor_rating";
    const Field local{"Helldiver","extended.diver.effect_armor_rating","Extra armor",1,4,0,0,3};
    assert(destination(local.key)==key&&destination("extended.armor.weight").empty());
    assert(!transferable(key,0,false)&&!transferable(key,1,true)&&transferable(key,1,false));
    assert(!transferable("extended.armor.passive",17,false)&&!transferable("extended.armor.passive",19,false));
    struct Original {unsigned id;const char* name;};
    constexpr Original original[]={
#include "../../src/kits.inc"
    };
    int counts[3]{};
    for(auto& kit:original){
        auto weight=weightOf(kit.name);
        assert(weight!=Unknown);++counts[weight];
        lookup.emplace(std::string(kit.name)+"|"+key,int(fields.size()));
        fields.push_back({kit.name,key,"Extra armor",1,4,0,0,3});
    }
    assert(counts[0]==33&&counts[1]==53&&counts[2]==30&&lookup.size()==116);
    startShare(local,2,"+1");
    assert(sharePopup.targets.size()==116);
    for(int i=0;i<13;++i)frame("share/next");
    assert(seen.size()==116&&headers.size()==3);
    frame("share/all");assert(sharePopup.chosen.size()==116);
    auto last=sharePopup.targets.back();
    const auto prior=last.name+"|"+key;
    pending[prior]={last.index,3,false};
    frame("share/kit/"+last.name+"/select");
    assert(sharePopup.chosen.size()==115&&pending.size()==1);
    frame("share/stage");
    assert(!sharePopup.open()&&pending.size()==116&&pending.at(prior).value==3);
    for(auto& entry:pending)if(entry.first!=prior)assert(entry.second.value==2);
    pending.clear();
    startShare(fields.front(),1,"0");
    assert(sharePopup.targets.size()==115);
    sharePopup.query="Heavy";frame("share/all");assert(sharePopup.chosen.size()==30);
    frame("share/cancel");assert(!sharePopup.open()&&pending.empty());
    startShare(local,1,"0");frame("share/all");frame("",true);
    assert(!sharePopup.open()&&pending.empty());
    lookup.erase(prior);
    startShare(local,2,"+1");assert(sharePopup.targets.size()==115);
}
