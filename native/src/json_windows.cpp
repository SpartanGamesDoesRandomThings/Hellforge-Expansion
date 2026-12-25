#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "json.h"

namespace hfjson {
std::wstring Wide(const std::string& text)
{
    std::wstring out(text.size() + 1, L'\0');
    int n = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, &out[0], (int)out.size());
    out.resize(n > 0 ? (size_t)n - 1 : 0);
    return out;
}

bool ReadFile(const std::wstring& path, std::string* text, std::string* why)
{
    std::string ignored;
    if (why == nullptr) why = &ignored;
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
    {
        DWORD error = GetLastError();
        *why = error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND ? "is missing" : "could not be opened";
        return false;
    }
    LARGE_INTEGER size;
    bool ok = GetFileSizeEx(file, &size) != 0;
    if (ok && size.QuadPart >= MAX_FILE_BYTES)
    {
        *why = "is " + std::to_string(size.QuadPart >> 20) + " MB, over the " + std::to_string(MAX_FILE_BYTES >> 20) + " MB the editor reads";
        CloseHandle(file);
        return false;
    }
    if (ok)
    {
        text->resize((size_t)size.QuadPart);
        DWORD read = 0;
        ok = size.QuadPart == 0 || (::ReadFile(file, &(*text)[0], (DWORD)size.QuadPart, &read, nullptr) && read == size.QuadPart);
    }
    CloseHandle(file);
    if (!ok) *why = "could not be read";
    return ok;
}

static bool replaceFile(const std::wstring& path, const std::string& text, bool durable)
{
    if (text.size() > MAXDWORD) return false;
    std::wstring temporary = path + L".ingame." + std::to_wstring(GetCurrentProcessId()) + L"." +
        std::to_wstring(GetCurrentThreadId()) + L".tmp";
    HANDLE file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    bool ok = WriteFile(file, text.data(), (DWORD)text.size(), &written, nullptr) && written == text.size() && (!durable || FlushFileBuffers(file));
    if (!CloseHandle(file)) ok = false;
    ok = ok && MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | (durable ? MOVEFILE_WRITE_THROUGH : 0));
    if (!ok) DeleteFileW(temporary.c_str());
    return ok;
}
bool WriteAtomically(const std::wstring& path, const std::string& text)
{
    return replaceFile(path, text, true);
}
bool WriteSnapshot(const std::wstring& path, const std::string& text)
{
    return replaceFile(path, text, false);
}
} // namespace hfjson
