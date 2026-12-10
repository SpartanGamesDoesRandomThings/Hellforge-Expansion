// Bounded snapshots of active HellForge text logs; refuse reparse points.
#pragma once
#include <windows.h>
#include <string>
#include <cstddef>
namespace hfecapture {
inline bool readLogTail(const std::wstring& path,size_t cap,std::string& out,bool& truncated, size_t* bytesRead = nullptr){
    if (bytesRead) *bytesRead = 0;
    out.clear();truncated=false;
    HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
        nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    BY_HANDLE_FILE_INFORMATION info{};LARGE_INTEGER size{},offset{};
    bool ok=GetFileInformationByHandle(file,&info)&&
        !(info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))&&
        GetFileSizeEx(file,&size)&&size.QuadPart>=0;
    if (ok) {
        const auto count = static_cast<size_t>(size.QuadPart > static_cast<LONGLONG>(cap) ? cap : size.QuadPart);
        truncated = size.QuadPart > static_cast<LONGLONG>(count);
        // Look one byte behind a clipped tail to distinguish a complete first line.
        const size_t lookbehind = truncated && count ? 1 : 0;
        const size_t requested = count + lookbehind;
        offset.QuadPart = size.QuadPart - static_cast<LONGLONG>(requested);
        ok = SetFilePointerEx(file, offset, nullptr, FILE_BEGIN) != 0;
        if (ok && requested) {
            out.resize(requested);
            DWORD got = 0;
            ok = ::ReadFile(file, out.data(), static_cast<DWORD>(requested), &got, nullptr) && got == requested;
            if (bytesRead) *bytesRead = got;
            if (ok && lookbehind) {
                const auto newline = out.find('\n');
                out.erase(0, newline == std::string::npos ? lookbehind : newline + 1);
            }
        }
    }
    CloseHandle(file);
    if (!ok) {
        out.clear();
        return false;
    }
    return true;
}
}
