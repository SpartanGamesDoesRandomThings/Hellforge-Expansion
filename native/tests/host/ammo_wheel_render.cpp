#include "../../src/ammo_wheel_render.h"
#include "../../src/ammo_wheel_input.h"
#include <cassert>
#include <iostream>
using namespace ammo_wheel;
static Rect central,safe;
static HfColour accent;
static int quads,outlineCount,highlights,labels,icons;
static void outside(HfPoint p){
    assert(p.x>=safe.left-.01f && p.x<=safe.right+.01f);
    assert(p.y>=safe.top-.01f && p.y<=safe.bottom+.01f);
    assert(p.x<central.left || p.x>central.right || p.y<central.top || p.y>central.bottom);
}
static float measure(const char* t,float size,uint32_t){return std::string(t).size()*size*.5f;}
int main(){
    Entry a{{Origin::factory,0},0,"Factory","native"}, b{{Origin::factory,1},0,"Alternate",""},
          c{{Origin::extra,0},17,"Very long ammunition donor name","donor"};
    std::vector<Entry> choices{a,b,c};
    Context context{1,2,3,4};
    Selection s;
    HfDraw d{};d.size=sizeof d;d.width=1920;d.height=1080;
    d.polygon=[](const HfPoint* p,uint32_t n,HfColour color){
        assert(n==4 && (color==wheelFill || color==selectedFill(accent)));++quads;
        for(unsigned i=0;i<n;++i)outside(p[i]);
    };
    d.lines=[](const HfPoint* p,uint32_t n,HfColour color,float thickness,int closed){
        assert(n==26 && closed && thickness>0);++outlineCount;
        if(color==accent)++highlights;else assert(color==wheelBorder);
        for(unsigned i=0;i<n;++i)outside(p[i]);
    };
    d.text_width=measure;
    d.text=[](float x,float y,const char* text,float size,uint32_t face,uint32_t align,HfColour color){
        assert(*text && color==wheelInk && face==HF_FACE_BODY && align==HF_ALIGN_CENTRE);
        const float half=measure(text,size,face)*.5f;
        outside({x-half,y});outside({x+half,y});++labels;return half*2;
    };
    auto icon=[](void*,const HfDraw*,const Entry& e,const HfRect& r,HfColour color){
        assert(!e.icon.empty() && color==wheelInk);outside({r.x0,r.y0});outside({r.x1,r.y1});++icons;return true;
    };
    for(float width:{1440.f,1920.f,2560.f,3440.f})for(float scale:{.75f,1.f,1.25f}){
        d.width=width;central={width/2-110*scale,540-90*scale,width/2+110*scale,540+90*scale};
        safe={16,16,width-16,1064};
        for(auto color:{HF_RGBA(254,0,0,255),HF_RGBA(42,181,255,255),HF_RGBA(246,177,46,255),
                        HF_RGBA(164,108,255,255),HF_RGBA(43,206,148,255)}){
            accent=color;
            for(size_t n=2;n<=5;++n){
                auto list=choices;list.resize(std::min(n,list.size()));
                for(size_t i=3;i<n;++i)list.push_back({{Origin::extra,uint32_t(i-2)},uint32_t(i),"Extra","donor"});
                assert(s.open(context,list,a.key) && s.step(context,1));
                quads=outlineCount=highlights=labels=icons=0;
                assert(render(&d,s,central,safe,scale,accent,icon));
                assert(quads==int(n*12) && outlineCount==int(n) && highlights==1 && labels==int(n));
                assert(icons==int(n-1));
            }
        }
    }
    // Passive renderer: a single extra is visible; factory selection leaves
    // every extra unhighlighted, with no synthetic native wedge.
    std::vector<Entry> only{c};
    quads=outlineCount=highlights=labels=icons=0;
    assert(renderEntries(&d,only,std::nullopt,central,safe,1,accent,icon,nullptr,true));
    assert(quads==12&&outlineCount==1&&highlights==0&&icons==1);
    quads=outlineCount=highlights=labels=icons=0;
    assert(renderEntries(&d,only,0,central,safe,1,accent,icon,nullptr,true));
    assert(highlights==1&&outlineCount==1);
    assert(!renderEntries(&d,{},std::nullopt,central,safe,1,accent,icon,nullptr,true));
    s.cancel();assert(!render(&d,s,central,safe,1,accent));
    assert(s.open(context,choices,a.key));
    d.size=offsetof(HfDraw,text_width);assert(!render(&d,s,central,safe,1,accent));
    d.size=sizeof d;assert(!render(&d,s,{0,0,100,100},safe,1,accent));
    InputSession input;InputFrame f{context,1,MenuEvent::opened,true,0,0,1};
    assert(!input.update(f,choices,a.key) && input.selection().active());
    f.event=MenuEvent::held;f.scroll=.5f;input.update(f);assert(input.selection().selected()==0);
    input.update(f);assert(input.selection().selected()==2);
    f.scroll=-2;input.update(f);assert(input.selection().selected()==1);
    f.event=MenuEvent::released;auto request=input.update(f);assert(request && request->entry.key==b.key);
    assert(!input.update(f));
    f={context,2,MenuEvent::opened,true,0,1,2};input.update(f,choices,a.key);
    f.event=MenuEvent::held;f.seconds=2.1;input.update(f);assert(input.selection().selected()==0);
    f.controller=0;input.update(f);f.controller=1;input.update(f);assert(input.selection().selected()==1);
    f.seconds=2.3;input.update(f);assert(input.selection().selected()==1);
    f.seconds=2.5;input.update(f);assert(input.selection().selected()==2);
    f.seconds=9;input.update(f);assert(input.selection().selected()==0);
    f.event=MenuEvent::released;assert(!input.update(f));
    f={context,3,MenuEvent::opened,true,0,0,10};input.update(f,choices,a.key);
    f.event=MenuEvent::held;f.scroll=-1;input.update(f);
    f.event=MenuEvent::cancelled;assert(!input.update(f) && !input.selection().active());
    f.event=MenuEvent::opened;input.update(f,choices,a.key);assert(!input.selection().active());
    f.menuToken=4;input.update(f,choices,a.key);assert(input.selection().active());
    f.event=MenuEvent::held;f.context.entity++;input.update(f);assert(!input.selection().active());
    f={context,5,MenuEvent::opened,false,0,0,11};input.update(f,choices,a.key);assert(!input.selection().active());
    std::cout<<"Ammo wheel rendering and normalized input: themes, viewports, scroll and controller, cancellation passed.\n";
}
