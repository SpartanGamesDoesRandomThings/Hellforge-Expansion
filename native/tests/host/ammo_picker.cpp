#include "../../src/wheel_lifetime.h"
#include "../../src/weapon_wheel_action.h"
#include "../../src/ammo_picker.h"
#include <cassert>
#include <iostream>
using namespace ammo_wheel;
#include "../../src/ammo_native_cycle.h"
#include <atomic>
#include <mutex>
using ULONGLONG=uint64_t;
struct HfMod {};
constexpr int HF_STATE_MISSION=4;
static WheelStats wheelStats;
static std::recursive_mutex editorMutex;
static std::atomic<bool> visible{},capturing{},ammoDisplayVisible{};
static int ammoDisplayScreen=9;
static EquippedPreview liveView;
EquippedPreview ammo_equipped_preview(){return liveView;}
static unsigned selections=0;
bool ammo_request_extra(const Request& req){
    assert(liveView.resolve(req));
    liveView.activeExtra=req.entry.projectile;++liveView.revision;
    ++selections;return true;
}
static auto hf_fn_EngineText(HfMod*){
    return +[](uint32_t id){assert(id==42);return reinterpret_cast<const uint8_t*>("WEAPON WHEEL LEFT");};
}
struct TestApi {
    static constexpr uintptr_t base=100,owner=200,hud=300;
    static constexpr unsigned index=2*97+19;
    uint8_t button=0,closed=1,built=1;
    bool input=true,shown=false;
    unsigned changes=0;
    const char* build_id(){return "25480438";}
    int game_state(HfMod*){return HF_STATE_MISSION;}
    uintptr_t module_base(const char*,size_t* size){*size=60000000;return base;}
    void screen_show(HfMod*,int id,int on){assert(id==ammoDisplayScreen);shown=on;++changes;}
    int read(uintptr_t addr,void* dst,size_t n){
        auto put=[&](auto x){assert(n==sizeof x);std::memcpy(dst,&x,n);return 0;};
        if(addr==base+hudCell)return put(hud);
        if(addr==hud+hudBuilt)return put(built);
        if(addr==hud+wheelClosed)return put(closed);
        if(!input)return 1;
        if(addr==base+WheelAction::ownerCell)return put(owner);
        if(addr==owner+686800){
            uint32_t h[]={owner+695128,0,256,UINT32_MAX,8};
            assert(n==sizeof h);std::memcpy(dst,h,n);return 0;
        }
        if(addr>=owner+695128&&addr<owner+695128+256*328){
            std::memset(dst,255,n);
            if(addr==owner+695128){
                uint32_t record[]={2*65536+19,1};
                std::memcpy(dst,record,sizeof record);
            }
            return 0;
        }
        if(addr==base+WheelAction::labels+4*index)return put(42u);
        if(addr==owner+808+32*index)return put(button);
        return 1;
    }
} host,*api=&host;
#include "../../src/weapon_wheel_action.inc"
static void checkNativeWheel(){
    auto& v=liveView;
    v.session=1;v.resource=2;v.entity=3;v.weapon="Stalwart";
    v.slots=decodeSlots(3,{16,34,36},[](uint32_t){return true;});
    v.extras=v.slots.extras([](uint32_t n){return std::to_string(n);});
    v.extraSide=freeAmmoSide(true,{0,2});
    assert(v.extraSide==0&&freeAmmoSide(true,{3,0})==1);
    assert(freeAmmoSide(true,{4,0})==2&&freeAmmoSide(true,{0,8})==2);
    assert(freeAmmoSide(true,{1,2})==2&&freeAmmoSide(false,{0,0})==2);
    uint64_t time=0;
    auto frame=[&](){watchAmmoHud(nullptr,true,time+=16);};
    host.button=1;frame();assert(!host.shown);
    host.closed=0;host.input=false;frame();assert(host.shown);
    for(int i=0;i<2000;++i)frame();
    assert(host.changes==1&&host.shown&&!selections);
    host.input=true;frame();assert(!selections);
    for(unsigned expected:{16u,34u,36u,0u}){
        host.button=0;frame();host.button=1;frame();frame();
        assert(v.activeExtra==expected&&host.shown);
    }
    assert(selections==4);
    v.nativeFunctionType=4;host.button=0;frame();host.button=1;frame();
    assert(selections==4); // no double advance over the game's ammo control
    host.closed=1;frame();assert(!host.shown&&host.changes==2);
    host.closed=2;frame();assert(!host.shown);
    host.closed=0;host.built=0;frame();assert(!host.shown);
    host.built=1;frame();assert(host.shown);
    watchAmmoHud(nullptr,false,time+1);assert(!host.shown);
    WheelAction duplicate;
    duplicate.add(1,"Weapon Wheel Left");duplicate.add(2,"Weapon Wheel Left");
    assert(!duplicate.mapped());
}
int main(){
    checkNativeWheel();
    EquippedPreview v;
    v.session=1;v.resource=2;v.revision=3;v.entity=4;v.weapon="Sample";
    v.slots=decodeSlots(3,{7,0,15},[](uint32_t){return true;});
    v.extras=v.slots.extras([](uint32_t n){return std::to_string(n);});
    Picker picker;
    auto start=[&](unsigned pad=0){assert(picker.open(v,pad));picker.rendered();};
    auto apply=[&](){picker.rendered();auto r=picker.finish(v,true);assert(r);return v.resolve(*r);};
    start();assert(!picker.finish(v,true));
    start();picker.navigate(v.context(),-.5f,0,{});assert(picker.rows(v).highlighted==0);
    picker.navigate(v.context(),-.5f,0,{});assert(apply()==7);
    assert(!picker.finish(v,true));
    start();picker.navigate(v.context(),1,0,{});assert(apply()==15);
    start();picker.navigate(v.context(),-3,0,{});assert(!picker.finish(v,true));
    start(2);picker.navigate(v.context(),0,2,{});assert(picker.rows(v).highlighted==0);
    picker.navigate(v.context(),0,0,{});picker.navigate(v.context(),0,2,{});
    picker.navigate(v.context(),0,2,{});assert(apply()==7);
    v.pendingExtra=15;start();assert(picker.rows(v).loading==2);
    picker.navigate(v.context(),0,0,0);assert(apply()==0);
    v.pendingExtra=0;
    for(int i=0;i<4;++i){
        start();picker.navigate(v.context(),0,0,2);
        if(i==0)++v.revision;
        if(i==1)++v.entity;
        if(i==2)++v.session;
        if(i==3)++v.resource;
        assert(!picker.finish(v,true));
    }
    start();picker.navigate(v.context(),0,0,2);assert(!picker.finish(v,false));
    start();picker.navigate(v.context(),0,0,1);picker.cancel();assert(!picker.finish(v,true));
    assert(picker.open(v,0));picker.navigate(v.context(),1,0,{});assert(!picker.finish(v,true));
    start();picker.navigate(v.context(),0,2,{});assert(!picker.finish(v,true)); // last change never drawn
    v.slots.enabled=0;assert(!picker.open(v,0));
    std::cout<<"Ammo menu navigation, release and cancellation passed.\n";
}
