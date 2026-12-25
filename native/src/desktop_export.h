#pragma once
#include <string_view>
namespace hfecapture {
// A paused export must never restart research to refresh a failed snapshot.
template<class Checkpoint,class Report>
bool readyForExport(bool active,bool pausedFailed,Checkpoint checkpoint,Report report){
    if(!active)return !pausedFailed;
    return checkpoint() && report();
}
inline bool desktopReportName(std::string_view name){
    return name=="session-events.json"||name=="expansion-report.json"||
           name=="discovery.json"||name=="catalog-inventory.json"||name=="research-values.jsonl";
}
inline bool desktopShardName(std::string_view name){
    if(name.size()<7||name.size()>80||name.substr(name.size()-5)!=".json")return false;
    const auto stem=name.substr(0,name.size()-5);
    const auto dash=stem.rfind('-');
    if(dash==std::string_view::npos||dash+1==stem.size())return false;
    for(char ch:stem)if(!((ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')||ch=='-'))return false;
    for(char ch:stem.substr(dash+1))if(ch<'0'||ch>'9')return false;
    return true;
}
}
