#pragma once
namespace war {
using hfjson::Value;
struct Effect {const char* key;int mode,id;const char* json;};
static const Effect defs[]={
#include "war_defs.inc"
};
static Value document;
static std::map<std::pair<int,std::string>,int> assignments;
static std::string original;
static ULONGLONG refreshed;
static bool loaded;
static std::filesystem::path file(){return planets::path.parent_path()/L"war-script.json";}
static bool refresh(bool force){
    if(planets::path.empty())return false;
    if(!force && GetTickCount64()-refreshed<1000)return loaded;
    refreshed=GetTickCount64();loaded=false;
    std::string raw,why;Value next;
    if(!hfjson::ReadFile(file().wstring(),&raw,&why)){
        if(why!="is missing")return false;
        next.kind=Value::Object;
    }else if(!hfjson::Parse(raw,&next,&why)||next.kind!=Value::Object)return false;
    auto effects=next.Find("effects");auto status=next.Find("status");
    if((effects && effects->kind!=Value::Array)||(status && status->kind!=Value::Object))return false;
    auto rows=status?status->Find("planetActiveEffects"):nullptr;
    if(rows && rows->kind!=Value::Array)return false;
    std::set<int> recognized;
    if(effects)for(auto& v:effects->items)for(auto& d:defs)if(v.GetNumber("id")==d.id){
        Value expected;hfjson::Parse(d.json,&expected,&why);
        if(!recognized.insert(d.id).second || hfjson::Write(v)!=hfjson::Write(expected))return false;
    }
    assignments.clear();
    if(rows)for(auto& r:rows->items)for(auto& d:defs)if(r.GetNumber("galacticEffectId")==d.id){
        if(!recognized.count(d.id)||!assignments.emplace(std::make_pair((int)r.GetNumber("index",-1),std::string(d.key)),d.mode).second)return false;
    }
    original=std::move(raw);document=std::move(next);return loaded=true;
}
static int one(int id,const char* key){
    auto it=assignments.find({id,key});return it==assignments.end()?0:it->second;
}
static int get(unsigned id,const char* key){
    if(!refresh(false))return -2;
    if(!planets::group(id))return one((int)id,key);
    int result=-2;
    for(int planet:planets::ids)if(planets::includes(id,planet)){int mode=one(planet,key);if(result!=-2&&mode!=result)return -1;result=mode;}
    return result;
}
static bool apply(unsigned id,const char* key,int mode){
    if(!refresh(true)||!planets::available(id))return false;
    auto next=document;next.At("effects");next.At("status");auto& rows=next.At("status").At("planetActiveEffects");
    if(rows.kind!=Value::Array){rows.kind=Value::Array;rows.members.clear();}
    auto& effects=next.At("effects");if(effects.kind!=Value::Array){effects.kind=Value::Array;effects.members.clear();}
    std::set<int> ids;
    const Effect* choice=nullptr;
    for(auto& d:defs)if(!strcmp(key,d.key)){ids.insert(d.id);if(mode==d.mode)choice=&d;}
    if(ids.empty() || (mode&&!choice))return false;
    rows.items.erase(std::remove_if(rows.items.begin(),rows.items.end(),[&](auto& r){
        return planets::includes(id,(unsigned)r.GetNumber("index"))&&ids.count((int)r.GetNumber("galacticEffectId"));
    }),rows.items.end());
    if(choice){
        for(int planet:planets::ids)if(planets::includes(id,planet)){
            Value r;r.kind=Value::Object;r.At("index")=Value::MakeNumber(planet,true);r.At("galacticEffectId")=Value::MakeNumber(choice->id,true);rows.items.push_back(r);}
    }
    // Reacquire nested members after adding root properties (Value stores members in a vector).
    auto& liveRows=next.At("status").At("planetActiveEffects").items;
    std::set<int> needed;for(auto& r:liveRows)needed.insert((int)r.GetNumber("galacticEffectId"));
    effects.items.erase(std::remove_if(effects.items.begin(),effects.items.end(),[&](auto& v){
        int i=(int)v.GetNumber("id");return ids.count(i)&&!needed.count(i);}),effects.items.end());
    if(choice && std::none_of(effects.items.begin(),effects.items.end(),[&](auto& v){return v.GetNumber("id")==choice->id;})){
        Value def;std::string why;if(!hfjson::Parse(choice->json,&def,&why))return false;effects.items.push_back(def);
    }
    std::string latest,why;if(!hfjson::ReadFile(file().wstring(),&latest,&why)&&why!="is missing")return false;
    if(latest!=original||!hfjson::WriteAtomically(file().wstring(),hfjson::Write(next)))return false;
    return refresh(true);
}
}
