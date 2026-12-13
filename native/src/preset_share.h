// Native text preset exchange. Independent HFE format; not a SHODAN codec.
#pragma once
#include "json.h"
#include <cmath>
#include <cstddef>
#include <limits>
#include <set>
#include <string>
#include <string_view>
namespace preset_share {
inline constexpr std::string_view prefix="HFE1:";
inline constexpr std::string_view alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
inline constexpr std::size_t maxPayload=2u*1024u*1024u;
inline constexpr std::size_t maxCode=prefix.size()+((maxPayload+2)/3)*4;
inline bool valid(const hfjson::Value& root){
    using J=hfjson::Value;
    if(root.kind!=J::Object||root.GetString("format")!="hd2r-editor-preset"||root.GetNumber("version")!=1)return false;
    std::set<std::string> members;
    for(const auto& m:root.members)if(!members.insert(m.first).second)return false;
    const auto* fields=root.Find("fields",J::Array);
    if(!fields)return false;
    std::set<std::string> keys;
    for(const auto& f:fields->items){
        const auto* v=f.Find("value");
        const auto key=f.GetString("key");
        if(f.kind!=J::Object||key.empty()||!keys.insert(key).second||!v||v->IsNull())return false;
        std::set<std::string> names;
        for(const auto& m:f.members)if(!names.insert(m.first).second)return false;
    }
    if(auto* extra=root.Find("hellforgeExpansion")){
        if(extra->kind!=J::Object)return false;
        std::set<std::string> names;
        for(const auto& m:extra->members)
            if(m.first.empty()||!names.insert(m.first).second||m.second.kind!=J::Number||
                !std::isfinite(m.second.AsNumber(std::numeric_limits<double>::quiet_NaN())))return false;
    }
    for(const char* key:{"name","description"})if(auto* v=root.Find(key);v&&v->kind!=J::String)return false;
    return true;
}
// Removing private conversion metadata must never turn an unsupported
// SHODAN archive into a portable request to reset every tracked setting.
inline bool archiveOnly(const hfjson::Value& root){
    using J=hfjson::Value;
    const auto* fields=root.Find("fields",J::Array);
    const auto* extra=root.Find("hellforgeExpansion",J::Object);
    return root.Find("shodanTransfer")&&(!fields||fields->items.empty())&&(!extra||extra->members.empty());
}
inline hfjson::Value portable(const hfjson::Value& root){
    hfjson::Value out;out.kind=hfjson::Value::Object;
    for(const char* key:{"format","version","name","description","fields","hellforgeExpansion"})
        if(const auto* value=root.Find(key))out.At(key)=*value;
    return out;
}
// Never reintroduce a previously converted value that a player later reset.
template<class HasNativeEdit>
inline void addNewMappings(hfjson::Value& root,const hfjson::Value& values,HasNativeEdit edited){
    using J=hfjson::Value;
    if(!root.Find("shodanTransfer",J::Object)||!root.Find("hellforgeExpansion",J::Object))return;
    auto& history=root.At("shodanTransfer").At("mappedKeys");
    if(history.kind==J::Null)history.kind=J::Object;
    if(history.kind!=J::Object)return;
    auto& extra=root.At("hellforgeExpansion");
    for(const auto& entry:values.members){
        if(history.Find(entry.first))continue;
        history.At(entry.first)=J::MakeBool(true);
        if(!extra.Find(entry.first)&&!edited(entry.first))extra.At(entry.first)=entry.second;
    }
}
inline bool encode(const hfjson::Value& root,std::string& out){
    if(!valid(root)||archiveOnly(root))return false;
    const auto bytes=hfjson::Write(portable(root));
    if(bytes.empty()||bytes.size()>maxPayload)return false;
    std::string code(prefix);
    code.reserve(prefix.size()+((bytes.size()+2)/3)*4);
    for(std::size_t i=0;i<bytes.size();i+=3){
        const auto a=static_cast<unsigned char>(bytes[i]);
        const unsigned b=i+1<bytes.size()?static_cast<unsigned char>(bytes[i+1]):0;
        const unsigned c=i+2<bytes.size()?static_cast<unsigned char>(bytes[i+2]):0;
        code+=alphabet[a>>2];code+=alphabet[((a&3u)<<4)|(b>>4)];
        code+=i+1<bytes.size()?alphabet[((b&15u)<<2)|(c>>6)]:'=';
        code+=i+2<bytes.size()?alphabet[c&63u]:'=';
    }
    out=std::move(code);return true;
}
inline int digit(char c){const auto n=alphabet.find(c);return n==std::string_view::npos?-1:static_cast<int>(n);}
inline bool decode(std::string_view code,hfjson::Value& out){
    if(code.size()>maxCode||code.substr(0,prefix.size())!=prefix)return false;
    code.remove_prefix(prefix.size());
    if(code.empty()||code.size()%4)return false;
    std::string bytes;bytes.reserve((code.size()/4)*3);
    for(std::size_t i=0;i<code.size();i+=4){
        const int a=digit(code[i]),b=digit(code[i+1]),c=digit(code[i+2]),d=digit(code[i+3]);
        const bool last=i+4==code.size(),pad2=code[i+2]=='=',pad1=code[i+3]=='=';
        if(a<0||b<0||(!pad2&&c<0)||(!pad1&&d<0)||((pad1||pad2)&&!last))return false;
        if(pad2&&(!pad1||(b&15)))return false;
        if(!pad2&&pad1&&(c&3))return false;
        bytes+=static_cast<char>((a<<2)|(b>>4));
        if(!pad2)bytes+=static_cast<char>(((b&15)<<4)|(c>>2));
        if(!pad1)bytes+=static_cast<char>(((c&3)<<6)|d);
        if(bytes.size()>maxPayload)return false;
    }
    hfjson::Value root;std::string why;
    if(!hfjson::Parse(bytes,&root,&why)||!valid(root)||archiveOnly(root))return false;
    out=portable(root);return true;
}
}
