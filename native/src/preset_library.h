#pragma once
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

namespace preset_library {
namespace fs = std::filesystem;

inline bool named(const fs::path& file) {
    auto name = file.filename().u8string();
    for (auto& c : name) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    const std::string suffix = ".hd2rpreset.json";
    return name.size() > suffix.size() &&
           name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// A missing directory is an empty library, but an inaccessible one is not.
inline bool scan(const fs::path& dir, std::vector<fs::path>& files) {
    if (dir.empty()) return false;
    std::error_code ec;
    std::vector<fs::path> next;
    if (fs::exists(dir, ec)) {
        for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
            if (it->is_regular_file(ec) && named(it->path())) next.push_back(it->path());
        }
    }
    if (ec) return false;
    std::sort(next.begin(), next.end());
    files.swap(next);
    return true;
}

// Copy only known HFE-owned libraries. Originals remain as rollback copies.
// Mark each completed source independently so deleted/renamed presets cannot
// reappear on a later launch. Failed migrations remain retryable.
template<class Publish, class Complete>
bool migrate(const fs::path& source, const fs::path& home,
             const fs::path& markerName, Publish publish, Complete complete) {
    if (source.empty() || home.empty() || source == home) return true;
    std::error_code ec;
    auto marker = home / markerName;
    if (fs::exists(marker, ec)) return !ec;
    if (ec) return false;
    if (!fs::exists(source, ec)) return !ec; // retry if source appears later
    if (ec) return false;
    std::vector<fs::path> files;
    if (!scan(source, files)) return false;
    fs::create_directories(home, ec);
    if (ec) return false;
    if (fs::equivalent(source, home, ec)) return true;
    if (ec) return false;
    for (const auto& file : files) {
        auto dest = home / file.filename();
        if (fs::exists(dest, ec)) {
            if (ec || !fs::is_regular_file(dest, ec) || ec) return false;
            continue;
        }
        if (ec || !publish(file, dest)) return false;
    }
    // A non-empty file survives copy-back implementations that omit empty dirs.
    // Use the caller\'s native atomic writer, including wide Windows paths.
    return complete(marker);
}
}
