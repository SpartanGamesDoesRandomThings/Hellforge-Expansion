// Platform-independent policy and dual-destination writer for a single immutable ZIP.
#pragma once
#include <string>
#include <atomic>
#include <filesystem>

namespace hfecapture {
// Both packaged profiles start in normal gameplay mode.
inline constexpr bool diagnosticsDefault=false;
inline std::atomic<bool> researchEnabled{diagnosticsDefault};
inline std::atomic<bool> editorOpen{false};
#if defined(HFE_DEV_CAPTURE) && HFE_DEV_CAPTURE
inline constexpr bool development=true;
#else
inline constexpr bool development=false;
#endif
inline constexpr size_t eventCapacity=development?8192:2048;
inline constexpr unsigned archiveIntervalMs=development?60000:120000;
inline constexpr const char* profile=development?"development":"stable";
inline constexpr size_t tailBytes=256*1024, totalTailBytes=8*1024*1024, maxLogs=64;
inline bool sessionLogName(const std::string& name){
    if(name=="modloader.log")return true;
    if(name.size()<=8||name.size()>180||name.compare(0,4,"mod-")||name.compare(name.size()-4,4,".log"))return false;
    for(unsigned char ch:name)if(!((ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||(ch>='0'&&ch<='9')||ch=='-'||ch=='_'||ch=='.'))return false;
    return true;
}
struct Copies {bool session=false,downloads=false;};
template<class Write>
Copies writeCopies(const std::filesystem::path& session,const std::filesystem::path& downloads,
                   const std::filesystem::path& filename,const std::string& bytes,Write write){
    Copies result;
    if(!session.empty())result.session=write(session/filename,bytes);
    if(!downloads.empty())result.downloads=write(downloads/filename,bytes);
    return result;
}
}
