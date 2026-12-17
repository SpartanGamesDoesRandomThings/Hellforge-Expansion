#include "../../src/preset_layout.h"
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
    // Use the same logical minimum and scaling as the live overlay.
    for(float width:{1080.f,1280.f,1320.f,1440.f,1920.f,2560.f,3440.f})
    for(float height:{720.f,900.f,1080.f,1440.f})for(float scale:{.75f,.85f,1.f}){
        const float zoom=std::min({scale,width/1320.f,height/1080.f});
        const float canvas=std::max(1320.f,width),offset=(width-canvas*zoom)/2;
        const auto layout=preset_layout::layout(24,canvas-48);
        auto check=[&](const auto& cells){
            float right=0;
            for(const auto& cell:cells){
                assert(cell.w>=80&&cell.x>=right+8);
                right=cell.x+cell.w;
                assert(offset+cell.x*zoom>=0&&offset+right*zoom<=width);
            }
            return right;
        };
        assert(check(layout.toolbar)<=canvas-24);
        assert(check(layout.row)+20<=layout.notes.x);
        assert(layout.notes.w>=316&&layout.notes.x+layout.notes.w<=canvas-24);
        assert(layout.row.front().w>=250&&layout.toolbar.front().w>=460);
    }
    using namespace preset_library;
    const auto localRoot=fs::absolute("session/Local"),realRoot=fs::absolute("profile/Local");
    const auto library=fs::path("HellForge Expansion Settings")/"Preset Library";
    assert(storageRoot(true,localRoot,realRoot,localRoot)==localRoot/library);
    assert(storageRoot(false,localRoot,realRoot,localRoot)==realRoot/library);
    assert(storageRoot(true,{},realRoot,localRoot)==localRoot/"presets");
    assert(storageRoot(true,{},realRoot,{}).empty());
    for(unsigned k:{1u,5u,9u,32u,49u,65u,97u,112u,135u,186u,256u,271u})assert(usableKey(k));
    for(unsigned k:{0u,27u,119u,120u,255u,272u,999u})assert(!usableKey(k));
    ShortcutEdges edges;
    std::map<unsigned,Group> groups={{65,{"A","B"}},{5,{"Mouse"}},{266,{"Pad"}},{999,{"invalid"}}};
    std::set<unsigned> held={65};
    auto press=[&](bool enabled){return edges.sample(groups,enabled,[&](unsigned key){
        assert(usableKey(key));return held.count(key)!=0;
    });};
    assert(!press(true)&&!press(true)); // already held at startup
    held.clear();assert(!press(true));
    held={65};assert(press(true)==65&&!press(true));
    held={5};assert(!press(false)&&!press(true)); // held through menu close
    held.clear();assert(!press(true));
    held={5};assert(press(true)==5);
    held={266};assert(press(true)==266);
    held={5,65};assert(!press(true)&&!press(true)); // simultaneous presses
    held.clear();assert(!press(false));
    held={65};assert(!press(true)&&!press(true)); // focus regain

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
