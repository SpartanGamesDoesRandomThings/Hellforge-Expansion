#include "../../src/component_layout.h"
#include <cassert>
int main(){
    using namespace hfe;
    std::vector<ComponentSlot> slots={{4,0,0},{5,1,0},{},{}};
    assert(componentOffset(slots,192,64,5)==128);
    assert(componentOffset(slots,256,64,5)==128);
    assert(!componentOffset(slots,192,64,6));
    assert(!componentOffset(slots,193,64,5));
    slots[0].index=1;
    assert(!componentOffset(slots,192,64,5));
    slots[0]={5,0,0};
    assert(!componentOffset(slots,192,64,5));
    slots={{3,0,0},{4,1,0},{}};
    assert(componentOffset(slots,176,64,4)==112);
    assert(componentOffset(slots,72,12,4)==60);
    slots[1].pad=7;
    assert(!componentOffset(slots,176,64,4));
}
