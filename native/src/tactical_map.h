#pragma once
#include "hellforge_overlay.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace hfe {
// A supported runtime adapter must supply authoritative state and a current
// vanilla map image (only information the native HUD already exposes).
// Unknown input is fail-closed. No key polling, map input, or world scanning.
enum class MapState { unknown, closed, open };
struct TacticalMapState {
    bool enabled=false, mission=false, playerActive=false, hudVisible=false,
        editorOpen=false, otherMenuOpen=false, fresh=false;
    MapState nativeMap=MapState::unknown;
    std::uint64_t missionToken=0;
};
struct TacticalMapFrame {
    const void* rgba=nullptr; // tightly packed straight-alpha RGBA8, borrowed for draw
    std::size_t bytes=0;
    std::uint32_t width=0,height=0;
    std::uint64_t missionToken=0,revision=0;
};
static inline bool tacticalMapEligible(const TacticalMapState& s){
    return s.enabled && s.mission && s.playerActive && s.hudVisible &&
        !s.editorOpen && !s.otherMenuOpen && s.fresh && s.missionToken &&
        s.nativeMap==MapState::closed;
}
static inline bool validTacticalFrame(const TacticalMapState& s,const TacticalMapFrame& f){
    return tacticalMapEligible(s) && f.rgba && f.width && f.height &&
        f.width<=2048 && f.height<=2048 && f.missionToken==s.missionToken &&
        f.bytes==std::size_t(f.width)*f.height*4;
}
// The adapter may supply the vanilla map's closed-HUD layout in host units.
// Otherwise use a modest lower-right square, letterboxed for the native aspect.
static inline HfRect tacticalMapRect(float w,float h,float aspect,const HfRect* native=nullptr){
    if(!std::isfinite(w)||!std::isfinite(h)||!std::isfinite(aspect)||w<=0||h<=0||aspect<=0)return {};
    float margin=std::min(24.f,std::min(w,h)*.04f);
    float side=std::min({300.f,w*.26f,h*.30f});
    HfRect r{w-margin-side,h-margin-side,w-margin,h-margin};
    if(native && std::isfinite(native->x0)&&std::isfinite(native->y0)&&std::isfinite(native->x1)&&std::isfinite(native->y1) &&
       native->x0>=0 && native->y0>=0 && native->x1<=w && native->y1<=h &&
       native->x1>native->x0 && native->y1>native->y0)r=*native;
    float rw=r.x1-r.x0,rh=r.y1-r.y0;
    float fitW=std::min(rw,rh*aspect),fitH=fitW/aspect;
    float cx=(r.x0+r.x1)*.5f,cy=(r.y0+r.y1)*.5f;
    return {cx-fitW*.5f,cy-fitH*.5f,cx+fitW*.5f,cy+fitH*.5f};
}
// Render-thread only; owner must release on the same thread before destruction
// and use a stable HfDraw host for the image lifetime. Never synthesize map data.
class TacticalMapRenderer {
    HfImage* image=nullptr;
    std::uint32_t width=0,height=0;
    std::uint64_t mission=0,revision=0;
public:
    TacticalMapRenderer()=default;
    TacticalMapRenderer(const TacticalMapRenderer&)=delete;
    TacticalMapRenderer& operator=(const TacticalMapRenderer&)=delete;
    void release(const HfDraw* d){
        if(!image)return;
        if(!d || d->size<offsetof(HfDraw,image_free)+sizeof(d->image_free) || !d->image_free)return;
        d->image_free(image);image=nullptr;width=height=0;mission=revision=0;
    }
    bool draw(const HfDraw* d,const TacticalMapState& s,const TacticalMapFrame& f,const HfRect* native=nullptr){
        if(!d || d->size<offsetof(HfDraw,image)+sizeof(d->image) ||
           !d->image_create || !d->image_update || !d->image_free || !d->image ||
           !validTacticalFrame(s,f)){release(d);return false;}
        auto rect=tacticalMapRect(d->width,d->height,float(f.width)/f.height,native);
        if(!(rect.x1>rect.x0 && rect.y1>rect.y0)){release(d);return false;}
        if(image && (width!=f.width || height!=f.height || mission!=f.missionToken))release(d);
        if(!image){
            image=d->image_create(f.width,f.height,f.rgba);
            if(!image)return false;
            width=f.width;height=f.height;mission=f.missionToken;revision=f.revision;
        }else if(revision!=f.revision){
            d->image_update(image,f.rgba);revision=f.revision;
        }
        d->image(image,&rect,nullptr,HF_RGBA(255,255,255,255));
        return true;
    }
};
}
