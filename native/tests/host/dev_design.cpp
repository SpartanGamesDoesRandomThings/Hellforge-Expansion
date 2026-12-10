#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include "hellforge_overlay.h"
#define PAPER HF_RGBA(241,239,243,255)
#define ACCENT HF_RGBA(241,106,128,255)
#define DARK HF_RGBA(32,32,39,255)
static wchar_t pref[1024]{};
static void textKeys(const HfInput*,std::string&,size_t,bool&){}
#include "../../src/studio_flow.inc"
#include "../../src/dev_design.inc"
#include "../../src/click_selection.h"
int main(){
 auto dir=std::filesystem::temp_directory_path()/"hfe-design-test";std::filesystem::create_directories(dir);auto p=(dir/"screen.ini").wstring();std::copy(p.begin(),p.end(),pref);
 DevStyle base;auto a=devStyle("header/title1","text",base);assert(a.x==0);assert(devOverrides.empty());
 devMode=true;devBegin();devRegister("header/title1","text","HELLFORGE",{10,10,120,23},base);devSelected="header/title1";devCheckpoint();auto s=devCurrent();s->x=1300;s->label="H E L L F O R G E";s->text=HF_RGBA(16,30,255,90);s->radius=13;devClamp(*s);assert(s->x==1300);auto b=devBox({10,10,120,23},*s);assert(b.x==1310);assert(devStyle("header/title2","text",base).x==0);
 devHistory(false);assert(devOverrides.empty());devHistory(true);assert(devOverrides.at("header/title1").x==1300);
 devTypes["button"].fill=HF_RGBA(50,60,70,80);assert(devStyle("new","button").fill==devTypes["button"].fill);
 devLogoVisible=true;devMerge=false;devYesNo=false;devSave();assert(std::filesystem::exists(devPath()));devOverrides.clear();devTypes.clear();devLogoVisible=false;devMerge=true;devYesNo=true;devLoad();assert(devLogoVisible&&!devMerge&&!devYesNo);assert(devOverrides.at("header/title1").label=="H E L L F O R G E");assert(devOverrides.at("header/title1").text==HF_RGBA(16,30,255,90));assert(devOverrides.at("header/title1").radius==13);assert(devTypes.count("button"));
 // The legacy Controls divider uses the same saved shape on every Settings destination.
 struct DrawRect {float x,y,r,b;HfColour fill,stroke;float thickness;};
 static std::vector<DrawRect> draws;
 HfDraw draw{};draw.rect=[](float x,float y,float r,float b,HfColour fill,HfColour stroke,float thickness){draws.push_back({x,y,r,b,fill,stroke,thickness});};
 const std::string dividerId="custom/shape/2";
 DevStyle divider;divider.x=181;divider.y=67.25f;divider.w=-151.25f;divider.h=724;
 divider.fill=HF_RGBA(254,0,0,255);divider.border=1;
 devOverrides[dividerId]=divider;
 auto checkDivider=[&](int page,bool shown){
     designPage=page;devBegin();draws.clear();devDecorations(&draw);
     if(!shown){assert(draws.empty()&&devNodes.empty());return;}
     assert(draws.size()==4&&devNodes.size()==1&&devNodes[0].id==dividerId);
     const auto& core=draws.back();
     assert(core.x==241&&core.y==142.25f&&core.r==243&&core.b==890.25f&&core.fill==divider.fill);
 };
 for(const auto& destination:settings_navigation::destinations)checkDivider(destination.id,true);
 for(int page:{0,1,7,8,9,12,settings_navigation::WeaponProfile})checkDivider(page,false);
 // Explicitly page-scoped custom decorations must not become shared.
 devOverrides["custom/shape/3/page-2"]=divider;
 checkDivider(11,true);checkDivider(0,false);
 designPage=2;devBegin();draws.clear();devDecorations(&draw);
 assert(draws.size()==8&&devNodes.size()==2);
 devOverrides.erase("custom/shape/3/page-2");
 // Hiding the existing Studio node still suppresses its paint across Settings.
 devOverrides[dividerId].hidden=1;
 designPage=13;devBegin();draws.clear();devDecorations(&draw);
 assert(draws.empty()&&devNodes.size()==1&&devNodes[0].id==dividerId);
 devOverrides.erase(dividerId);designPage=0;draws.clear();
 // The menu frame keeps its fill, has eight short strips, and never draws a continuous outline.
 devBegin();devCornerTrim(&draw,"test/frame","Frame",{12,30,200,100},DARK,ACCENT,1,28);
 assert(draws.size()==33&&draws[0].fill==DARK&&draws[0].stroke==0&&draws[0].thickness==0);
 assert(draws[0].x==12&&draws[0].y==30&&draws[0].r==212&&draws[0].b==130);
 const float expected[8][4]={{12,30,37,31},{12,31,13,55},{187,30,212,31},{211,31,212,55},{12,129,37,130},{12,105,13,129},{187,129,212,130},{211,105,212,129}};
 for(size_t i=0;i<8;++i){const auto& q=draws[4*(i+1)];assert(q.x==expected[i][0]&&q.y==expected[i][1]&&q.r==expected[i][2]&&q.b==expected[i][3]);assert(q.fill==ACCENT&&q.stroke==0&&q.thickness==0);}
 assert(devNodes.size()==1&&devNodes[0].id=="test/frame"&&devNodes[0].kind=="trim");
 auto& frameStyle=devOverrides["test/frame"];frameStyle=devNodes[0].base;frameStyle.hidden=1;
 draws.clear();devCornerTrim(&draw,"test/frame","Frame",{12,30,200,100},DARK,ACCENT,1,28);assert(draws.empty());
 devOverrides.erase("test/frame");draws.clear();devCornerTrim(&draw,"test/small","Small frame",{0,0,8,8},0,ACCENT,24,28);
 assert(draws.size()==32);for(const auto& q:draws)assert(q.x>=0&&q.y>=0&&q.r<=8&&q.b<=8&&q.r>q.x&&q.b>q.y);
 // The outer menu retains four corners; the inner frame uses two continuous rails.
 draws.clear();devCornerTrim(&draw,"test/outer","Outer frame",{12,30,200,200},DARK,ACCENT,devOuterFrameBorder,devOuterFrameLeg);
 assert(draws.size()==33&&draws[0].fill==DARK&&draws[0].stroke==0);
 const float outer[8][4]={{12,30,58,33},{12,33,15,76},{166,30,212,33},{209,33,212,76},{12,227,58,230},{12,184,15,227},{166,227,212,230},{209,184,212,227}};
 for(size_t i=0;i<8;++i){const auto& q=draws[4*(i+1)];assert(q.x==outer[i][0]&&q.y==outer[i][1]&&q.r==outer[i][2]&&q.b==outer[i][3]&&q.fill==ACCENT);}
 devBegin();draws.clear();devHorizontalTrim(&draw,"panel/outline","Content frame",{12,30,200,200},0,ACCENT,1.5f,20);
 assert(draws.size()==24&&devNodes.size()==1&&devNodes[0].id=="panel/outline");
 const float inner[6][4]={{12,30,212,31.5f},{12,31.5f,13.5f,50},{210.5f,31.5f,212,50},{12,228.5f,212,230},{12,210,13.5f,228.5f},{210.5f,210,212,228.5f}};
 for(size_t i=0;i<6;++i){const auto& q=draws[18+i];assert(q.x==inner[i][0]&&q.y==inner[i][1]&&q.r==inner[i][2]&&q.b==inner[i][3]&&q.fill==ACCENT);}
 for(size_t layer=0;layer<4;++layer){
     const size_t first=layer*6;
     for(size_t i=first;i<first+6;++i){
         const auto& q=draws[i];assert(q.x>=12&&q.y>=30&&q.r<=212&&q.b<=230&&q.r>q.x&&q.b>q.y);
         for(size_t j=i+1;j<first+6;++j){const auto& p=draws[j];assert(q.r<=p.x||p.r<=q.x||q.b<=p.y||p.b<=q.y);}
     }
 }
 auto& innerStyle=devOverrides["panel/outline"];innerStyle=devNodes[0].base;innerStyle.outline=HF_RGBA(254,0,0,255);innerStyle.h=4;
 const unsigned glacier=HF_RGBA(42,181,255,255);
 draws.clear();devHorizontalTrim(&draw,"panel/outline","Content frame",{12,30,200,200},0,glacier,1.5f,20);
 assert(draws.size()==24&&draws[18].fill==glacier&&draws[21].b==234);
 innerStyle.outline=HF_RGBA(1,2,3,255);draws.clear();devHorizontalTrim(&draw,"panel/outline","Content frame",{12,30,200,200},0,glacier,1.5f,20);
 assert(draws[18].fill==innerStyle.outline);
 innerStyle.hidden=1;draws.clear();devHorizontalTrim(&draw,"panel/outline","Content frame",{12,30,200,200},0,glacier,1.5f,20);assert(draws.empty());
 devOverrides.erase("panel/outline");draws.clear();devHorizontalTrim(&draw,"test/small-inner","Small inner frame",{0,0,8,8},0,ACCENT,24,20);
 assert(!draws.empty());for(const auto& q:draws)assert(q.x>=0&&q.y>=0&&q.r<=8&&q.b<=8&&q.r>q.x&&q.b>q.y);
 // Column selection keeps status fill but never draws an outline; only a glowing edge.
 draws.clear();const unsigned stagedFill=HF_RGBA(176,137,16,220);
 const DevBox hit{20,40,120,40};
 const auto recessed=devDrawColumnSelection(&draw,hit,stagedFill,ACCENT,0);
 assert(recessed.x==22&&recessed.y==42&&recessed.w==116&&recessed.h==38);
 assert(hit.x==20&&hit.y==40&&hit.w==120&&hit.h==40);
 assert(draws.size()==5&&draws[0].fill==stagedFill&&draws[0].thickness==0&&draws[0].stroke==0);
 assert(draws[0].x==22&&draws[0].y==42&&draws[0].r==138&&draws[0].b==80);
 for(size_t i=1;i<4;++i){assert(draws[i].stroke==0&&(draws[i].fill&0xffffffu)==(ACCENT&0xffffffu));assert((draws[i].fill>>24)<(draws[i+1].fill>>24));assert(draws[i].x>=22&&draws[i].r<=138&&draws[i].y>=42&&draws[i].b<=80);}
 assert(draws[4].fill==ACCENT&&draws[4].stroke==0&&draws[4].x==22&&draws[4].r==25&&draws[4].y==44&&draws[4].b==78);
 // Search fields retain their full opaque box and typing geometry.
 draws.clear();const auto searchFace=devDrawColumnSelection(&draw,hit,devSearchFill,ACCENT,0,false);
 assert(searchFace.x==hit.x&&searchFace.y==hit.y&&searchFace.w==hit.w&&searchFace.h==hit.h);
 assert(draws.size()==5&&draws[0].fill==HF_RGBA(0,0,0,255)&&draws[0].x==20&&draws[0].r==140);
 draws.clear();const auto smallFace=devDrawColumnSelection(&draw,{0,0,2,2},0,ACCENT,0);
 assert(smallFace.w>0&&smallFace.h>0&&draws.size()==5);
 for(const auto& q:draws)assert(q.x>=0&&q.y>=0&&q.r<=2&&q.b<=2&&q.r>q.x&&q.b>q.y);
 // Binary buttons keep neutral fills and show only the actual selection in the theme color.
 DevStyle binary;binary.fill=HF_RGBA(32,32,39,254);
 const unsigned alternateAccent=HF_RGBA(45,180,240,255);
 draws.clear();float inactiveY=devDrawBinaryButton(&draw,{20,40,84,40},binary,alternateAccent,false,true,false,false);
 assert(draws.size()==2&&draws[0].fill==HF_RGBA(32,32,39,1)&&draws[0].x==20&&draws[0].y==40);
 assert(draws[1].fill==HF_RGBA(87,85,94,255)&&draws[1].x==25&&draws[1].r==99&&draws[1].y==74&&draws[1].b==77);
 draws.clear();float activeY=devDrawBinaryButton(&draw,{20,40,84,40},binary,alternateAccent,true,true,false,false);
 assert(draws.size()==5); // Translucent face, three soft halos and crisp rail; no opaque backing.
 assert(draws[0].x==22&&draws[0].y==42&&draws[0].r==102&&draws[0].b==80&&draws[0].fill==HF_RGBA(24,24,29,1));
 assert(draws.back().fill==alternateAccent&&draws.back().x==27&&draws.back().r==97&&activeY>inactiveY);
 for(size_t i=1;i<4;++i)assert((draws[i].fill>>24)<(draws[i+1].fill>>24));
 draws.clear();devDrawBinaryButton(&draw,{0,0,84,40},binary,alternateAccent,false,true,true,true);
 assert(draws.size()==2&&draws[0].stroke==HF_RGBA(171,168,178,255)&&draws[1].fill!=alternateAccent);
 draws.clear();devDrawBinaryButton(&draw,{0,0,2,2},binary,alternateAccent,true,false,true,true);
 assert(draws.size()==2&&draws[0].fill==((binary.disabledFill&0x00ffffffu)|0x01000000u)&&draws[1].fill==HF_RGBA(53,51,59,255));
 for(const auto& q:draws)assert(q.x>=0&&q.y>=0&&q.r<=2&&q.b<=2&&q.r>q.x&&q.b>q.y);
 // Transparent saved styles must not be replaced by an opaque neutral face.
 binary.fill=0;draws.clear();devDrawBinaryButton(&draw,{0,0,84,40},binary,alternateAccent,false,true,false,false);
 assert(draws.size()==2&&draws[0].fill==HF_RGBA(0,0,0,1));
 assert(devSearchFill==HF_RGBA(0,0,0,255));
 for(const char* label:{"Yes","No","On","Off","YES","NO","ON","OFF"})assert(devBinaryLabel(label));
 assert(!devBinaryLabel("When empty"));
 // Fine/coarse directional labels retain the existing signed step ordering.
 assert(std::string(devTunerLabel(-10))=="<<");
 assert(std::string(devTunerLabel(-1))=="<");
 assert(std::string(devTunerLabel(1))==">");
 assert(std::string(devTunerLabel(10))==">>");
 // Repeated adjustments use the existing recessed face only during the press.
 for(const char* label:{"<",">","<<",">>","-","+","More","Less","Previous","Next","More items","Previous items","Reset","Cycle","Preview","Interface scale   100%"})
     assert(momentaryControl("button",label)&&momentaryControl("utility",label));
 assert(momentaryControl("step button","custom")&&momentaryControl("reset button","custom"));
 assert(!momentaryControl("yes/no","Yes")&&!momentaryControl("navigation","Next")&&!momentaryControl("search","More")&&!momentaryControl("button","Gameplay"));
 ClickSelection selection;
 selection.begin(true,false,true);selection.choose("row/a",false,true);
 assert(selection.pressed("row/a",true)&&!selection.pressed("row/a",false)&&!selection.pressed("row/b",true)&&!selection.highlighted("row/a"));
 selection.begin(false,false,true);assert(selection.pressed("row/a",true));
 selection.begin(false,false,false);assert(!selection.pressed("row/a",true)&&!selection.highlighted("row/a"));
 selection.begin(true,false,true);selection.choose("row/a",false,true);assert(selection.pressed("row/a",true));
 selection.begin(true,false,true);selection.choose("row/b",false,true);assert(!selection.pressed("row/a",true)&&selection.pressed("row/b",true));
 selection.begin(false,true,true);assert(!selection.pressed("row/b",true));
 // Keyboard activation has a one-frame press and leaves the real focus state independent.
 selection.begin(false,false,false);selection.choose("keyboard",false,true);assert(selection.pressed("keyboard",true));
 selection.begin(false,false,false);assert(!selection.pressed("keyboard",true));
 selection.choose("item");selection.begin(false,false,false);assert(selection.highlighted("item"));
 selection.begin(true,false,true);selection.choose("section",true);assert(!selection.highlighted("section"));
 auto id1=devId("Reset"),id2=devId("Reset");assert(id1!=id2);devBegin();assert(devId("Reset")==id1);
 devBegin();std::vector<std::string> order={"weapons","stratagems","equipment"};
 flowSlot("tabs",order[0],order,{0,0,8,8});flowSlot("tabs",order[2],order,{20,0,8,8});
 HfInput pointer{};pointer.x=2;pointer.y=2;pointer.down=pointer.pressed=HF_MOUSE_LEFT;flowGesture(&pointer,false);
 pointer.x=23;pointer.down=pointer.pressed=0;flowGesture(&pointer,false);
 assert(flowList("tabs",order)==std::vector<std::string>({"stratagems","equipment","weapons"}));
 devHistory(false);assert(flowList("tabs",order)==order);devHistory(true);
 auto serialized=devSerialize();devSave();flowOrders.clear();devLoad();assert(devSerialize()==serialized);
 for(const char* broken:{"HFE_DESIGN_4 1 0 0 9\nO \"tabs\" \"first\"\nI \"bad\" 10", "HFE_DESIGN_4 1 0 0 9\nO \"missing key\"" }){
     std::istringstream input(broken);readDesign(input);assert(devSerialize()==serialized);
 }
 std::filesystem::remove_all(dir);std::cout<<"Developer design geometry, IDs, history, RGBA and persistence passed.\n";
}
