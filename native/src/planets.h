#pragma once
#include "json.h"
#include <filesystem>
#include <algorithm>
namespace planets {
using hfjson::Value;
static const int ids[]={
#include "planet_ids.inc"
};
static std::filesystem::path path;
static std::string original;
static Value plan;
static bool loaded=false;
static ULONGLONG refreshed=0;
static void locate(const char* folder){
    auto parent=std::filesystem::path(hfjson::Wide(folder)).parent_path();
    for(int i=0;i<12 && !parent.empty();i++){
        std::error_code ec;
        if(std::filesystem::is_regular_file(parent/L"hellforge-install.json",ec) ||
           std::filesystem::is_regular_file(parent/L"bts-install.json",ec)){
            path=parent/L"planet-modifiers.json";return;
        }
        auto up=parent.parent_path();if(up==parent)break;parent=up;
    }
}
static bool refresh(bool force){
    if(path.empty())return false;
    if(!force && GetTickCount64()-refreshed<1000)return loaded;
    refreshed=GetTickCount64();loaded=false;
    std::string raw,why;
    if(!hfjson::ReadFile(path.wstring(),&raw,&why) && why!="is missing")return false;
    Value next;
    if(raw.empty() && why=="is missing"){next.kind=Value::Object;next.At("planets").kind=Value::Array;}
    else if(!hfjson::Parse(raw,&next,&why)||!next.Find("planets",Value::Array))return false;
    std::set<int> unique;
    for(auto& r:next.At("planets").items){
        int id=(int)r.GetNumber("index",-1);
        if(id<0||!unique.insert(id).second||(r.Find("enemies")&&!r.Find("enemies",Value::Object)))return false;
    }
    plan=std::move(next); original=std::move(raw);loaded=true;return true;
}
#include "planet_owners.inc"
static constexpr unsigned frontBase=0xfffffff0u;
static std::map<int,int> owners;
static void updateOwners(){
    static ULONGLONG next=0;auto now=GetTickCount64();if(now<next)return;next=now+5000;
    owners.clear();if(path.empty())return;
    auto doc=[](const std::filesystem::path& file,Value& v){std::string raw,why;return hfjson::ReadFile(file.wstring(),&raw)&&hfjson::Parse(raw,&v,&why);};
    auto root=path.parent_path();Value launcher;doc(root/L"launcher-settings.json",launcher);
    auto war=launcher.GetString("war","hellforge");
    if(war=="frozen")owners=frozenOwners;
    if(war=="open"||war=="custom")owners=openOwners;
    if(war=="custom"&&refresh(false)){
        for(auto& row:plan.At("planets").items){auto faction=row.GetString("faction");int race=faction=="terminids"?2:faction=="automatons"?3:faction=="illuminate"?4:0;
            if(race)owners[(int)row.GetNumber("index",-1)]=race;}
    }
    if(war=="live"||war=="hellforge"){
        Value cache;const Value* src=&cache;std::filesystem::path file=root/L"live-war.json";
        if(war=="hellforge"){
            wchar_t env[512]{};auto n=GetEnvironmentVariableW(L"HELLFORGE_WAR_SERVER",env,512);
            auto server=n?std::filesystem::path(env).u8string():launcher.GetString("warServer","");
            if(!server.empty()&&server!="https://war.hf-mod.com"&&server!="https://war.hf-mod.com/")return;
            file=root/L"hellforge-war"/L"war.hf-mod.com-afdb4098ed34.json";
        }
        if(!doc(file,cache))return;if(war=="hellforge")src=cache.Find("snapshot");
        auto status=src?src->Find("status"):nullptr;auto rows=status?status->Find("planetStatus",Value::Array):nullptr;
        if(rows)for(auto& row:rows->items)owners[(int)row.GetNumber("index",-1)]=(int)row.GetNumber("owner",0);
    }
}
static int ownerOf(int planet){updateOwners();auto it=owners.find(planet);return it==owners.end()?0:it->second;}
static bool group(unsigned id){return id==UINT32_MAX||(id>frontBase&&id<=frontBase+4);}
static bool includes(unsigned id,unsigned planet){return id==UINT32_MAX||id==planet||(group(id)&&ownerOf(planet)==(int)(id-frontBase));}
static bool available(unsigned id){
    if(!group(id)||id==UINT32_MAX)return true;
    return std::any_of(std::begin(ids),std::end(ids),[id](int p){return includes(id,p);});
}
static int mode(const Value& row,const char* enemy){
    auto e=row.Find("enemies");auto s=e?e->GetString(enemy):"";
    return s=="none"?2:s=="surge"?1:0;
}
static int get(unsigned id,const char* key){
    if(!refresh(false))return -2;
    auto& rows=plan.At("planets").items;
    if(!group(id)){for(auto& row:rows)if(row.GetNumber("index")==id)return mode(row,key);return 0;}
    int expected=-2;std::map<int,int> changes;
    for(auto& row:rows)changes[(int)row.GetNumber("index")]=mode(row,key);
    for(int p:ids)if(includes(id,p)){int value=changes.count(p)?changes[p]:0;if(expected!=-2&&value!=expected)return -1;expected=value;}
    return expected;
}
static bool apply(unsigned id,const char* key,int v){
    if(!refresh(true)||!available(id))return false;
    auto candidate=plan;auto& rows=candidate.At("planets").items;
    for(auto i:ids){
        if(!includes(id,i))continue;
        auto it=std::find_if(rows.begin(),rows.end(),[i](auto& r){return r.GetNumber("index")==i;});
        if(it==rows.end()){
            if(!v)continue;
            rows.emplace_back();it=rows.end()-1;it->kind=Value::Object;it->At("index")=Value::MakeNumber(i,true);
        }
        auto& enemies=it->At("enemies");
        if(v)enemies.At(key)=Value::MakeString(v==1?"surge":"none");else enemies.Erase(key);
        if(enemies.members.size()>64)return false;
        if(enemies.members.empty())it->Erase("enemies");
        bool relevant=false;for(auto& x:it->members)if(x.first!="index" && x.first!="name")relevant=true;
        if(!relevant)rows.erase(it);
    }
    auto data=hfjson::Write(candidate);if(rows.size()>300||data.size()>256*1024)return false;
    std::string latest,why;
    if(!hfjson::ReadFile(path.wstring(),&latest,&why)&&why!="is missing")return false;
    if(latest!=original || !hfjson::WriteAtomically(path.wstring(),data))return false;
    loaded=false;return refresh(true);
}
}
