#pragma once
#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
namespace hfe {
enum class StatState { Unavailable, Unknown, StockMatch, ExternalEvidence, Unattributed, Pending, ResetPending, HfeMatch, Conflict };
struct StatEvidence {
    bool readable=false;
    std::optional<double> stock, modDefault, live, sdkBase, externalFile, requested, staged, blocked;
    std::string sdkBaseMod, fileSource;
    bool resetPending=false, float32=false;
};
inline bool sameStat(double a,double b,bool float32){
    if(!std::isfinite(a)||!std::isfinite(b))return false;
    return float32?static_cast<float>(a)==static_cast<float>(b):a==b;
}
inline bool externalEvidence(const StatEvidence& e){return !e.sdkBaseMod.empty()||e.externalFile.has_value();}
inline StatState statState(const StatEvidence& e){
    if(e.resetPending)return StatState::ResetPending;
    if(!e.readable||!e.live)return StatState::Unavailable;
    const auto equal=[&](double a,double b){return sameStat(a,b,e.float32);};
    if(e.staged){
        if(e.blocked&&equal(*e.staged,*e.blocked)&&!equal(*e.live,*e.staged))return StatState::Conflict;
        return StatState::Pending;
    }
    if(e.requested)return equal(*e.live,*e.requested)?StatState::HfeMatch:StatState::Conflict;
    if(externalEvidence(e))return StatState::ExternalEvidence;
    if((e.sdkBase&&!equal(*e.live,*e.sdkBase))||(e.stock&&!equal(*e.live,*e.stock)))return StatState::Unattributed;
    return e.stock?StatState::StockMatch:StatState::Unknown;
}
// External provenance is available in the detail and Mod conflicts views, not the tuner label.
inline std::string ownershipPrefix(const StatEvidence& e){
    const auto state=statState(e);
    if(state==StatState::Conflict)return "[!] ";
    if(state==StatState::Unattributed)return "[?] ";
    return "";
}
inline const char* stateLabel(StatState s){
    switch(s){
        case StatState::Unavailable:return "Readback unavailable";
        case StatState::Unknown:return "Stock unknown";
        case StatState::StockMatch:return "Matches stock";
        case StatState::ExternalEvidence:return "External evidence";
        case StatState::Unattributed:return "Unattributed difference";
        case StatState::Pending:return "Pending";
        case StatState::ResetPending:return "Release pending";
        case StatState::HfeMatch:return "HFE value matched";
        case StatState::Conflict:return "HFE request not effective";
    }
    return "Unknown";
}
inline std::string statNumber(const std::optional<double>& v){
    if(!v||!std::isfinite(*v))return "unknown";
    char out[48];std::snprintf(out,sizeof out,"%.9g",*v);return out;
}
inline std::string evidenceText(const StatEvidence& e){
    std::string s="Stock "+statNumber(e.stock)+" | Live "+statNumber(e.live);
    if(e.modDefault)s+=" | Author default "+statNumber(e.modDefault);
    if(e.staged)s+=" | Staged "+statNumber(e.staged);
    else if(e.requested)s+=" | HFE "+statNumber(e.requested);
    if(e.externalFile)s+=" | Saved external "+statNumber(e.externalFile);
    if(e.sdkBase)s+=" | SDK base "+statNumber(e.sdkBase);
    return s;
}
inline std::string conflictNotice(const StatEvidence& e){
    auto s=statState(e);std::string result;
    if(!e.sdkBaseMod.empty())result+="SDK base from "+e.sdkBaseMod+". ";
    if(e.externalFile)result+="External saved entry ("+e.fileSource+"); may not be effective live. ";
    if(s==StatState::Conflict)result+="HFE request does not match live. Loader priority, timing or another writer may be responsible. ";
    if(s==StatState::Unattributed)result+="Live differs from known data; writer unknown. ";
    if(externalEvidence(e)||s==StatState::Conflict||s==StatState::Unattributed)
        result+="HFE edits request a separate override. Reset releases HFE only; underlying layers may resume.";
    return result;
}
}
