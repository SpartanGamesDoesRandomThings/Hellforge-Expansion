#pragma once
#include "ammo_wheel.h"
#include "hellforge_overlay.h"
#include <array>

namespace ammo_wheel {
// Render-thread only. The caller owns the icon cache and passes the actual
// theme accent and a fresh, authorized menu snapshot. This renderer never
// opens a screen, reads input, changes ammo, or draws outside the partial arc.
using IconPainter=bool(*)(void*,const HfDraw*,const Entry&,const HfRect&,HfColour);
inline constexpr HfColour wheelFill=HF_RGBA(19,23,25,218);
inline constexpr HfColour wheelBorder=HF_RGBA(110,118,121,180);
inline constexpr HfColour wheelInk=HF_RGBA(245,245,245,255);
inline HfColour selectedFill(HfColour accent){
    auto mix=[](unsigned c,unsigned bg){return (c*3+bg*7)/10;};
    return HF_RGBA(mix(accent&255,19),mix((accent>>8)&255,23),mix((accent>>16)&255,25),235);
}
inline std::string fitLabel(const HfDraw* d,std::string name,float width,float& size,float scale){
    if(d->text_width(name.c_str(),size,HF_FACE_BODY)<=width)return name;
    size=12.f*scale;
    if(d->text_width(name.c_str(),size,HF_FACE_BODY)<=width)return name;
    // Remove complete UTF-8 codepoints; never leave invalid continuation bytes.
    while(!name.empty()){
        size_t last=name.size()-1;
        while(last && (static_cast<unsigned char>(name[last])&0xc0)==0x80)--last;
        name.resize(last);
        auto shortened=name+"...";
        if(d->text_width(shortened.c_str(),size,HF_FACE_BODY)<=width)return shortened;
    }
    return {};
}
inline bool renderEntries(const HfDraw* d,const std::vector<Entry>& choices,std::optional<size_t> selectedIndex,Rect menu,Rect safe,
                   float scale,HfColour accent,IconPainter icon=nullptr,void* user=nullptr,bool allowSingle=false){
    if(!d || d->size<offsetof(HfDraw,text_width)+sizeof(d->text_width) ||
       !d->polygon || !d->lines || !d->text || !d->text_width ||
       !std::isfinite(d->width) || !std::isfinite(d->height) ||
       safe.left<0 || safe.top<0 || safe.right>d->width || safe.bottom>d->height)return false;
    const auto slices=geometry(choices.size(),menu,safe,scale,allowSingle);
    if(slices.size()!=choices.size() || slices.empty() || (selectedIndex&&*selectedIndex>=choices.size()))return false;
    const Point center{(menu.left+menu.right)*.5f,(menu.top+menu.bottom)*.5f};
    auto hf=[](Point p){return HfPoint{p.x,p.y};};
    for(size_t i=0;i<slices.size();++i){
        const auto& s=slices[i];
        const bool selected=selectedIndex&&i==*selectedIndex;
        auto fill=selected?selectedFill(accent):wheelFill;
        // Draw one convex strip per pair of adjacent samples.
        for(size_t j=1;j<s.outer.size();++j){
            const HfPoint quad[]={hf(s.outer[j-1]),hf(s.outer[j]),hf(s.inner[j]),hf(s.inner[j-1])};
            d->polygon(quad,4,fill);
        }
        std::vector<HfPoint> outline;
        outline.reserve(s.outer.size()+s.inner.size());
        for(auto p:s.outer)outline.push_back(hf(p));
        for(auto it=s.inner.rbegin();it!=s.inner.rend();++it)outline.push_back(hf(*it));
        // Keep stroke inside the declared safe area by using a conservative inset.
        d->lines(outline.data(),static_cast<uint32_t>(outline.size()),selected?(accent|0xff000000u):wheelBorder,
                 (selected?2.f:1.f)*scale,1);
        // Inscribed circle around the label center: text/icon boxes fit both
        // angular boundaries and radial thickness even at the end wedges.
        const float radius=std::hypot(s.label.x-center.x,s.label.y-center.y);
        const float halfThickness=std::hypot(s.outer.front().x-s.inner.front().x,
                                             s.outer.front().y-s.inner.front().y)*.5f;
        const float halfAngle=(s.angles.start-s.angles.end)*.5f;
        const float clearance=std::min(halfThickness,radius*std::sin(halfAngle))-4.f*scale;
        const float halfBox=clearance*.70710678f;
        if(halfBox<7.f*scale)continue;
        const float iconWidth=std::min(44.f*scale,halfBox*2);
        const float iconHeight=std::min(19.f*scale,halfBox*.65f);
        HfRect box{s.label.x-iconWidth*.5f,s.label.y-halfBox,
                   s.label.x+iconWidth*.5f,s.label.y-halfBox+iconHeight};
        bool hasIcon=icon && !choices[i].icon.empty() && icon(user,d,choices[i],box,wheelInk);
        float size=16.f*scale;
        auto label=fitLabel(d,choices[i].name,halfBox*2,size,scale);
        if(!label.empty())d->text(s.label.x,hasIcon?s.label.y+halfBox*.4f:s.label.y,
                                   label.c_str(),size,HF_FACE_BODY,HF_ALIGN_CENTRE,wheelInk);
    }
    return true;
}
inline bool render(const HfDraw* d,const Selection& selection,Rect menu,Rect safe,
                   float scale,HfColour accent,IconPainter icon=nullptr,void* user=nullptr){
    return selection.active()&&renderEntries(d,selection.choices(),selection.selected(),menu,safe,scale,accent,icon,user);
}
} // namespace ammo_wheel
