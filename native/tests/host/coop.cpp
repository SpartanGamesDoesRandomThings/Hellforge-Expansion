// Use the shipping SDK layout and production reconciliation loop.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "../../sdk/hellforge_mod.h"
#include "../../src/spray_profiles.h"
static HfApi mock{},*api=&mock;
static HfMod* owner;
#include "../../src/coop_policy.h"
struct Native {bool Live()const{return true;}bool Stat()const{return false;}};
struct Field {
    unsigned type=HF_TYPE_U32;double low=0,high=1000;
    Native* native=nullptr;const char* key="health";
    int options=0,count=0;uint64_t ref=17;bool shared=false;
};
struct Option {double value;};
static std::vector<Option> options{{100},{250}};
static std::vector<Field> fields(1);
static std::map<std::string,int> lookup{{"health",0}};
static std::map<std::string,double> edits,desired,remaining;
static bool basicScalar(const Field& f){return f.type!=HF_TYPE_U64;}
static int stockAccess(const Native&,HfLiveValue&,const double*,bool){return 0;}
static HfField descriptor(const Field*){return {};}
static std::string identity(const Field& f){return f.key;}
static void prepareBrowser(){}
#include "../../src/coop.inc"
static std::map<uint64_t,coop::Row> table;
static unsigned mode=HF_STATS_OWN,writes=0,sends=0;
static double live=100;
static bool ready=true;
int main(){
    mock.size=sizeof mock;
    mock.stats_source=[](HfMod*){return mode;};
    mock.share_row=[](HfMod*,uint32_t i,uint64_t* key,void* data,uint32_t cap,uint32_t* bytes){
        if(i>=table.size())return 0;
        auto it=std::next(table.begin(),i);*key=it->first;*bytes=sizeof(coop::Row);
        assert(cap>=*bytes);memcpy(data,&it->second,*bytes);return 1;
    };
    mock.share_set=[](HfMod*,uint64_t key,const void* data,uint32_t bytes){
        ++sends;
        if(!bytes)table.erase(key);
        else {assert(bytes==sizeof(coop::Row));memcpy(&table[key],data,bytes);}
        return 0;
    };
    mock.get_live=[](HfMod*,HfRef,const HfField*,HfLiveValue*){return int(ready);};
    mock.set_live=[](HfMod*,HfRef,const HfField*,const HfValue* v,uint32_t){
        ++writes;live=v?v->number:100;return 1;
    };
    HfSession host{},guest{},solo{};host.role=HF_SESSION_HOST;guest.role=HF_SESSION_JOINER;
    edits["health"]=250;
    assert(coop::tick(host)&&table.size()==1);
    assert(coop::tick(host)&&sends==1);
    auto snapshot=table;
    edits.clear();assert(coop::tick(host)&&table.empty());
    table=snapshot;live=175;desired["health"]=edits["health"]=175;
    assert(coop::tick(guest)&&live==175&&!writes);
    syncedCopy=true;
    assert(!coop::tick(guest)&&live==250&&remaining==desired&&edits.empty());
    assert(!coop::tick(guest)&&writes==2);
    table.clear();assert(!coop::tick(guest)&&live==100);
    syncedCopy=false;mode=HF_STATS_HOST;table=snapshot;
    ready=false;assert(!coop::tick(guest)&&live==100);
    ready=true;assert(!coop::tick(guest)&&live==250);
    table.begin()->second.value=300;assert(!coop::tick(guest)&&live==300);
    fields[0].count=2;assert(!coop::tick(guest)&&live==100);
    fields[0].count=0;
    for(double bad:{-1.,1.5,1001.,std::nan("")}){
        table.begin()->second.value=bad;assert(!coop::tick(guest)&&live==100);
    }
    table=snapshot;table.begin()->second.version=2;assert(!coop::tick(guest)&&live==100);
    table=snapshot;table.begin()->second.type=HF_TYPE_U8;assert(!coop::tick(guest)&&live==100);
    table=snapshot;assert(!coop::tick(guest)&&live==250);
    mode=HF_STATS_OWN;assert(coop::tick(guest)&&live==100&&remaining.at("health")==175);
    mode=HF_STATS_HOST;assert(!coop::tick(guest)&&live==250);
    assert(coop::tick(solo)&&live==100&&desired.at("health")==175&&sends==2);
    table.clear();edits.clear();lookup.clear();
    for(int i=0;i<80;i++){
        auto id=std::to_string(i);lookup[id]=0;edits[id]=100;
    }
    assert(coop::tick(host)&&table.size()==64);
    assert(coop::tick(host)&&table.size()==80);
    edits.clear();assert(coop::tick(host)&&table.size()==16);
    assert(coop::tick(host)&&table.empty());
    mock.size=offsetof(HfApi,share_row);assert(!coop::tick(guest)&&live==100);
}
