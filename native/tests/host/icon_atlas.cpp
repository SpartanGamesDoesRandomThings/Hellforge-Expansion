#include "../../src/icon_atlas.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <map>
using namespace icon_atlas;
static void add(std::string& s,unsigned n){s+=char(n);}
static std::string atlas(unsigned version,unsigned count){
    std::string s="HFIC";
    for(unsigned n:{version,count})for(int i=0;i<4;++i)add(s,n>>(8*i));
    return s;
}
static void entry(std::string& s,unsigned version,unsigned kind,const std::string& name,unsigned alpha){
    add(s,kind);add(s,name.size());s+=name;
    for(unsigned n:{1,0,1,0})add(s,n);
    if(version==2){add(s,4);for(int i=0;i<3;++i)add(s,255);}
    add(s,alpha);
}
static void cacheLayers(){
    auto stock=atlas(2,3);entry(stock,2,0,"stock-only",100);entry(stock,2,0,"shared",110);entry(stock,2,0,"transparent-local",120);
    auto local=atlas(2,3);entry(local,2,0,"shared",200);entry(local,2,0,"transparent-local",0);entry(local,2,0,"local-only",210);
    std::map<std::wstring,std::string> files{{L"stock",stock},{L"local",local}};
    std::map<std::string,unsigned> pixels;
    unsigned reads=0;
    auto read=[&](const std::wstring& path,std::string* bytes){++reads;auto it=files.find(path);if(it==files.end())return false;*bytes=it->second;return true;};
    auto publish=[&](const std::string& bytes){std::vector<Entry> entries;if(!parse(bytes,entries))return false;for(const auto& e:entries)if(e.visible)pixels[e.name]=static_cast<unsigned char>(bytes[e.offset+e.ch-1]);return true;};
    loadGameCaches(L"stock",L"local",read,publish);
    assert(pixels.size()==4&&pixels.at("stock-only")==100&&pixels.at("shared")==200&&pixels.at("transparent-local")==120&&pixels.at("local-only")==210);
    pixels.clear();files[L"local"]=local.substr(0,local.size()-1);loadGameCaches(L"stock",L"local",read,publish);
    assert(pixels.size()==3&&pixels.at("shared")==110);
    pixels.clear();files[L"local"]=local;files.erase(L"stock");loadGameCaches(L"stock",L"local",read,publish);
    assert(pixels.size()==2&&pixels.at("shared")==200);
    pixels.clear();reads=0;loadGameCaches(L"local",L"local",read,publish);assert(reads==1&&pixels.size()==2);
    pixels.clear();files.erase(L"local");loadGameCaches(L"stock",L"local",read,publish);assert(pixels.empty());
}
int main(){
    cacheLayers();
    std::vector<Entry> out;
    auto a=atlas(2,2);
    entry(a,2,7,"terminids",255);entry(a,2,7,"blank",0);
    assert(parse(a,out)&&out.size()==2&&out[0].visible&&!out[1].visible);
    assert(static_cast<unsigned char>(a[out[0].offset+3])==255);
    auto truncated=a;truncated.pop_back();assert(!parse(truncated,out)&&out.size()==2);
    assert(!parse(a+"x",out));
    auto duplicate=atlas(2,2);entry(duplicate,2,7,"same",255);entry(duplicate,2,7,"same",255);
    assert(!parse(duplicate,out));
    auto blank=atlas(1,1);entry(blank,1,0,"blank",0);assert(!parse(blank,out));
    auto legacy=atlas(1,1);entry(legacy,1,0,"legacy",128);
    assert(parse(legacy,out)&&out.size()==1&&out[0].ch==1&&out[0].visible);
    assert(!parse(atlas(2,0),out));
    // Exercise the exact runtime parser against every bundled production atlas.
    for(const char* path:{"assets/weapon-pages.bin","assets/equipment-icons.bin",
                          "assets/booster-icons.bin","assets/faction-emblems.bin",
                          "assets/enemy-portraits.bin","assets/legacy-item-icons.bin"}){
        std::ifstream file(path,std::ios::binary);
        assert(file);
        const std::string bytes((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());
        assert(parse(bytes,out)&&!out.empty());
    }
}
