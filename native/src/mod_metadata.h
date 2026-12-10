#pragma once
#include "json.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
namespace hfe {
struct ModMetadata {
    std::string description, icon;
    std::map<std::string,double> defaults;
};
inline bool safeIconName(const std::string& name){
    if(name.size()<6||name.size()>96||name.substr(name.size()-5)!=".rgba"||name.front()=='.')return false;
    return std::all_of(name.begin(),name.end(),[](unsigned char c){
        return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.';
    }) && name.find("..")==std::string::npos;
}
inline std::string boundedText(const std::string& s,size_t max){
    if(s.size()>max)return {};
    for(unsigned char c:s)if(c<32||c==127)return {};
    return s;
}
inline bool readModMetadata(const hfjson::Value& root,const std::string& mod,const std::string& build,
                            const std::string& identity,ModMetadata& out){
    out={};
    if(root.GetNumber("schema")!=1||root.GetString("mod_id")!=mod||root.GetString("game_build")!=build)return false;
    auto entries=root.Find("items",hfjson::Value::Object);if(!entries)return false;
    auto item=entries->Find(identity,hfjson::Value::Object);if(!item)return false;
    out.description=boundedText(item->GetString("description"),1024);
    auto icon=item->GetString("icon_rgba");if(safeIconName(icon))out.icon=icon;
    if(auto defaults=item->Find("defaults",hfjson::Value::Object))
        for(const auto& p:defaults->members){
            if(out.defaults.size()>=4096)break;
            if(!p.first.empty()&&p.first.size()<=256&&p.second.kind==hfjson::Value::Number&&std::isfinite(p.second.AsNumber()))
                out.defaults.emplace(p.first,p.second.AsNumber());
        }
    return true;
}
inline bool validModDefault(double value,bool privateRecord,bool whole,bool hasMin,double min,bool hasMax,double max){
    return privateRecord&&std::isfinite(value)&&(!whole||std::trunc(value)==value)&&(!hasMin||value>=min)&&(!hasMax||value<=max);
}
}
