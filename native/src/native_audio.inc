// Game-thread playback. The SDK checks the mapped globals for this game build.
// Event IDs and the default sound source come from HellForge's menu sound implementation.
struct MenuCue {const char* label;uint32_t event;uint32_t fallback;};
static const MenuCue menuCues[]={
    {"",0,0},
    {"Hover",hf_wwise_id("ui_armory_item_hover_select"),0},
    {"Select",hf_wwise_id("ui_generic_select"),0},
    {"Open menu",1010367601u,hf_wwise_id("ui_generic_popup_open")},
    {"Confirm",1787078535u,hf_wwise_id("ui_generic_select")},
    {"Back",230369812u,hf_wwise_id("ui_generic_back")},
    {"Close menu",230369812u,hf_wwise_id("ui_generic_popup_close")},
    {"Navigation",1010367601u,hf_wwise_id("ui_generic_select")}
};
static std::atomic<int> cueSource[8]={{0},{1},{2},{3},{4},{5},{6},{7}};
#ifdef _WIN32
#include "sample_audio.inc"
#endif
static std::atomic<int> audioState{0};
static const char* nativeAudioStatus(){
    switch(audioState.load()){
        case 1:return "Game audio accepted the event.";
        case 2:return "Event unavailable in the current audio bank.";
        case 3:return "Waiting for the game's audio world.";
        case 4:return "Game audio accepted the fallback event.";
        default:return "Select a sound to preview it using the game mix.";
    }
}
static void flushMenuAudio(HfMod* mod,float,void*){
#ifdef _WIN32
    cleanSamples();runnerAudioTick();
#endif
    int cue=playPending.exchange(0);
    if(cue<=0 || cue>=COUNT(menuCues))return;
    int action=cue;cue=cueSource[action].load();
#ifdef _WIN32
    if(!cueGain[action].load())return;
    if(cue>=COUNT(menuCues)){playSample(cue-COUNT(menuCues),cueGain[action].load());return;}
#endif
    if(cue<=0||cue>=COUNT(menuCues))return;
    static ULONGLONG last=0,missing[COUNT(menuCues)]={};
    static uint32_t previousState=0;
    auto state=api->game_state(mod);
    if(state!=previousState){std::fill(std::begin(missing),std::end(missing),0);previousState=state;}
    if(state!=HF_STATE_SHIP && state!=HF_STATE_MISSION){audioState=3;return;}
    auto now=GetTickCount64();
    if(now-last<45||now<missing[cue])return;
    auto table=hf_global_WwiseApi(mod);auto game=hf_global_Game(mod);
    using Post=uint64_t (*)(void*,uint32_t,void*,uint64_t);
    void* world=nullptr;Post post=nullptr;uint32_t source=0;
    if(!hf_fn_PlayLoadoutSound(mod)||!table||!game||
       api->read((uintptr_t)&table->post,&post,sizeof post)||!post||
       api->read((uintptr_t)&game->wwise_world,&world,sizeof world)||!world||
       api->read((uintptr_t)world+0x4148,&source,sizeof source)||!source){audioState=3;return;}
    last=now;const auto& mapping=menuCues[cue];auto object=(void*)(uintptr_t)source;
    if(post(world,mapping.event,object,0)){audioState=1;return;}
    if(mapping.fallback && post(world,mapping.fallback,object,0)){audioState=4;return;}
    missing[cue]=now+3000;audioState=2;
}
