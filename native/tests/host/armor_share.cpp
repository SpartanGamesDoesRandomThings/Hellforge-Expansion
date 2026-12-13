// Replay actual popup selection and staging against the SDK drawing interface.
#include "hellforge_overlay.h"
#include "../../src/armor_share.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <map>
#include <optional>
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
static std::map<std::string,double> saved;
static bool read_tuning(const char* name,const char* key,double* value){
    auto it=saved.find(std::string(name)+"|"+key);
    if(it==saved.end())return false;
    *value=it->second;return true;
}
static char message[192];
static struct Capture {void record(const char*,const std::string&,const char*,const char*,std::optional<double>){}} sessionCapture;
static bool naturalLess(const char* a,const char* b){return strcmp(a,b)<0;}
static bool containsQuery(const char* name,const std::string& query){return strstr(name,query.c_str())!=nullptr;}
static bool devHit(const HfInput*,float,float,float,float){return false;}
static void textKeys(const HfInput*,std::string&,size_t,bool&){}
static int depth;
static std::string click;
static std::set<std::string> seen,headers;
static void sectionBand(const HfDraw*,const std::string&,const char* group,float,float,float){headers.insert(group);}
static bool namedButton(const HfDraw*,const HfInput*,float x,float y,float width,const char*,int active,const std::string& id,const char*){
    assert(depth==1&&x>=284&&x+width<=1036&&y>=91&&y+40<=881);
    if(id.find("share/kit/")==0&&id.find("/select")==std::string::npos&&id.find("/revert")==std::string::npos)seen.insert(id);
    return active>=0&&click==id;
}
#include "../../src/slide_editor.inc"
#include "../../src/share_popup.inc"
static void frame(const std::string& id="",bool escape=false){
    HfDraw d{};d.width=1320;d.height=1080;
    d.rect=[](float,float,float,float,HfColour,HfColour,float){};
    d.text=[](float,float,const char*,float,uint32_t,uint32_t,HfColour){return 0.f;};
    d.clip_push=[](float a,float b,float c,float e){
        if(!depth)assert(a==284&&b==91&&c==1036&&e==881);
        ++depth;
    };
    d.clip_pop=[](){assert(depth>0);--depth;};
    HfInput input{};
    if(escape){input.keys[0]=VK_ESCAPE;input.key_count=1;}
    click=id;
    drawShare(&d,&input);assert(depth==0);
}
int main(){
    using namespace armor_share;
    const char* key="extended.armor.effect_armor_rating";
    const Field local{"Helldiver","extended.diver.effect_armor_rating","Extra armor",1,4,0,0,3};
    assert(destination(local.key).empty()&&destination("extended.armor.weight").empty());
    assert(!transferable(key,0,false)&&transferable(key,1,true)&&transferable(key,1,false));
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
    assert(!sharePopup.open()&&sharePopup.targets.empty()&&pending.empty());
    const Field source=fields.front();
    startShare(source,2,"+1");
    assert(sharePopup.targets.size()==115);
    for(int i=0;i<13;++i)frame("share/next");
    assert(seen.size()==115&&headers.size()==3);
    frame("share/all");assert(sharePopup.chosen.size()==115);
    auto last=sharePopup.targets.back();
    const auto prior=last.name+"|"+key;
    pending[prior]={last.index,3,false};
    frame("share/kit/"+last.name+"/select");
    assert(sharePopup.chosen.size()==114&&pending.size()==1);
    frame("share/stage");
    assert(!sharePopup.open()&&pending.size()==115&&pending.at(prior).value==3);
    for(auto& entry:pending)if(entry.first!=prior)assert(entry.second.value==2);
    pending.clear();
    startShare(fields.front(),1,"0");
    assert(sharePopup.targets.size()==115);
    sharePopup.query="Heavy";frame("share/all");assert(sharePopup.chosen.size()==30);
    frame("share/cancel");assert(!sharePopup.open()&&pending.empty());
    startShare(source,1,"0");frame("share/all");frame("",true);
    assert(!sharePopup.open()&&pending.empty());
    // Original can display an observed package-only passive. Never copy that ID.
    assert(restoreDefault(0,false)&&restoreDefault(2,true)&&!restoreDefault(1,false));
    assert(transferable("extended.armor.passive",17,true));
    startShare(source,0,"Use equipment",restoreDefault(0,false));
    assert(sharePopup.reset&&sharePopup.targets.size()==115);
    frame("share/all");
    auto first=sharePopup.targets.front();
    frame("share/kit/"+first.name+"/select");
    pending[first.name+"|"+key]={first.index,2,false};
    pending["unrelated"]={0,1,false};
    frame("share/stage");
    assert(!sharePopup.open()&&pending.size()==116);
    for(auto& entry:pending){
        if(entry.first=="unrelated"||entry.first==first.name+"|"+key)assert(!entry.second.reset);
        else assert(entry.second.reset&&entry.second.value==0);
    }
    pending.clear();
    startShare(fields.front(),2,"Previously applied",true);
    frame("share/all");frame("share/cancel");assert(pending.empty());
    saved[prior]=2;
    saved[first.name+"|extended.armor.passive"]=38;
    pending[first.name+"|"+key]={first.index,1,false};
    startShare(source,3,"+2");
    seen.clear();frame("share/added");
    assert(seen.size()==1&&seen.count("share/kit/"+last.name));
    frame("share/kit/"+last.name+"/revert");
    frame("share/kit/"+last.name+"/revert");
    assert(sharePopup.chosen.empty()&&pending.size()==1);
    frame("share/kit/"+last.name+"/revert");
    frame("share/added");frame("share/kit/"+first.name+"/select");frame("share/stage");
    assert(pending.size()==2&&pending.at(prior).reset&&pending.at(first.name+"|"+key).value==3);
    pending.clear();
    lookup.erase(prior);
    startShare(source,2,"+1");assert(sharePopup.targets.size()==114);
    const char* base="extended.armor.passive";
    for(int i=0;i<3;++i){
        lookup[std::string(kits[i].name)+"|"+base]=int(fields.size());
        fields.push_back({kits[i].name,base,"Base armor passive",1,4,0,0,41});
    }
    startShare(fields.back(),17,"Integrated Explosives",restoreDefault(0,false));
    assert(sharePopup.targets.size()==2);
    frame("share/all");frame("share/stage");
    assert(pending.size()==2);
    for(int i=0;i<2;++i){
        auto& draft=pending.at(std::string(kits[i].name)+"|"+base);
        assert(draft.reset&&draft.value==0);
    }
    pending.clear();
    const char *kit=kits[1].name, *speed="extended.armor.effect_oxygenator_speed",
        *duration="extended.armor.effect_oxygenator_duration", *boost="extended.armor.effect_slide_boost";
    auto add=[&](const char* name){
        auto id=std::string(kit)+"|"+name;
        lookup[id]=int(fields.size());
        fields.push_back({kit,name,name,1,0,0,0,4});
        return id;
    };
    auto x=add(speed),y=add(duration),z=add(boost);
    saved[z]=1;
    pending[x]={lookup[x],0,true};
    stageSlideCleanup();assert(!pending.count(z));
    saved[x]=2;saved[y]=1.5;
    assert(automaticSlide(kit));
    stageSlideCleanup();assert(!pending.count(z));
    const Field boostSource{"Helldiver","extended.diver.effect_slide_boost","Slide boost",1,0,0,0,4};
    startShare(boostSource,1,"On");assert(!sharePopup.open());
    const Field armorBoost{kits[0].name,boost,"Slide boost",1,0,0,0,4};
    startShare(armorBoost,1,"On");frame("share/all");
    assert(sharePopup.targets.size()==1&&sharePopup.targets.front().automatic&&sharePopup.chosen.empty());
    frame("share/cancel");
    pending[y]={lookup[y],0,true};
    assert(!automaticSlide(kit));
    stageSlideCleanup();assert(pending.at(z).reset);
    assert(!automaticSlide("Helldiver"));
    pending["Helldiver|extended.diver.effect_oxygenator_speed"]={0,20,false};
    assert(automaticSlide("Helldiver")&&!automaticSlide(kit));
}
