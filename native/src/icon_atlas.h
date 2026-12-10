#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include <utility>
#include <set>

namespace icon_atlas {
struct Entry { int kind; std::string name; unsigned w,h,ch; std::size_t offset; bool visible; };
// Decode an entire atlas before publishing any entries. Invalid optional caches
// must never partially overwrite the bundled UI artwork.
inline bool parse(const std::string& bytes,std::vector<Entry>& result){
    if(bytes.size()<12 || bytes.compare(0,4,"HFIC")!=0)return false;
    const auto* p=reinterpret_cast<const unsigned char*>(bytes.data());
    auto u32=[&](std::size_t at){return std::uint32_t(p[at])|(std::uint32_t(p[at+1])<<8)|(std::uint32_t(p[at+2])<<16)|(std::uint32_t(p[at+3])<<24);};
    const auto version=u32(4),count=u32(8);
    if((version!=1&&version!=2)||!count||count>(bytes.size()-12)/7)return false;
    std::size_t at=12;
    std::vector<Entry> entries;
    std::set<std::pair<int,std::string>> seen;
    bool anyVisible=false;
    for(std::uint32_t i=0;i<count;++i){
        if(bytes.size()-at<2)return false;
        const int kind=p[at++];const unsigned len=p[at++];
        if(!len||bytes.size()-at<len+4+(version==2))return false;
        std::string name(bytes,at,len);at+=len;
        unsigned w=p[at]+256u*p[at+1],h=p[at+2]+256u*p[at+3];at+=4;
        const unsigned ch=version==2?p[at++]:1;
        if(!w||!h||w>1024||h>1024||(ch!=1&&ch!=4))return false;
        const std::size_t size=std::size_t(w)*h*ch;
        if(size>bytes.size()-at||!seen.emplace(kind,name).second)return false;
        bool visible=false;
        for(std::size_t j=ch-1;j<size;j+=ch)if(p[at+j]){visible=true;break;}
        entries.push_back({kind,std::move(name),w,h,ch,at,visible});
        anyVisible|=visible;
        at+=size;
    }
    if(at!=bytes.size()||!anyVisible)return false;
    result=std::move(entries);
    return true;
}
// Optional caches are layers, not alternatives. Publish stock first so a
// valid but partial local cache cannot hide stock-only or transparent entries.
template<class Read,class Publish>
inline void loadGameCaches(const std::wstring& stockPath,const std::wstring& localPath,Read read,Publish publish){
    std::string bytes;
    if(!stockPath.empty()&&stockPath!=localPath&&read(stockPath,&bytes))publish(bytes);
    if(!localPath.empty()&&read(localPath,&bytes))publish(bytes);
}
}
