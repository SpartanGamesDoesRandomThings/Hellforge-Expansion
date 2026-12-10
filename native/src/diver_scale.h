#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

// The catalog's uniform creation-scale range; this is model scale, not collision radius.
namespace diver_scale {
inline bool valid(float v){return std::isfinite(v)&&v>=.05f&&v<=10.f;}
inline bool same(float a,float b){return std::fabs(a-b)<=.0001f;}
inline bool validAxes(const float* a){
    return std::isfinite(a[0])&&std::isfinite(a[1])&&std::isfinite(a[2])&&a[0]>0&&a[1]>0&&a[2]>0;
}
inline bool matches(const float* a,float v){return same(a[0],v)&&same(a[1],v)&&same(a[2],v);}
inline uint64_t nextRequest(uint64_t old,float value,bool reset){
    uint32_t bits=0;float signedValue=reset?-value:value;
    std::memcpy(&bits,&signedValue,sizeof bits);
    uint32_t serial=uint32_t(old>>32)+1;if(!serial)serial=1;
    return (uint64_t(serial)<<32)|bits;
}
inline float requestValue(uint64_t request){
    uint32_t bits=uint32_t(request);float value;std::memcpy(&value,&bits,sizeof value);return value;
}
enum class Decision { Idle, Write, Confirmed, Released, Conflict, Invalid };
struct Plan {
    uint64_t request=0;
    uint32_t unit=0,entity=0;
    unsigned attempts=0;
    bool confirmed=false;
    Decision observe(uint64_t incoming,uint32_t handle,uint32_t avatar,const float* current){
        float signedValue=requestValue(incoming), target=std::fabs(signedValue);
        if(!incoming||!handle||!avatar)return Decision::Idle;
        if(!valid(target)||!validAxes(current))return Decision::Invalid;
        if(incoming!=request){
            request=incoming;unit=handle;entity=avatar;attempts=0;confirmed=false;
        }else if(unit!=handle||entity!=avatar){
            // Reset releases the persistent override; a replacement model uses the restored template.
            if(signedValue<0)return Decision::Released;
            unit=handle;entity=avatar;attempts=0;confirmed=false;
        }
        if(matches(current,target)){confirmed=true;return Decision::Confirmed;}
        // Do not fight animation/other mods after verified success, or retry forever.
        if(confirmed||attempts>=3)return Decision::Conflict;
        ++attempts;return Decision::Write;
    }
};
}
