// Exercise real Win32 file I/O; never load the game or the game mod DLL.
#include <cstdio>
#include <cstdlib>
// Always report failures on stderr; CRT assertions can exit silently in CI.
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "Win32 I/O line %d: %s (last error %lu)\n", __LINE__, #expr, (unsigned long)GetLastError()); return 1; } } while (0)
#include <filesystem>
#include <string>
#include <windows.h>
#include "json.h"
#include "preset_library.h"
#include "session_log_windows.h"
int main(){
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/ (L"HFE CI "+std::to_wstring(GetCurrentProcessId())+L" \u00e9");
    CHECK(fs::create_directory(dir));
    auto file=dir/L"settings \u03a9.json";
    std::string read,why;hfjson::Value v;
    CHECK(hfjson::WriteAtomically(file.wstring(),"{\"value\":150}"));
    CHECK(hfjson::ReadFile(file.wstring(),&read,&why));
    CHECK(hfjson::Parse(read,&v,&why)&&v.GetNumber("value")==150);
    CHECK(hfjson::WriteAtomically(file.wstring(),"{\"value\":200}"));
    CHECK(hfjson::ReadFile(file.wstring(),&read,&why)&&hfjson::Parse(read,&v,&why)&&v.GetNumber("value")==200);
    HANDLE held=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    CHECK(held!=INVALID_HANDLE_VALUE);
    CHECK(!hfjson::WriteAtomically(file.wstring(),"{\"value\":999}"));
    CHECK(!hfjson::WriteSnapshot(file.wstring(),"blocked"));
    CloseHandle(held);
    CHECK(hfjson::ReadFile(file.wstring(),&read,&why)&&hfjson::Parse(read,&v,&why)&&v.GetNumber("value")==200);
    CHECK(!hfjson::ReadFile((dir/L"missing.json").wstring(),&read,&why));
    CHECK(hfjson::WriteSnapshot(file.wstring(),"snapshot"));
    CHECK(hfjson::ReadFile(file.wstring(),&read,&why)&&read=="snapshot");
    auto log=dir/L"modloader.log";CHECK(hfjson::WriteAtomically(log.wstring(),"first\nsecond\nthird\n"));
    bool truncated=false;
    size_t bytesRead=0;
    CHECK(hfecapture::readLogTail(log.wstring(),12,read,truncated,&bytesRead)&&truncated&&read=="third\n");
    CHECK(bytesRead==13);
    CHECK(hfecapture::readLogTail(log.wstring(),13,read,truncated)&&truncated&&read=="second\nthird\n");
    CHECK(hfecapture::readLogTail(log.wstring(),0,read,truncated)&&truncated&&read.empty());
    CHECK(hfecapture::readLogTail(log.wstring(),128,read,truncated)&&!truncated&&read=="first\nsecond\nthird\n");
    CHECK(!hfecapture::readLogTail(dir.wstring(),128,read,truncated));
    auto old = dir / L"old presets", home = dir / L"persistent presets";
    fs::create_directories(old);
    const auto preset = L"\u03a9.HD2RPRESET.JSON";
    CHECK(hfjson::WriteAtomically((old / preset).wstring(), "{\"name\":\"test\"}"));
    auto publish = [](const fs::path& from, const fs::path& to){
        std::string bytes;
        if(!hfjson::ReadFile(from.wstring(), &bytes)) return false;
        auto temp = to; temp += L".tmp";
        return hfjson::WriteAtomically(temp.wstring(), bytes) && MoveFileExW(temp.c_str(), to.c_str(), MOVEFILE_WRITE_THROUGH);
    };
    const auto marker = fs::path(L".migration-test");
    auto complete = [](const fs::path& path){ return hfjson::WriteAtomically(path.wstring(), "migration complete\n"); };
    CHECK(preset_library::migrate(old, home, marker, publish, complete));
    CHECK(fs::is_regular_file(home / marker));
    std::vector<fs::path> files;
    CHECK(preset_library::scan(home, files) && files.size() == 1);
    CHECK(hfjson::ReadFile(files.front().wstring(), &read) && read == "{\"name\":\"test\"}");
    fs::remove(files.front());
    CHECK(preset_library::migrate(old, home, marker, publish, complete));
    CHECK(preset_library::scan(home, files) && files.empty());
    CHECK(fs::exists(old / preset));
    fs::remove_all(dir);
}
