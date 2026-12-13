#include "state.h"
#include "hellforge_mod.h"
#include "refresh.h"
#include "ship_action_trace.h"
#include "session_export.h"
#include <string.h>
#include <windows.h>
#include <mutex>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <string>
#include "vitals.inc"

static const uint64_t diver = UINT64_C(0x4D1C334D294DFA97);
static uint32_t avatar;
static SRWLOCK heldLock = SRWLOCK_INIT;
static HfWeaponEvent held;
static float elapsed;
extern std::atomic<bool> fpRequested;
void refreshCamera(HfMod*,uint32_t,bool);
std::atomic<bool> shipActionTraceRequested{};
static std::atomic<unsigned> shipTraceTrial{}, shipTraceGeneration{};
static std::mutex shipTraceMutex;
static shiptrace::Archive shipTraceArchive;
void startShipActionTrace(unsigned trial){
    if(!hfecapture::researchEnabled.load())return;
    shipTraceTrial=std::min(trial,2u);
    ++shipTraceGeneration;
    shipActionTraceRequested=true;
}
std::string exportShipActionTrace(){
    std::lock_guard<std::mutex> lock(shipTraceMutex);
    return shipTraceArchive.csv();
}
std::string shipActionTraceSummary(){
    std::lock_guard<std::mutex> lock(shipTraceMutex);
    return std::to_string(shipTraceArchive.samples())+" transitions retained (up to 8 captures).";
}
static std::atomic<bool> refreshNext{};
void refreshAppliedFields(){refreshNext=true;}
#include "diver_scale.inc"
static const uint16_t offsets[] = {
    offsetof(HfAvatar, direction_factor),
    offsetof(HfAvatar, aim),
    offsetof(HfAvatar, walk),
    offsetof(HfAvatar, jog),
    offsetof(HfAvatar, sprint),
    offsetof(HfAvatar, sprint_exhausted),
    offsetof(HfAvatar, crouch_aim),
    offsetof(HfAvatar, crouch_walk),
    offsetof(HfAvatar, crouch_jog),
    offsetof(HfAvatar, crouch_sprint),
    offsetof(HfAvatar, prone),
    offsetof(HfAvatar, swim),
    offsetof(HfAvatar, sprint_duration),
    offsetof(HfAvatar, recover_time_standing),
    offsetof(HfAvatar, recover_time_crouching),
    offsetof(HfAvatar, recover_time_prone),
    offsetof(HfAvatar, recover_delay),
    offsetof(HfAvatar, cost_jump),
    offsetof(HfAvatar, cost_dodge),
    offsetof(HfAvatar, cost_climb),
    offsetof(HfAvatar, cost_slide)
};
static Sample samples[sizeof(offsets)/sizeof(offsets[0])];
static HfFn_AvatarSettings settings;
static HfFn_EntityDescriptor descriptor;
static int resolved;
static int reported;

extern "C" void extended_config_tick(HfMod*, uint32_t, HfAvatar*);
extern "C" void ammo_weapon(const HfWeaponEvent*);
extern "C" void ammo_tick(HfMod*, uint32_t);
extern "C" void reload_assist(HfMod*,const HfWeaponEvent*);
extern "C" void extended_config_init(HfMod*);

void observeReloadItem(const HfWeaponEvent&);
static void weapon(HfMod *mod, const HfWeaponEvent *ev, void *user)
{
    AcquireSRWLockExclusive(&heldLock);
    held = *ev;
    observeReloadItem(*ev);
    ReleaseSRWLockExclusive(&heldLock);
}

/* Resolve the solo player's current avatar even while their hands are empty. */
static uint32_t solo_diver(HfMod* mod)
{
    HfSession session = {0};
    HF_API(mod)->session(mod,&session);
    HfPlayerManager* players = hf_global_PlayerManager(mod);
    HfFn_EntityOfNetwork resolve = hf_fn_EntityOfNetwork(mod);
    uint32_t count=0,network=0x7FFF,entity=0;
    if (session.role!=HF_SESSION_SOLO || !players || !resolve ||
        HF_API(mod)->read((uintptr_t)&players->count,&count,sizeof count) || count!=1 ||
        HF_API(mod)->read((uintptr_t)players+0x3A8,&network,sizeof network) || network==0x7FFF) return 0;
    resolve(&entity,network);
    return entity;
}

// Compare ordinary mission actions with the same inputs aboard the ship.
// The bundled SDK documents these read-only AvatarManager members for build
// 25480438. Do not infer an action ID, a restriction bit, or a writable gate.
static void trace_ship_actions(HfMod* mod, uint32_t phase)
{
    static shiptrace::Trace trace;
    static unsigned generation=0;
    if (!hfecapture::researchEnabled.load()||!shipActionTraceRequested.load()) { trace.stop(); return; }
    const unsigned requested=shipTraceGeneration.load();
    if (generation!=requested) {
        generation=requested;
        trace.stop();
        std::lock_guard<std::mutex> lock(shipTraceMutex);
        shipTraceArchive.begin(static_cast<shiptrace::Trial>(shipTraceTrial.load()),GetTickCount64());
    }
    if (trace.emitted>=shiptrace::Trace::limit) return;
    if (phase!=HF_STATE_SHIP && phase!=HF_STATE_MISSION) { trace.gap(); return; }
    const uint32_t entity=solo_diver(mod);
    auto* manager=hf_global_AvatarManager(mod);
    const auto* api=HF_API(mod);
    uint32_t count=0, context[3]{};
    uint64_t flags[2]{};
    const uintptr_t base=reinterpret_cast<uintptr_t>(manager);
    if (!entity || !manager ||
        api->read(base+offsetof(HfAvatarManager,simulated),&count,sizeof count) || count!=1 ||
        api->read(base+0x53E170u,context,sizeof context) || context[0]!=entity ||
        api->read(base+0x53E880u,flags,sizeof flags)) {
        trace.gap(); return;
    }
    const shiptrace::Sample sample{phase,entity,context[2],flags[0],flags[1]};
    if (trace.observe(sample)) {
        {
            std::lock_guard<std::mutex> lock(shipTraceMutex);
            shipTraceArchive.append(sample,GetTickCount64());
        }
        api->log(mod,"HFE ship movement trace %u: phase=%s action=%u flags=%016llx/%016llx",
            trace.emitted,phase==HF_STATE_SHIP?"ship":"mission",sample.action,
            static_cast<unsigned long long>(sample.flags0),
            static_cast<unsigned long long>(sample.flags1));
        if (trace.emitted==shiptrace::Trace::limit)
            api->log(mod,"HFE ship movement trace limit reached; start another labeled capture to rearm.");
    }
}

