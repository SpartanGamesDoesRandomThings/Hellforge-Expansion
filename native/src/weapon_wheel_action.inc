#include "weapon_wheel_action.h"
static const char* wheelStatus="Equip a weapon with extra ammo in a solo mission to detect the wheel.";
// Called only by the game-thread watcher. Retain numeric action indices,
// never game pointers for later dereference.
static bool sampleWeaponWheel(HfMod* mod,ULONGLONG now,bool& held,bool& pad,unsigned& directions){
    using Action=ammo_wheel::WheelAction;
    static Action action;
    static uintptr_t previous=0;
    static ULONGLONG retry=0;
    static bool ready=false;
    auto read=[](uintptr_t address,void* out,size_t bytes){return api->read(address,out,bytes)==0;};
    const char* build=api->build_id();
    size_t bytes=0;
    const auto base=api->module_base("game.dll",&bytes);
    uintptr_t input=0;
    if(!build||strcmp(build,"25480438")||!base||bytes<Action::ownerCell+sizeof input||
       !read(base+Action::ownerCell,&input,sizeof input)||!input){
        wheelStatus="Native weapon wheel input unavailable on this build.";
        ready=false;return false;
    }
    if(previous!=input){previous=input;ready=false;retry=0;}
    if(!ready){
        if(now<retry)return false;
        retry=now+5000;
        const auto resolve=hf_fn_EngineText(mod);
        ready=resolve&&action.discover(base,input,read,[&](uint32_t id){
            return reinterpret_cast<const char*>(resolve(id));
        });
        wheelStatus=ready?"Following the game's Open Weapon Wheel action.":
            "Open Weapon Wheel not detected. Check the game language and controls.";
        if(api->log)api->log(mod,"HFE native wheel: detected=%d open=%u up=%u down=%u",int(ready),action.open,action.up,action.down);
        if(!ready)return false;
    }
    if(!action.sample(input,read,held,pad,directions)){
        ready=false;wheelStatus="Native weapon wheel input unavailable.";return false;
    }
    return true;
}
