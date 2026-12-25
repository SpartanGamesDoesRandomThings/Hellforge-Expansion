#pragma once
#include <cmath>
#include <algorithm>
#include <optional>
#include <string_view>
#include <string>
#include <cstddef>
namespace hfecapture {
// Batch the existing JSONL records without changing the file format.
// A failed write retains its records. Stop scanning until the retry succeeds.
struct AuditBuffer {
    std::string data;
    unsigned batches=0,writes=0,failures=0;
    bool full()const{return batches>=16||data.size()>=256*1024;}
    void append(const std::string& line){data+=line;data+='\n';++batches;}
    template<class Sink> bool flush(Sink sink){
        if(!batches)return true;
        if(!sink(data)){++failures;return false;}
        data.clear();batches=0;++writes;return true;
    }
};
inline bool auditEqual(double a,double b){
    return std::isfinite(a)&&std::isfinite(b)&&std::abs(a-b)<=1e-6*std::max({1.,std::abs(a),std::abs(b)});
}
inline const char* stockAudit(std::optional<double> declared,std::optional<double> base,bool external){
    if(!declared||!std::isfinite(*declared))return "no_declared_stock";
    if(!base||!std::isfinite(*base))return "base_unavailable";
    if(external)return "external_layer_not_factory";
    return auditEqual(*declared,*base)?"stock_match":"stock_mismatch";
}
inline const char* requestAudit(std::optional<double> requested,std::optional<double> observed){
    if(!requested||!std::isfinite(*requested))return "no_hfe_request";
    if(!observed||!std::isfinite(*observed))return "readback_unavailable";
    return auditEqual(*requested,*observed)?"value_match":"value_mismatch";
}
struct AuditCounts {
    size_t checked=0,observed=0,unavailable=0,metadata=0,stockMatch=0,stockMismatch=0,requestMismatch=0;
    void add(bool eligible,bool readable,const char* stock,const char* request){
        ++checked;
        if(!eligible)++metadata;else if(readable)++observed;else ++unavailable;
        if(std::string_view(stock)=="stock_match")++stockMatch;
        if(std::string_view(stock)=="stock_mismatch")++stockMismatch;
        if(std::string_view(request)=="value_mismatch")++requestMismatch;
    }
};
}
