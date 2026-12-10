#include "json.h"
#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
namespace fs=std::filesystem;
using Json=hfjson::Value;
struct Row{std::string category,target,key;};
struct Field{const Row* native;};
static std::string identity(const Field& f){return f.native->key;}
static fs::path sandbox,stockFolder;
static fs::path sandboxPresets(){return sandbox;}
static std::map<std::string,double> externalValues;
namespace hfjson{
bool WriteAtomically(const std::wstring& name,const std::string& content){
    return bool(std::ofstream(fs::path(name))<<content);
}
}
#include "../../src/external_reset.inc"
int main(int argc,char** argv){
    assert(argc==2);fs::path root=argv[1];sandbox=root/"presets";
    Row row{"helldiver","Helldiver","entity.health"};Field field{&row};
    assert(resetExternalValue(field,true)); // startup entry present only in the loader plan
    externalValues[row.key]=10000000;assert(resetExternalValue(field));
    std::string bytes,why;Json j;
    auto journal=root/"changes.json";
    assert(hfjson::ReadFile(journal.wstring(),&bytes));assert(hfjson::Parse(bytes,&j,&why));
    auto changes=j.Find("changes",Json::Array);assert(changes&&changes->items.size()==1&&changes->items[0].GetBool("remove"));
    auto other=changes->items.front();other.At("key")=Json::MakeString("another");j.At("changes").items.push_back(other);
    hfjson::WriteAtomically(journal.wstring(),hfjson::Write(j));assert(resetExternalValue(field));
    assert(hfjson::ReadFile(journal.wstring(),&bytes)&&hfjson::Parse(bytes,&j,&why)&&j.At("changes").items.size()==2);
    hfjson::WriteAtomically(journal.wstring(),"broken");assert(!resetExternalValue(field));
    assert(hfjson::ReadFile(journal.wstring(),&bytes)&&bytes=="broken");
    sandbox.clear();stockFolder=root/"editor";fs::create_directories(stockFolder);
    auto file=stockFolder/"mod-stats.json";
    hfjson::WriteAtomically(file.wstring(),R"({"helldiver":{"Helldiver":{"entity.health":10000000,"other":42}}})");
    assert(resetExternalValue(field));assert(hfjson::ReadFile(file.wstring(),&bytes)&&hfjson::Parse(bytes,&j,&why));
    auto& target=j.At("helldiver").At("Helldiver");assert(!target.Find(row.key)&&target.GetNumber("other")==42);
}
