#include "../../src/mod_metadata.h"
#include <cassert>
int main(){
    using namespace hfe;
    hfjson::Value root;std::string why;
    assert(hfjson::Parse(R"({"schema":1,"mod_id":"a.mod","game_build":"25480438","items":{"a.mod:weapon":{"description":"Custom weapon","icon_rgba":"weapon.rgba","defaults":{"damage":150,"bad":"x"}}}})",&root,&why));
    ModMetadata m;
    assert(readModMetadata(root,"a.mod","25480438","a.mod:weapon",m));
    assert(m.description=="Custom weapon"&&m.icon=="weapon.rgba"&&m.defaults.size()==1&&m.defaults.at("damage")==150);
    assert(!readModMetadata(root,"other.mod","25480438","a.mod:weapon",m));
    assert(!readModMetadata(root,"a.mod","different","a.mod:weapon",m));
    assert(!readModMetadata(root,"a.mod","25480438","wrong",m));
    assert(!safeIconName("../weapon.rgba")&&!safeIconName("C:weapon.rgba")&&!safeIconName("a\\b.rgba")&&!safeIconName("image.png"));
    assert(safeIconName("custom-01.rgba"));
    assert(validModDefault(150,true,true,true,0,true,200));
    assert(!validModDefault(150,false,true,true,0,true,200));
    assert(!validModDefault(1.5,true,true,false,0,false,0));
    assert(!validModDefault(201,true,true,true,0,true,200));
    assert(boundedText("bad\nvalue",128).empty());
}
