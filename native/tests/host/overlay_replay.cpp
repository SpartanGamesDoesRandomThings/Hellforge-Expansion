// Component-level visual replay; no game process or gameplay SDK calls.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include "hellforge_overlay.h"
#define PAPER HF_RGBA(241,239,243,255)
#define DARK HF_RGBA(32,32,39,255)
static int theme=0;
static const HfColour accents[]={HF_RGBA(254,0,0,255),HF_RGBA(42,181,255,255)};
#define ACCENT accents[theme]
static wchar_t pref[1024]{};
static void textKeys(const HfInput*,std::string&,size_t,bool&){}
#include "../../src/studio_flow.inc"
#include "../../src/dev_design.inc"
static unsigned paneRevision=0;
static void scrollbar(const HfDraw*,const HfInput*,int,float,int,int&,int){}
static void sectionBand(const HfDraw* d,const std::string& id,const std::string& name,float x,float y,float w){
    devTrim(d,id+"/trim","Section header",{x,y,w,20},HF_RGBA(76,12,18,248));
    d->clip_push(x,y,x+w,y+20);
    devLabel(d,id+"/name",name.c_str(),x+9,y+10,16,PAPER);
    d->clip_pop();
}
#include "../../src/pane.inc"
static bool coverHud=false;
static int draw(void*,const HfDraw*,const HfInput*,float);
#define HFE_RELEASE_UI
#include "../../src/scale.inc"

