#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <iostream>
#define COUNT(x) int(sizeof(x)/sizeof((x)[0]))
using ULONGLONG=unsigned long long;
struct HfMod {};
static int state=3,calls=0;
static constexpr int HF_STATE_SHIP=3,HF_STATE_MISSION=4;
static std::atomic<int> playPending{};
static ULONGLONG clockMs=1000;
static ULONGLONG GetTickCount64(){return clockMs;}
static uint32_t hf_wwise_id(const char* p){uint32_t h=2166136261u;while(*p)h=(h*16777619u)^(unsigned char)*p++;return h;}
static uint32_t accepted,lastEvent;
static uint64_t post(void*,uint32_t event,void*,uint64_t){++calls;lastEvent=event;return accepted==event;}
static struct Table {uint64_t (*post)(void*,uint32_t,void*,uint64_t);} table{::post};
static char world[0x4150];
static struct Game{void* wwise_world;} game{world};
static bool ready=true;
static Table* hf_global_WwiseApi(HfMod*){return ready?&table:nullptr;}
static Game* hf_global_Game(HfMod*){return &game;}
static bool hf_fn_PlayLoadoutSound(HfMod*){return ready;}
static struct Api{int game_state(HfMod*){return state;}int read(uintptr_t addr,void* dst,size_t n){memcpy(dst,(void*)addr,n);return 0;}} fixture,*api=&fixture;
#include "../../src/native_audio.inc"
static void emit(int cue,int elapsed=100){clockMs+=elapsed;playPending=cue;flushMenuAudio(nullptr,0,nullptr);}
int main(){
    uint32_t id=5;memcpy(world+0x4148,&id,4);
    accepted=menuCues[1].event;emit(1);assert(calls==1 && audioState==1);
    emit(1,1);assert(calls==1);
    accepted=menuCues[3].fallback;emit(3);assert(calls==3 && audioState==4 && lastEvent==accepted);
    accepted=0;emit(1);int previous=calls;assert(audioState==2);
    emit(1);assert(calls==previous);state=HF_STATE_MISSION;emit(1);assert(calls==previous+1);
    ready=false;previous=calls;emit(2);assert(calls==previous && audioState==3);
    std::cout<<"Audio dispatch, throttle, fallback, missing banks and unavailable SDK checks passed.\n";
}
