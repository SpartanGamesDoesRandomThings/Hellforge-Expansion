#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
struct MovementReadback {
    bool available=false, baselineKnown=false, stockKnown=false;
    bool templateKnown=false, activeRecord=false;
    double current=0, baseline=0, stock=0, templateValue=0;
    bool referenceKnown=false;
    double reference=0;
};
namespace hfe {
// SDK 20 on the pinned build has no live mappings for these records.
// Keep independent observations and allow other SDKs to supply mappings.
inline bool movementLiveMapped(unsigned sdk,const char* component){
    return sdk!=20 || (std::strcmp(component,"HitReactComponentData") &&
        std::strcmp(component,"DrownableComponentData") &&
        std::strcmp(component,"SensorDangerComponentData"));
}
// Distinguish a failed/untagged SDK sample from a valid numeric zero.
inline bool diverSdkNumber(bool read,unsigned expected,unsigned actual,double number){
    return read && expected==actual && std::isfinite(number);
}
inline bool diverNumbersAgree(double a,double b){
    return std::isfinite(a)&&std::isfinite(b)&&std::abs(a-b)<=1e-6*std::max({1.0,std::abs(a),std::abs(b)});
}
inline bool movementNumber(uint32_t bits,bool depth,double& result){
    float value;std::memcpy(&value,&bits,sizeof value);
    if(!std::isfinite(value))return false;
    result=depth?-double(value):double(value);
    return result>=0;
}
inline bool movementStock(MovementReadback& out,bool readable,bool external,double current,double base){
    if(!readable||external||!std::isfinite(current)||!std::isfinite(base)||current<0||base<0)return false;
    // The SDK describes the template, not the active private avatar. Never
    // promote an SDK-only reading to an observation of the active player.
    if(out.templateKnown && !diverNumbersAgree(current,out.templateValue))return false;
    if(!out.templateKnown){out.templateKnown=true;out.templateValue=current;}
    out.stockKnown=true;out.stock=base;
    return true;
}
inline MovementReadback movementSources(MovementReadback active,const MovementReadback& shared){
    active.activeRecord=active.available;
    active.templateKnown=shared.available;
    if(shared.available)active.templateValue=shared.current;
    if(!active.baselineKnown && shared.baselineKnown){
        active.baselineKnown=true;active.baseline=shared.baseline;
    }
    return active;
}
enum class MovementStatus { Unavailable, TemplateOnly, RecordMatched, RecordMismatch, ActiveMatched, ActiveMismatch };
inline MovementStatus movementStatus(const MovementReadback& sample,double requested){
    if(!sample.available)return sample.templateKnown?MovementStatus::TemplateOnly:MovementStatus::Unavailable;
    const bool match=diverNumbersAgree(sample.current,requested);
    if(sample.activeRecord)return match?MovementStatus::ActiveMatched:MovementStatus::ActiveMismatch;
    return match?MovementStatus::RecordMatched:MovementStatus::RecordMismatch;
}
inline const char* movementStatusText(MovementStatus s){
    switch(s){
        case MovementStatus::TemplateOnly:return "template only";
        case MovementStatus::RecordMatched:return "record matched";
        case MovementStatus::RecordMismatch:return "record mismatch";
        case MovementStatus::ActiveMatched:return "active record matched";
        case MovementStatus::ActiveMismatch:return "active record mismatch";
        default:return "unavailable";
    }
}
}