static std::ostringstream svg;
static unsigned clips=0,depth=0,rects=0,labels=0,blurCalls=0,dimRects=0;
static std::vector<unsigned> drawnFills;
static float viewportW,viewportH;
static int anchor=0;
static std::vector<PaneEntry> visible;
static void check(bool condition,const char* message){
    if(!condition)throw std::runtime_error(message);
}
static std::string escape(const char* t){
    std::string s;
    for(;*t;++t){switch(*t){case '&':s+="&amp;";break;case '<':s+="&lt;";break;case '>':s+="&gt;";break;default:s+=*t;}}
    return s;
}
static std::string paint(HfColour c){
    std::ostringstream s;s<<"rgb("<<(c&255)<<","<<((c>>8)&255)<<","<<((c>>16)&255)<<")";return s.str();
}
static void finite(float x){check(std::isfinite(x),"nonfinite draw coordinate");}
static void bounds(float x,float y,float x1,float y1){
    finite(x);finite(y);finite(x1);finite(y1);
    check(x1>=x&&y1>=y,"inverted draw bounds");
}
static float widthOf(const char* s,float size,uint32_t){
    // Approximate host font metrics, not a pixel-exact substitute.
    size_t chars=0;for(auto p=(const unsigned char*)s;*p;++p)if((*p&0xc0)!=0x80)++chars;
    return float(chars)*size*.53f;
}
static HfDraw makeHost(float w,float h){
    HfDraw d{};d.size=sizeof d;d.width=w;d.height=h;d.pixels=1;
    d.rect=[](float x,float y,float x1,float y1,HfColour fill,HfColour stroke,float thick){
        bounds(x,y,x1,y1);finite(thick);check(thick>=0,"negative stroke");
        ++rects;drawnFills.push_back(fill);
        if(x==0 && y==0 && x1==viewportW && y1==viewportH && fill==HF_RGBA(0,0,0,82))++dimRects;
        svg<<"<rect x='"<<x<<"' y='"<<y<<"' width='"<<x1-x<<"' height='"<<y1-y
           <<"' fill='"<<paint(fill)<<"' fill-opacity='"<<(fill>>24)/255.f<<"' stroke='"<<paint(stroke)
           <<"' stroke-opacity='"<<(stroke>>24)/255.f<<"' stroke-width='"<<thick<<"'/>\n";
    };
    d.text_width=widthOf;
    d.text=[](float x,float y,const char* t,float size,uint32_t face,uint32_t align,HfColour c){
        finite(x);finite(y);finite(size);check(size>0&&align<=2,"invalid text");
        ++labels;
        svg<<"<text x='"<<x<<"' y='"<<y<<"' dominant-baseline='central' font-family='sans-serif' font-size='"<<size
           <<"' font-weight='"<<(face?"bold":"normal")<<"' text-anchor='"<<(align==1?"middle":align==2?"end":"start")
           <<"' fill='"<<paint(c)<<"' fill-opacity='"<<(c>>24)/255.f<<"'>"<<escape(t)<<"</text>\n";
        return widthOf(t,size,face);
    };
    d.clip_push=[](float x,float y,float x1,float y1){
        bounds(x,y,x1,y1);++depth;++clips;
        svg<<"<defs><clipPath id='c"<<clips<<"'><rect x='"<<x<<"' y='"<<y<<"' width='"<<x1-x<<"' height='"<<y1-y
           <<"'/></clipPath></defs><g clip-path='url(#c"<<clips<<")'>\n";
    };
    d.clip_pop=[](){check(depth>0,"clip stack underflow");--depth;svg<<"</g>\n";};
    d.backdrop=[](float,float,float){check(false,"frozen backdrop used during live replay");};
    d.backdrop_live=[](float dim,float desat,float blur){
        check(dim>=0&&dim<=1&&desat>=0&&desat<=1&&blur>=0,"invalid backdrop parameters");
        ++blurCalls;
        svg<<"<rect width='"<<viewportW<<"' height='"<<viewportH<<"' fill='black' opacity='"<<dim<<"'/>\n";
    };
    return d;
}
#include "editor_preview.inc"
// Fixture composition, not console.cpp's complete screen: actual production
// scale, backdrop, design primitives, pane layout and collapse behavior.
static int draw(void*,const HfDraw* d,const HfInput* in,float dt){
    if(in->closing)return 0;
    if(factionPreview)return editorPreview(d,in,dt);
    devCornerTrim(d,"fixture/window","Fixture background",{24,30,d->width-48,1010},HF_RGBA(14,13,13,220),ACCENT,devOuterFrameBorder,devOuterFrameLeg);
    devLabel(d,"fixture/title","HFE - component replay",48,60,28,PAPER,HF_FACE_TITLE);
    devLabel(d,"fixture/mode","Synthetic scene / approximate font",48,100,18,PAPER);
    // Render the production selection and binary-light primitives in the replay previews.
    const auto selectedFace=devDrawColumnSelection(d,{48,146,200,40},HF_RGBA(32,32,39,1),ACCENT,0);
    d->text(selectedFace.x+14,selectedFace.y+selectedFace.h*.5f,"Selected tab",19,0,0,PAPER);
    DevStyle binaryPreview;binaryPreview.fill=HF_RGBA(32,32,39,1);
    const float yesY=devDrawBinaryButton(d,{264,146,84,40},binaryPreview,ACCENT,true,true,false,false);
    const float noY=devDrawBinaryButton(d,{352,146,84,40},binaryPreview,ACCENT,false,true,false,false);
    d->text(306,yesY,"Yes",19,0,1,PAPER);d->text(394,noY,"No",19,0,1,PAPER);
    const float x=48,w=d->width*.38f;
    visible=paneEntries(d,in,dt,0,"fixture",36,anchor,x,w,[](int n) -> std::string {return n<3?"Rifles":n<18?"Support":"Other";});
    if(!visible.empty()&&visible.front().sticky){
        d->clip_push(x,294,x+w,818);
        paneHeading(d,in,"fixture",visible.front(),x,w,true,&paneStates[0]);
        d->clip_pop();
    }
    d->clip_push(x,paneContentTop(visible),x+w,818);
    for(const auto& line:visible){
        if(line.sticky)continue;
        if(line.header)paneHeading(d,in,"fixture",line,x,w);
        else {
            devTrim(d,"fixture/row/"+std::to_string(line.index),"Fixture row",{x,line.y,w,40},DARK,ACCENT,1);
            devLabel(d,"fixture/label/"+std::to_string(line.index),("Fixture row "+std::to_string(line.index+1)).c_str(),x+8,line.y+20,19,PAPER);
        }
    }
    d->clip_pop();
    return 1;
}
static void frame(HfDraw& host,HfInput input,const std::filesystem::path& path={}){
    viewportW=host.width;viewportH=host.height;depth=clips=rects=labels=blurCalls=dimRects=0;drawnFills.clear();
    svg.str("");svg.clear();
    svg<<"<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 "<<host.width<<" "<<host.height<<"' width='"<<host.width<<"' height='"<<host.height<<"'>\n";
    svg<<"<rect width='100%' height='100%' fill='#385363'/><path d='M0 "<<host.height<<" L0 400 L"<<host.width*.5f<<" 230 L"<<host.width<<" 600 V"<<host.height<<" Z' fill='#6c7771'/>\n";
    input.size=sizeof input;
    const int result=scaledDraw(nullptr,&host,&input,1.f/60);
    check(result==(input.closing?0:1),"incorrect closing lifecycle");
    check(depth==0,"unbalanced clip stack");
    if(!input.closing){
        check(rects>0&&labels>0,"empty visual output");
        check(blurCalls==0,"blur callback must not be invoked");
        check(dimRects==unsigned(!coverHud),"unexpected full-viewport dim rectangle count");
    }else check(rects==0&&labels==0&&blurCalls==0,"closing frame drew UI");
    svg<<"</svg>\n";
    if(!path.empty()){std::ofstream out(path,std::ios::binary);out<<svg.str();check(bool(out),"cannot write visual artifact");}
}
static HfInput pointer(const HfDraw& host,float x,float y){
    const float z=std::min({scalePercent/100.f,host.width/1320.f,host.height/1080.f});
    HfInput in{};in.x=(host.width-std::max(1320.f,host.width)*z)/2+x*z;
    in.y=(host.height-1080*z)/2+y*z;return in;
}
int main(int argc,char** argv){
    try{
        check(argc==2,"usage: overlay-replay OUTPUT_DIRECTORY");
        check(devSearchFill==HF_RGBA(0,0,0,255),"search fill must be opaque black");
        check(devBinaryLabel("Yes")&&devBinaryLabel("No")&&devBinaryLabel("On")&&devBinaryLabel("Off")&&!devBinaryLabel("When empty"),"binary label routing");
        auto binaryHost=makeHost(1920,1080);
        DevStyle binaryStyle;binaryStyle.fill=HF_RGBA(32,32,39,0);
        for(bool selected:{false,true})for(bool enabled:{false,true}){
            drawnFills.clear();
            devDrawBinaryButton(&binaryHost,{24,24,84,40},binaryStyle,ACCENT,selected,enabled,false,false);
            check(drawnFills.size()==(selected&&enabled?5u:2u),"binary button face, rail and selected halo count");
            check((drawnFills.front()>>24)==1,"binary face must match ordinary button translucency");
            if(selected&&enabled){check(drawnFills.back()==ACCENT,"selected rail theme color");for(size_t i=1;i<4;++i)check((drawnFills[i]>>24)<(drawnFills[i+1]>>24),"halo fades outward");}
        }
        const std::filesystem::path out=argv[1];std::filesystem::create_directories(out);
        for(float w:{1080.f,1920.f,2560.f})for(int scale:{75,85,100}){
            auto host=makeHost(w,1080);scalePercent=scale;theme=scale==85;
            paneStates[0]={};closedGroups.clear();++paneRevision;anchor=0;
            coverHud=false;
            const auto prefix=std::to_string(int(w))+"-scale-"+std::to_string(scale);
            auto neutral=pointer(host,0,0);
            factionPreview=true;
            frame(host,neutral,out/(prefix+"-faction.svg"));
            spawnPreview=true;++paneRevision;
            frame(host,neutral,out/(prefix+"-spawn.svg"));
            spawnPreview=false;factionPreview=false;
            paneStates[0]={};++paneRevision;
            frame(host,neutral,out/(prefix+"-open.svg"));
            check(!visible.empty()&&visible[0].header&&visible[0].group=="Rifles","first heading missing");
            auto click=pointer(host,60,300);click.down=click.pressed=HF_MOUSE_LEFT;
            frame(host,click);
            frame(host,neutral,out/(prefix+"-collapsed.svg"));
            check(closedGroups.count("fixture/Rifles")==1,"scaled collapse click failed");
            check(std::none_of(visible.begin(),visible.end(),[](const PaneEntry& e){return !e.header&&e.group=="Rifles";}),"collapsed rows visible");
            auto wheel=pointer(host,60,420);wheel.wheel=-100;frame(host,wheel);
            for(int i=0;i<90;++i)frame(host,neutral);
            frame(host,neutral,out/(prefix+"-bottom.svg"));
            check(paneStates[0].position==paneStates[0].target,"scroll failed to settle");
            check(!visible.empty()&&visible.front().sticky&&visible.front().group=="Other"&&visible.front().y==294,"sticky heading missing at bottom");
            check(std::any_of(visible.begin(),visible.end(),[](const PaneEntry& e){return !e.header&&e.index==35;}),"last row unreachable");
            coverHud=true;frame(host,neutral,out/(prefix+"-opaque.svg"));
            coverHud=false;frame(host,neutral,out/(prefix+"-live.svg"));
            host.backdrop_live=nullptr;frame(host,neutral,out/(prefix+"-fallback.svg"));
            neutral.closing=1;frame(host,neutral);
        }
        std::ofstream report(out/"report.json");
        report<<"{\"status\":\"passed\",\"scope\":\"production component replay\",\"viewport_scale_cases\":9,\"svg_frames\":72,\"full_console\":false,\"real_game\":false,\"font_metrics\":\"approximate\",\"backdrop\":\"synthetic\"}\n";
        check(bool(report),"cannot write report");
        std::cout<<"Overlay replay: 9 viewport/scale cases, 72 SVG previews; component checks passed.\n";
    }catch(const std::exception& e){std::cerr<<"Overlay replay FAILED: "<<e.what()<<"\n";return 1;}
}
