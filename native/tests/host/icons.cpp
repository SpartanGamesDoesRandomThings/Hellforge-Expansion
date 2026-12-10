// Exercise the real icon selection and draw path without loading a game.
#include "hellforge_overlay.h"
#include "json.h"
#include "catalog.h"
#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstring>
#include <iostream>
#include <map>
#include <vector>

struct HfImage { int tag; };
#include "../../src/vehicle_ui.h"
static std::wstring ownFolder=L".",stockFolder;
struct Page { const char* name; int category; };
static std::vector<Page> pages;
static std::vector<const char*> cats;
static std::map<int,const catalog::Object*> pageObjects;
struct Route { int area; std::string sub,group; };
static Route route{1,"Primary"};
static Route routeOf(int){return route;}
static constexpr HfColour PAPER=HF_RGBA(255,255,255,255),ACCENT=HF_RGBA(180,0,0,255);
#include "../../src/pictures.inc"

static HfImage fake{1};
static unsigned creates=0,draws=0,badges=0;
static bool rejectImage=false;
static std::vector<unsigned char> rgba;
static HfImage* createImage(uint32_t w,uint32_t h,const void* pixels){
    ++creates;
    const auto* p=static_cast<const unsigned char*>(pixels);
    rgba.assign(p,p+size_t(w)*h*4);
    return rejectImage?nullptr:&fake;
}
static void drawImage(HfImage* im,const HfRect* box,const HfRect*,HfColour){
    assert(im==&fake && box->x1>box->x0 && box->y1>box->y0);
    assert(box->x1-box->x0<=32.01f && box->y1-box->y0<=32.01f);
    ++draws;
}
static void drawRect(float,float,float,float,HfColour,HfColour,float){++badges;}
static float drawText(float,float,const char*,float,uint32_t,uint32_t,HfColour){return 0;}
static void clear(){pictures.clear();iconBytes.clear();artRecords.clear();enemyPortraits.clear();ammoHudSilhouettes.clear();creates=draws=badges=0;rejectImage=false;rgba.clear();}
static void resetCounters(){creates=draws=badges=0;}
static void u32(std::string& s,uint32_t v){for(int i=0;i<4;i++)s.push_back(char(v>>(i*8)));}
static std::string oneIcon(int version,int kind,const std::string& name){
    std::string s="HFIC";u32(s,version);u32(s,1);
    s.push_back(char(kind));s.push_back(char(name.size()));s+=name;
    s.append("\x01\x00\x01\x00",4);
    if(version==2){s.push_back(4);s.append("\x12\x34\x56\xff",4);}
    else s.push_back(char(0x80));
    return s;
}
int main(){
    HfDraw d{};d.size=sizeof d;d.image_create=createImage;d.image=drawImage;d.rect=drawRect;d.text=drawText;
    // Multiple packs must retain independent pixel offsets, including old alpha masks.
    parsePictures(oneIcon(1,2,"mask"));
    parsePictures(oneIcon(2,10,"rgba"));
    assert(pictures.size()==2);
    assert(picture(&d,2,"mask",0,0,PAPER));
    assert((rgba==std::vector<unsigned char>{255,255,255,128}));
    assert(picture(&d,10,"rgba",0,0,PAPER));
    assert((rgba==std::vector<unsigned char>{0x12,0x34,0x56,255}));
    assert(creates==2 && draws==2);
    assert(picture(&d,10,"rgba",0,0,PAPER)&&creates==2&&draws==3);
    assert(!picture(&d,10,"missing",0,0,PAPER));
    auto broken=oneIcon(2,10,"truncated");broken.pop_back();
    parsePictures(broken);parsePictures("not an atlas");
    assert(pictures.size()==2);
    // Shipped assets: execute the real loader, not just a second parser.
    clear();cats={"Primary"};pages={{"AR-23 Liberator",0}};
    catalog::Object weapon;weapon.id="weapons/AR-23 Liberator";weapon.name=pages[0].name;
    pageObjects[0]=&weapon;
    drawPageIcon(&d,0,0,0);
    assert(draws==1 && creates==1 && badges==0);
    assert(pictures.count({10,weapon.name}) && artRecords.count(weapon.id));
    // The actual bundled HUD atlas supplies only its 60 archived HUD paths.
    // The 46 derived render-alpha masks and full portraits must not leak in.
    assert(ammoHudSilhouettes.size()==60);
    for(const char* name:{"SG-20 Halt","AR-23P Liberator Penetrator","R-36 Eruptor","P-113 Verdict"}){
        assert(ammoHudSilhouettes.count(name));
        auto& silhouette=pictures.at({11,name});assert(silhouette.ch==1);
        ammo_wheel::Entry entry{{ammo_wheel::Origin::extra,0},7,name,name};
        assert(ammoGameIcon(nullptr,&d,entry,{0,0,32,32},HF_RGBA(254,0,0,255)));
        assert(silhouette.image!=nullptr);
        for(size_t i=0;i<rgba.size();i+=4)assert(rgba[i]==255 && rgba[i+1]==255 && rgba[i+2]==255);
    }
    for(const auto& p:pictures)if(p.first.first==11 && !ammoHudSilhouettes.count(p.first.second)){
        ammo_wheel::Entry entry{{ammo_wheel::Origin::extra,0},7,p.first.second,p.first.second};
        assert(!ammoGameIcon(nullptr,&d,entry,{0,0,32,32},PAPER));
    }
    // ABI size is mandatory for real SDK draw callbacks.
    d.size=offsetof(HfDraw,image);assert(!picture(&d,11,weapon.name,0,0,PAPER));d.size=sizeof d;

    for(const char* faction:{"terminids","automatons","illuminate","super_earth"}){
        assert(pictures.count({7,faction}));
        assert(picture(&d,7,faction,0,0,PAPER));
    }
    assert(!enemyPortraits.empty());
    // A mapped portrait should be selected before a generic faction fallback.
    const auto mapping=*enemyPortraits.begin();
    catalog::Object enemy;enemy.id=mapping.first;enemy.name="fixture without direct sprite";enemy.faction="terminids";
    pages[0].name=enemy.name.c_str();pageObjects[0]=&enemy;
    resetCounters();drawPageIcon(&d,0,0,0);
    assert(draws==1 && creates==1 && badges==0);
    assert(pictures.at({9,mapping.second}).image!=nullptr);
    // Unknown equipment and enemies must still be recognizable without an optional cache.
    catalog::Object unknown;unknown.id="fixture/unknown";unknown.name="fixture unknown";unknown.faction="automatons";
    pages[0].name=unknown.name.c_str();pageObjects[0]=&unknown;
    resetCounters();drawPageIcon(&d,0,0,0);assert(draws==1 && badges==0);
    unknown.faction.clear();
    resetCounters();drawPageIcon(&d,0,0,0);assert(draws==0 && badges==1);
    // An image creation failure must not suppress the equipment badge.
    parsePictures(oneIcon(2,10,unknown.name));rejectImage=true;
    resetCounters();drawPageIcon(&d,0,0,0);assert(creates>=1 && draws==0 && badges==1);
    rejectImage=false;
    resetCounters();drawPageIcon(&d,0,0,0);assert(draws==1 && badges==0);
    std::cout<<"Icon parser, shipped assets, image cache, portrait precedence and fallback drawing passed.\n";
}
