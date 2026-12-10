#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace camera_size {
inline bool finite3(const float* v){return std::isfinite(v[0])&&std::isfinite(v[1])&&std::isfinite(v[2]);}
inline float distance2(const float* a,const float* b){
    float d=0;for(int i=0;i<3;++i){float v=a[i]-b[i];d+=v*v;}return d;
}
inline bool positionsMatch(const float* a,const float* b){return distance2(a,b)<.00000001f;}
inline bool validUniform(const float* axes){
    return finite3(axes)&&axes[0]>=.05f&&axes[0]<=10.f&&
       std::fabs(axes[0]-axes[1])<=.001f&&std::fabs(axes[0]-axes[2])<=.001f;
}
inline float uniform(const float* axes){
    if(!validUniform(axes))return 1.f;
    return std::fabs(axes[0]-1.f)<.0001f?1.f:axes[0];
}
inline void eye(const float* head,const float* axis,float forward,float height,float scale,float* out){
    for(int i=0;i<3;++i)out[i]=head[i]+scale*(axis[i]*forward+(i==2?height:0.f));
}
// Use a fresh engine-supplied chase position, never repeatedly multiply our own output.
// A stationary rig may resubmit the last accepted position. Recognize that exact case.
struct Chase {
    uint32_t unit=0;
    float root[3]{},native[3]{},adjusted[3]{};
    void clear(){unit=0;}
    bool transform(uint32_t camera,const float* anchor,const float* incoming,float scale,float* out){
        if(!camera||!finite3(anchor)||!finite3(incoming)||!std::isfinite(scale)||scale<.05f||scale>10.f){clear();return false;}
        float base[3]={incoming[0],incoming[1],incoming[2]};
        const bool echo=unit==camera&&positionsMatch(root,anchor)&&positionsMatch(adjusted,incoming);
        if(echo)std::copy(native,native+3,base);
        // Only plausible on-foot chase poses; leave distant/cinematic views alone.
        if(distance2(base,anchor)>64.f){clear();return false;}
        if(scale==1.f&&!echo){clear();return false;}
        // A small floor keeps a tiny model's camera from collapsing onto its origin.
        float factor=std::max(.25f,scale);
        for(int i=0;i<3;++i){
            root[i]=anchor[i];native[i]=base[i];adjusted[i]=anchor[i]+factor*(base[i]-anchor[i]);out[i]=adjusted[i];
        }
        unit=camera;
        if(scale==1.f){clear();return echo;}
        return true;
    }
};
}
