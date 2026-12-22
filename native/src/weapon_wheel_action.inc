#include "weapon_wheel_action.h"
static const char* wheelStatus="Equip a weapon with extra ammo in a solo mission to check the HUD.";

// Visibility and selection are independent. Failure to resolve a control
// must never hide an open wheel, and an input alone cannot show the column.
static void watchAmmoHud(HfMod* mod,bool foreground,ULONGLONG now){
    using namespace ammo_wheel;
    static WheelAction action;
    static DirectionEdge edge;
    static uintptr_t previousInput=0;
    static uint64_t previousSession=0;
    static uint32_t previousEntity=0;
    static unsigned previousSide=2;
    static ULONGLONG retry=0,started=0;
    static bool mapped=false;
    bool show=false,changed=false;
    {
        std::lock_guard<std::recursive_mutex> lock(editorMutex);
        const auto view=ammo_equipped_preview();
        const bool eligible=ammoDisplayScreen&&foreground&&!visible.load()&&!capturing.load()&&
            api->game_state(mod)==HF_STATE_MISSION&&view.available()&&view.session&&view.choices().size()>1;
        auto read=[](uintptr_t address,void* out,size_t bytes){return api->read(address,out,bytes)==0;};
        size_t bytes=0;
        const auto build=api->build_id();
        const uintptr_t base=eligible&&build&&!strcmp(build,"25480438")?api->module_base("game.dll",&bytes):0;
        const auto hud=readHudWheel(base,bytes,read);
        show=hud==HudWheel::open;
        changed=ammoDisplayVisible.exchange(show)!=show;
        if(eligible){
            if(hud==HudWheel::unavailable)++wheelStats.unavailable;
            if(hud==HudWheel::closed)++wheelStats.closed;
            wheelStatus=hud==HudWheel::unavailable?"Weapon wheel HUD unavailable on this build.":
                "Following the vanilla weapon wheel. No HFE binding required.";
        }
        if(changed&&show){started=now;++wheelStats.opens;}
        if(changed&&!show){
            wheelStats.lastDuration=unsigned(now-started);
            wheelStats.lastEnd=!eligible?"context_lost":hud==HudWheel::closed?"hud_closed":"hud_unavailable";
        }
        if(show)++wheelStats.frames;
        const unsigned side=view.extraSide;
        if(show)wheelStats.route=view.nativeFunctionType?"native_ammo":side==0?"left":side==1?"right":"no_free_side";
        // A real Magazine/ProgrammableAmmo selector already cycles extras
        // through ammo_tick. Only observe an otherwise unused direction here.
        if(!show||side>=2||view.nativeFunctionType){
            edge={};
        }else{
            if(previousSession!=view.session||previousEntity!=view.entity||previousSide!=side)edge={};
            previousSession=view.session;previousEntity=view.entity;previousSide=side;
            uintptr_t input=0;
            std::optional<bool> pressed;
            if(bytes>=WheelAction::ownerCell+sizeof input&&read(base+WheelAction::ownerCell,&input,sizeof input)&&input){
                if(input!=previousInput){previousInput=input;mapped=false;retry=0;edge={};}
                if(!mapped&&now>=retry){
                    retry=now+5000;
                    auto resolve=hf_fn_EngineText(mod);
                    mapped=resolve&&action.discover(base,input,read,[&](uint32_t id){
                        return reinterpret_cast<const char*>(resolve(id));
                    });
                }
                if(mapped)pressed=action.sample(input,read,side);
            }
            if(pressed)++wheelStats.actionReads;
            if(edge.update(pressed)){
                ++wheelStats.presses;
                auto list=view.choices();
                auto it=std::find_if(list.begin(),list.end(),[&](const auto& e){return e.key==view.current();});
                if(it!=list.end()&&ammo_request_extra({view.context(),list[(size_t(it-list.begin())+1)%list.size()]}))
                    ++wheelStats.queued;
            }
        }
    }
    if(changed)api->screen_show(mod,ammoDisplayScreen,show?1:0);
}
