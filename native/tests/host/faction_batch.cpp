#include "catalog.h"
#include "json.h"
#include "hellforge_mod.h"
#include "faction_batch.h"
#include "mission_uses.h"
#include "vehicle_links.h"
#include <cassert>
#include <iostream>
struct HfField {const char* component;unsigned build;uint16_t offset,size;unsigned type,line;};
#include "shodan_weapon_options.h"
struct Field {const catalog::Row* native;int count;unsigned type;double low,high;};
struct Draft {int index;double value;bool reset;};
struct Value {unsigned type;double number;};
struct HfLiveValue {Value base,now;};
static catalog::Catalog nativeCatalog;
static std::vector<Field> fields;
static std::map<std::string,int> lookup;
static std::map<std::string,double> desired,edits;
static std::map<std::string,Draft> pending;
static char message[256];
static std::string identity(const Field& f){return f.native->category+"|"+f.native->target+"|"+f.native->key;}
static bool readScalar(const Field& f,HfLiveValue& v){v.base={f.type,10};v.now={f.type,15};return true;}
static bool originalValue(const Field&,double& base,const HfLiveValue* v,bool ok){base=v->base.number;return ok;}
static bool validStageField(int i,double n){return n>=fields[i].low&&n<=fields[i].high;}
#include "faction_batch.inc"
int main(){
    using namespace faction_batch;
    std::string why;
    assert(catalog::Load(L"catalog",&nativeCatalog,&why));
    bool laser=false;int pairedPods=0;
    for(const auto& r:nativeCatalog.rows){
        if(r.target=="TD-110 Maelstrom / slot_3"&&vehicle_ui::sharedTargets(nativeCatalog,r).count("TD-110 Maelstrom / slot_4"))++pairedPods;
        if(r.object->name=="Orbital Laser"&&r.key=="stratagem.max_uses")laser=mission_uses::supported(r);
        if(r.key=="stratagem.cooldown")assert(!mission_uses::supported(r));
        Field f{&r,0,r.type,r.min,r.max};
        lookup.emplace(identity(f),int(fields.size()));fields.push_back(f);
    }
    assert(pairedPods>0);
    assert(laser&&mission_uses::encode(0)==4294967295.&&mission_uses::display(4294967295.)==0&&mission_uses::encode(3)==3);
    double n;
    assert(scale(5,5,true,0,100,n)&&n==3);
    assert(!scale(20,100,false,0,100,n)&&!scale(10,0,true,1,100,n));
    for(auto faction:{"terminids","automatons","illuminate"}){
        for(auto metric:{Spawn,Groups,Health,Speed,Damage,Standard,Durable}){
            pending.clear();desired.clear();
            stageFaction(faction,metric,20,false);
            std::cout<<title(metric)<<" "<<message<<std::endl;
            assert(!pending.empty());
            std::set<std::string> links;
            for(const auto& item:pending){
                auto& r=*fields[item.second.index].native;
                assert(r.object->faction==faction&&links.insert(r.link).second&&item.second.value==20);
                if(metric==Standard)assert(r.offset==4);
                if(metric==Durable)assert(r.offset==8);
                desired[item.first]=20;
            }
            if(metric==Damage){
                bool excluded=false;
                for(auto& row:nativeCatalog.rows)if(matches(row,faction,metric)){
                    for(auto alias:nativeCatalog.byLink.at(row.link)){
                        if(alias->object->category!="damage"&&alias->object->faction!=faction){
                            excluded=true;assert(!links.count(row.link));
                        }
                    }
                }
                assert(excluded);
            }
            if(metric==Spawn)assert(pending.size()==11u*(std::string(faction)=="terminids"?45:std::string(faction)=="automatons"?61:46));
            auto id=pending.begin()->first;
            pending.at(id).value=7;stageFaction(faction,metric,15,false);
            assert(pending.at(id).value==7);
            pending.clear();stageFaction(faction,metric,10,true);
            assert(pending.size()==desired.size()&&pending.at(id).reset);
        }
    }
    shodan_weapon_options::fill(nativeCatalog,{},[](const char* c,uint64_t id,unsigned off,unsigned,double& base){
        if(std::string(c)!="LoadoutEntryComponentData"||off!=4)return false;
        for(auto& r:nativeCatalog.rows)if(r.ref==id&&r.component==c){base=r.object->category=="primary"?1:3;return true;}
        return false;
    });
    int primary=0,secondary=0,support=0;
    for(const auto& r:nativeCatalog.rows){
        if(r.key=="shodan.weapon.slot"){
            assert(r.OptionOf(1)&&!r.OptionOf(2)&&r.OptionOf(3));
            assert(r.object->category=="primary"||r.object->category=="secondary");
            (r.object->category=="primary"?primary:secondary)++;
        }
        if(r.key=="shodan.weapon.one_handed"&&r.object->category=="support")++support;
    }
    std::cout<<"Armory "<<primary<<" / "<<secondary<<", support handling "<<support<<std::endl;
    assert(primary&&secondary&&support);
}
