#pragma once
#include <cmath>
#include <cstdio>
#include <string>

namespace hfe {
// Prefer shipped, build-matched catalog values or HFE-owned defaults.
// SDK 17 also identifies a genuine game base by a null base-mod pointer.
// Neither the current/live number nor Local Stats or preset values are stock.
inline bool catalogOriginal(bool hasBase,double base,double& result){
    if(!hasBase || !std::isfinite(base))return false;
    result=base;
    return true;
}
inline bool sdkGameOriginal(bool readable,const char* baseMod,double base,double& result){
    return readable && !baseMod && catalogOriginal(true,base,result);
}
// Display only: round to three decimal places, without padding whole numbers.
inline std::string tunerNumber(double value){
    char buffer[384];
    std::snprintf(buffer,sizeof buffer,"%.3f",value);
    std::string result(buffer);
    if(result.find('.')!=std::string::npos){
        while(result.back()=='0')result.pop_back();
        if(result.back()=='.')result.pop_back();
    }
    // A real small nonzero number must never be displayed as a literal zero.
    if((result=="0"||result=="-0")&&value!=0&&std::isfinite(value)){
        std::snprintf(buffer,sizeof buffer,"%.6g",value);
        return buffer;
    }
    return result=="-0"?"0":result;
}
inline std::string originalText(double value){
    return "Stock: "+tunerNumber(value);
}
}
