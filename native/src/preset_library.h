#pragma once
#include <algorithm>
#include <array>
#include <set>
#include <filesystem>
#include <string>
#include <vector>

namespace preset_library {
namespace fs = std::filesystem;
inline fs::path storageRoot(bool sandbox,const fs::path& local,const fs::path& profile,const fs::path& data){
    // Only the launcher's redirected LocalAppData is copied back in a sandbox.
    const auto& root=sandbox?local:profile;
    if(root.is_absolute())return root/L"HellForge Expansion Settings"/L"Preset Library";
    return data.is_absolute()?data/L"presets":fs::path{};
}

// Windows virtual keys 1..254 and the editor's 16 controller inputs.
// Escape cancels capture. F8 and F9 belong to the editor and Studio.
constexpr unsigned keyLimit=272;
constexpr bool usableKey(unsigned key){
    return (key>0&&key<255&&key!=27&&key!=119&&key!=120)||(key>=256&&key<keyLimit);
}
struct ShortcutEdges {
    std::array<bool,keyLimit> previous{};
    bool enabled=false;
    template<class Groups,class Down>
    unsigned sample(const Groups& groups,bool focused,Down down){
        std::array<bool,keyLimit> current{};
        unsigned pressed=0;
        bool ambiguous=false;
        for(const auto& entry:groups){
            unsigned key=entry.first;
            if(!usableKey(key))continue;
            current[key]=down(key);
            if(focused&&enabled&&current[key]&&!previous[key]){
                if(pressed)ambiguous=true;
                pressed=key;
            }
        }
        previous=current;
        enabled=focused;
        return ambiguous?0:pressed;
    }
};

inline bool named(const fs::path& file) {
    auto name = file.filename().u8string();
    for (auto& c : name) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    const std::string suffix = ".hd2rpreset.json";
    return name.size() > suffix.size() &&
           name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0;
}

inline std::string automaticName(const std::vector<fs::path>& files) {
    std::set<std::string> used;
    for (const auto& file : files) {
        auto name = file.filename().u8string();
        for (char& c : name) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        used.insert(name);
    }
    unsigned i = 1;
    while (used.count("preset " + std::to_string(i) + ".hd2rpreset.json")) ++i;
    return "Preset " + std::to_string(i);
}

// A pipe is illegal in Windows filenames. A single old token needs no migration.
using Group = std::vector<std::string>;
inline Group parseGroup(const std::string& raw) {
    Group group;
    for (size_t pos = 0; pos < raw.size();) {
        auto end = raw.find('|', pos);
        auto token = raw.substr(pos, end - pos);
        if (!token.empty() && std::find(group.begin(), group.end(), token) == group.end())
            group.push_back(token);
        if (end == std::string::npos) break;
        pos = end + 1;
    }
    return group;
}
inline std::string serialize(const Group& group) {
    std::string raw;
    for (const auto& token : group) {
        if (!raw.empty()) raw += '|';
        raw += token;
    }
    return raw;
}
inline Group cycle(Group group, const std::string& current) {
    auto it = std::find(group.begin(), group.end(), current);
    if (it != group.end()) std::rotate(group.begin(), it + 1, group.end());
    return group;
}

// A named preset is a full snapshot of the editor's tracked overrides.
// Unknown journal keys belong to other builds and must survive the switch.
template<class Values, class Drafts, class Resolve>
size_t stageMissing(const Values& active, Drafts& next, Resolve resolve) {
    size_t count = 0;
    for (const auto& item : active) {
        const auto& key = item.first;
        if (next.count(key)) continue;
        int index = resolve(key);
        if (index < 0) continue;
        next[key] = {index, 0, true};
        ++count;
    }
    return count;
}

// An unsupported import is never a request to restore defaults.
inline bool canSwitch(size_t matched, size_t skipped, bool archive, bool emptySnapshot) {
    return matched || (!skipped && !archive && emptySnapshot);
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