static void tick(HfMod *mod, float dt, void *user)
{
    AcquireSRWLockShared(&heldLock);
    HfWeaponEvent item = held;
    ReleaseSRWLockShared(&heldLock);
    ammo_weapon(&item);
    auto phase=HF_API(mod)->game_state(mod);
    trace_ship_actions(mod,phase);
    // The held-weapon event can outlive its avatar. Confirm the current solo
    // owner instead of allowing the cached event alone to authorize an override.
    const uint32_t ammoAvatar=phase==HF_STATE_MISSION?solo_diver(mod):0;
    ammo_tick(mod,ammoAvatar && item.avatar==ammoAvatar?ammoAvatar:0);
    static bool cameraWasOn=false;
    bool sizeCamera=scaleRequest.load()!=0;
    bool cameraOn=fpRequested.load()||sizeCamera;
    if(cameraOn || cameraWasOn)refreshCamera(mod,cameraOn&&(phase==HF_STATE_SHIP||phase==HF_STATE_MISSION)?solo_diver(mod):0,sizeCamera);
    cameraWasOn=cameraOn;
    elapsed += dt;
    if (!refreshNext.exchange(false) && elapsed < 0.25f && !tuning_changed()) return;
    elapsed = 0;
    uint32_t now=solo_diver(mod);
    if(hfecapture::researchEnabled.load()||hfecapture::editorOpen.load())observeHealth(mod,now);
    model_scale::tick(mod,now);
    if (!now) now=item.avatar;
    if (avatar!=now) { avatar=now;memset(samples,0,sizeof(samples)); }
    static int resolutionStatus=-1;
    auto resolution=[&](int status){
        if(resolutionStatus==status)return;
        resolutionStatus=status;
        const char* labels[]={"no avatar","descriptor unavailable","entity identity mismatch","private avatar unavailable","ready"};
        HF_API(mod)->log(mod,"Helldiver gameplay resolution: %s",labels[status]);
    };
    if (!avatar) { resolution(0);extended_config_tick(mod, 0, NULL); return; }
    if (!resolved) {
        settings = hf_fn_AvatarSettings(mod);
        descriptor = hf_fn_EntityDescriptor(mod);
        resolved = 1;
        if (!settings || !descriptor) HF_API(mod)->log(mod, "Movement refresh unavailable: SDK resolver missing.");
    }
    if (!descriptor) { resolution(1);extended_config_tick(mod, 0, NULL); return; }
    HfAvatarManager *manager = hf_global_AvatarManager(mod);

    uint8_t *entity = (uint8_t*)descriptor(avatar);
    uint64_t resource = 0;
    uint32_t instance = 0;
    if (entity && !HF_API(mod)->read((uintptr_t)entity, &resource, sizeof(resource)))
        HF_API(mod)->read((uintptr_t)entity + 8, &instance, sizeof(instance));
    if (resource != diver || instance != avatar) { resolution(2);extended_config_tick(mod, 0, NULL); memset(samples, 0, sizeof(samples)); return; }
    HfAvatar *copy = settings ? static_cast<HfAvatar*>(settings(entity)) : NULL;
    /* The reviewed SDK documents the first inline private record at this manager displacement.
       A shared template or another record is outside the scope of this refresh. */
    int is_private = manager && (uintptr_t)copy == (uintptr_t)manager + 0x547D24u;
    resolution(is_private && manager->simulated == 1 ? 4:3);
    extended_config_tick(mod, avatar, is_private && manager->simulated == 1 ? copy : NULL);
    reload_assist(mod,&item);
    if (!is_private || manager->simulated != 1) { memset(samples, 0, sizeof(samples)); return; }
    for (size_t i = 0; i < sizeof(samples)/sizeof(samples[0]); i++) {
        float* current=(float*)((uint8_t*)copy+offsets[i]);
        const HfField field = {"AvatarComponentData", 25480438, offsets[i], 4, HF_TYPE_F32, 0};
        HfLiveValue value{};
        if (!HF_API(mod)->get_live(mod, diver, &field, &value) || value.now.type!=HF_TYPE_F32 || !std::isfinite(value.now.number)) {
            samples[i].valid = 0;
            continue;
        }
        if (refresh_speed(&samples[i], (float)value.now.number, current) && !reported) {
            reported = 1;
            HF_API(mod)->log(mod, "Movement refresh: updated the active local avatar's private movement or stamina setting.");
        }
    }
}

int init_gameplay(const HfApi *api, HfMod *mod)
{
    if (api->version < 16 || strcmp(api->build_id(), "25480438") != 0) return 1;
    extended_config_init(mod);
    if (hf_on_weapon(mod, weapon, NULL, 0)) return 1;
    return hf_on_game_thread(mod, tick, NULL);
}
