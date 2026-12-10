#pragma once
#include "json.h"
#include <map>
#include <set>

// Called while the journal file's interprocess lock is held.
inline bool mergeJournal(hfjson::Value& doc, bool exists, const std::string& build,
                         const std::map<std::string,double>& desiredValues,
                         const std::set<std::string>& changedKeys){
    using Json=hfjson::Value;
    if(exists){
        if(doc.GetNumber("version")!=1||doc.GetString("build")!=build||!doc.Find("values",Json::Object))return false;
    }else{
        doc.kind=Json::Object;
        doc.At("version")=Json::MakeNumber(1,true);
        doc.At("build")=Json::MakeString(build);
        auto& values=doc.At("values");values.kind=Json::Object;
        for(const auto& entry:desiredValues)values.At(entry.first)=Json::MakeNumber(entry.second,false);
        return true;
    }
    auto& values=doc.At("values");
    for(const auto& key:changedKeys){
        auto entry=desiredValues.find(key);
        if(entry==desiredValues.end())values.Erase(key);
        else values.At(key)=Json::MakeNumber(entry->second,false);
    }
    return true;
}
