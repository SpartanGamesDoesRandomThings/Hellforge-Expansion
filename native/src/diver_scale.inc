// The game-thread model refresh is independent of the first-person camera.
#include "diver_scale.h"
static std::atomic<uint64_t> scaleRequest{};
static std::atomic<int> scaleStatus{};
void queueDiverScale(float value,bool reset){
    if(!diver_scale::valid(value))return;
    auto old=scaleRequest.load();
    while(!scaleRequest.compare_exchange_weak(old,diver_scale::nextRequest(old,value,reset))){}
    scaleStatus=1;
    refreshAppliedFields();
}
const char* diverScaleStatus(){
    static const char* const descriptions[]={"Model scale: no live request","Model scale: waiting for local model",
        "Model scale: SDK unavailable","Model scale: waiting for root readback",
        "Model scale: confirmed","Model scale: changed by game or another mod; Apply to retry",
        "Model scale: template differs; no model edit","Model scale: waiting until dismounted","Model scale: reset released; replacement model uses template"};
    return descriptions[scaleStatus.load()];
}
namespace model_scale {
static diver_scale::Plan plan;
static HfFn_EntityDescriptor describe;
static HfFn_UnitSettings settings;
static HfFn_UnitAlive alive;
static HfFn_UnitResourceName resource;
static HfFn_UnitFromHandle from;
static HfFn_UnitNumSceneGraphItems nodes;
static HfFn_UnitLocalScale get;
static HfFn_UnitSetLocalScale set;
static ULONGLONG nextResolve=0;
template<class T> bool read(HfMod* mod,uintptr_t address,T& value){
    return address && HF_API(mod)->read(address,&value,sizeof value)==0;
}
static uint32_t handle(HfMod* mod,uint32_t index){
    // Descriptor documents a registry index, not a generation-bearing handle.
    auto registry=hf_global_UnitRegistry(mod);uint32_t count=0;uintptr_t generations=0;uint8_t generation=0;
    if(!registry||index>0x3fffffu||!read(mod,uintptr_t(&registry->count),count)||index>=count||
       !read(mod,uintptr_t(&registry->generations),generations)||!generations||
       !read(mod,generations+index,generation))return 0;
    return index|(uint32_t(generation)<<22);
}
static void tick(HfMod* mod,uint32_t entity){
    auto request=scaleRequest.load();if(!request)return;
    auto api=HF_API(mod);HfSession session{};api->session(mod,&session);
    auto phase=api->game_state(mod);
    if(session.role!=HF_SESSION_SOLO||!entity||(phase!=HF_STATE_SHIP&&phase!=HF_STATE_MISSION)){
        scaleStatus=1;return;
    }
    const auto now=GetTickCount64();
    if(!describe||!settings||!alive||!resource||!from||!nodes||!get||!set){
        if(now<nextResolve){scaleStatus=2;return;}
        nextResolve=now+5000;
        describe=hf_fn_EntityDescriptor(mod);settings=hf_fn_UnitSettings(mod);
        alive=hf_fn_UnitAlive(mod);resource=hf_fn_UnitResourceName(mod);from=hf_fn_UnitFromHandle(mod);
        nodes=hf_fn_UnitNumSceneGraphItems(mod);get=hf_fn_UnitLocalScale(mod);set=hf_fn_UnitSetLocalScale(mod);
        if((!describe||!settings||!alive||!resource||!from||!nodes||!get||!set) && scaleStatus.exchange(2)!=2)
            api->log(mod,"Live Helldiver model scale: required named SDK functions unavailable; template retained.");
    }
    if(!describe||!settings||!alive||!resource||!from||!nodes||!get||!set){scaleStatus=2;return;}
    auto desc=describe(entity);uint64_t kind=0,unitResource=0;uint32_t ids[2]{},authority=0;
    if(!desc||!read(mod,uintptr_t(desc),kind)||kind!=diver||!read(mod,uintptr_t(desc)+8,ids)||ids[0]!=entity||
       !read(mod,uintptr_t(desc)+0x14,authority)||!(authority&1)){
        scaleStatus=1;return;
    }
    auto unit=handle(mod,ids[1]);auto record=settings(desc);
    if(!record||!read(mod,uintptr_t(record)+offsetof(HfUnit,unit),unitResource)||!unitResource||
       !unit||!alive(unit)||resource(unit)!=unitResource||!nodes(unit)){
        scaleStatus=1;return;
    }
    auto object=from(unit);uintptr_t parent=0;
    // SDK-reviewed WorldLinkUnit parent, also used by the existing camera.
    if(!object||!read(mod,uintptr_t(object)+0x1D0,parent)){scaleStatus=1;return;}
    if(parent){scaleStatus=7;return;}
    float target=std::fabs(diver_scale::requestValue(request));
    HfField field{"UnitComponentData",25480438,offsetof(HfUnit,scale_min),4,HF_TYPE_F32,0};
    HfLiveValue live{};
    if(!api->get_live(mod,diver,&field,&live)){scaleStatus=1;return;}
    if(!diver_scale::same(float(live.now.number),target)){scaleStatus=6;return;}
    float current[3];auto axes=get(unit,0);
    if(!axes||!read(mod,uintptr_t(axes),current)){scaleStatus=1;return;}
    auto decision=plan.observe(request,unit,entity,current);
    using D=diver_scale::Decision;
    if(decision==D::Write){
        if(scaleRequest.load()!=request)return;
        float uniform[3]={target,target,target};
        // Named engine setter marks the scene graph dirty; no direct memory writes or hooks.
        set(unit,0,uniform);scaleStatus=3;
    }else if(decision==D::Confirmed){
        if(scaleStatus.exchange(4)!=4)api->log(mod,"Live Helldiver model scale confirmed by root readback.");
    }else if(decision==D::Released){
        scaleStatus=8;
    }else if(decision==D::Conflict){
        if(scaleStatus.exchange(5)!=5)api->log(mod,"Live Helldiver model scale no longer matches; not fighting the engine.");
    }else scaleStatus=1;
}
}
