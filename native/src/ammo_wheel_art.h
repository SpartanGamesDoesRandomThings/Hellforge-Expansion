#pragma once
#include "ammo_wheel.h"
#include "hellforge_overlay.h"
#include <set>
namespace ammo_wheel {
// Kind 11 includes both archived HUD silhouettes and render-derived alpha
// masks. Only the former are eligible: a validated bundled atlas and the
// existing ammo-index HUD mapping must agree. Never fall back to portraits.
inline constexpr int hudSilhouetteKind=11;
inline bool eligibleHudSilhouette(int kind,unsigned channels,bool visible,
                                  const std::string& name,const std::set<std::string>& hudNames){
    return kind==hudSilhouetteKind && channels==1 && visible && hudNames.count(name)!=0;
}
template<class Lookup>
bool drawGameArt(const Entry& entry,const std::set<std::string>& verifiedHudNames,Lookup lookup){
    return !entry.icon.empty() && verifiedHudNames.count(entry.icon)!=0 &&
        lookup(hudSilhouetteKind,entry.icon);
}
inline HfRect fitArt(HfRect r,unsigned width,unsigned height){
    if(!width || !height || !std::isfinite(r.x0)||!std::isfinite(r.x1)||
       !std::isfinite(r.y0)||!std::isfinite(r.y1)||r.x1<=r.x0||r.y1<=r.y0)return {};
    float scale=std::min((r.x1-r.x0)/width,(r.y1-r.y0)/height);
    float w=width*scale,h=height*scale,x=(r.x0+r.x1)*.5f,y=(r.y0+r.y1)*.5f;
    return {x-w*.5f,y-h*.5f,x+w*.5f,y+h*.5f};
}
} // namespace ammo_wheel
