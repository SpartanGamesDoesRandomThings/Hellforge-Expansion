#include "../../src/preset_library.h"
#include <cassert>
#include <fstream>
#include <map>

namespace fs = std::filesystem;
static void put(const fs::path& p, const char* bytes) {
    std::ofstream out(p); out << bytes; assert(out.good());
}
static std::string read(const fs::path& p) {
    std::ifstream in(p); return std::string(std::istreambuf_iterator<char>(in), {});
}
int main(int argc, char** argv) {
    assert(argc == 2);
    using namespace preset_library;
    assert(automaticName({})=="Preset 1");
    assert(automaticName({"PRESET 1.HD2RPRESET.JSON","Preset 3.hd2rpreset.json"})=="Preset 2");
    const Group order={"private/a","private/b","private/c"};
    assert(parseGroup("private/a")==Group{"private/a"});
    assert(parseGroup(serialize(order))==order);
    assert(parseGroup("|private/a|private/b||private/a|private/c|")==order);
    assert(cycle(order,"missing")==order);
    assert(cycle(order,"private/a")==Group({"private/b","private/c","private/a"}));
    assert(cycle(order,"private/b").front()=="private/c");
    assert(cycle(order,"private/c")==order);
    assert(cycle({"private/a"},"private/a")==Group{"private/a"});
    // Replay the reported switch from eight overrides to one unrelated
    // override, then to an intentionally empty preset and back again.
    struct Draft { int index; double value; bool reset; };
    std::map<std::string,double> active;
    std::map<std::string,Draft> next;
    for(int i=0;i<8;i++)active["A"+std::to_string(i)]=10+i;
    active["unknown"]=5;
    auto resolve=[](const std::string& key){return key=="unknown"?-1:key=="B"?8:key.back()-'0';};
    next["B"]={8,77,false};
    assert(stageMissing(active,next,resolve)==8&&next.size()==9);
    assert(!next.at("B").reset&&next.at("B").value==77);
    for(int i=0;i<8;i++)assert(next.at("A"+std::to_string(i)).reset);
    active={{"B",77}};
    next.clear();
    assert(canSwitch(0,0,false,true)&&stageMissing(active,next,resolve)==1&&next.at("B").reset);
    next.clear();active.clear();
    assert(stageMissing(active,next,resolve)==0);
    next["B"]={8,0,false};active["B"]=77;
    assert(stageMissing(active,next,resolve)==0&&!next.at("B").reset);
    assert(!canSwitch(0,0,true,true)&&!canSwitch(0,1,false,false)&&!canSwitch(0,0,false,false));
    assert(canSwitch(1,2,true,false));
    const auto root = fs::path(argv[1]) / "preset-library-test";
    const auto home = root / "settings" / "presets";
    const auto old = root / "Downloads" / "HellForge Expansion" / "Presets";
    fs::create_directories(old);
    fs::create_directories(home);
    put(old / "1.hd2rpreset.json", "old values");
    put(old / "2.HD2RPRESET.JSON", "second preset");
    put(old / "notes.txt", "not a preset");
    put(home / "1.hd2rpreset.json", "current values");
    fs::create_directory(old / "folder.hd2rpreset.json");
    const auto marker = fs::path(".downloads-migrated-v1");
    auto publish = [](const fs::path& from, const fs::path& to) {
        std::error_code ec;
        return fs::copy_file(from, to, ec) && !ec;
    };
    auto complete = [](const fs::path& marker) { put(marker, "migration complete\n"); return true; };
    // A failed migration is retryable and does not mark completion.
    assert(!preset_library::migrate(old, home, marker,
           [](const fs::path&, const fs::path&) { return false; }, complete));
    assert(!fs::exists(home / marker));
    assert(preset_library::migrate(old, home, marker, publish, complete));
    assert(fs::is_regular_file(home / marker));
    assert(read(home / marker) == "migration complete\n");
    assert(read(home / "1.hd2rpreset.json") == "current values");
    assert(read(old / "1.hd2rpreset.json") == "old values");
    assert(read(home / "2.HD2RPRESET.JSON") == "second preset");
    std::vector<fs::path> files;
    assert(preset_library::scan(home, files) && files.size() == 2);
    put(home / "3.hd2rpreset.json", "new");
    // Reopening uses the on-disk list, not previous in-memory state.
    files.clear();
    assert(preset_library::scan(home, files) && files.size() == 3);
    fs::rename(home / "2.HD2RPRESET.JSON", home / "renamed.hd2rpreset.json");
    fs::remove(home / "1.hd2rpreset.json");
    assert(preset_library::migrate(old, home, marker, publish, complete));
    assert(!fs::exists(home / "1.hd2rpreset.json"));
    assert(!fs::exists(home / "2.HD2RPRESET.JSON"));
    assert(preset_library::scan(home, files) && files.size() == 2);
    auto before = files;
    assert(!preset_library::scan(home / "3.hd2rpreset.json", files));
    assert(files == before);
    assert(!preset_library::scan({}, files) && files == before);
    assert(preset_library::scan(root / "missing", files) && files.empty());
    // A directory at a preset destination must not silently count as a migrated file.
    auto blocked = root / "blocked";
    fs::create_directories(blocked / "1.hd2rpreset.json");
    assert(!preset_library::migrate(old, blocked, marker, publish, complete));
    assert(!fs::exists(blocked / marker));
    fs::remove_all(root);
}
