// On-foot camera preview. The engine owns the camera; modify only its eligible local submissions.
#include "camera_size.h"
namespace camera {
HfFn_UnitSetLocalPose original;
HfFn_UnitAlive alive;
HfFn_UnitResourceName resource;
HfFn_UnitNodeWorldPosition position;
HfFn_UnitNode nodeOf;
HfFn_UnitHasNode hasNode;
HfFn_MainWorld mainWorld;
uint32_t headNames[8], headNode, diverUnit;
HfFn_UnitFromHandle unitFrom;
bool warnedHead=false, headReady=false;
bool requested=false, attempted=false, sizeTracking=false, scaleKnown=false;
bool poseHookTried=false, positionHookTried=false;
ULONGLONG nextResolve=0;
float modelScale=1.f;
camera_size::Chase chase;
thread_local bool submitting=false;
struct Submission { Submission(){submitting=true;} ~Submission(){submitting=false;} };
float forward=0.24f,height=0;
int vehicleMask=0;
constexpr int allVehiclesBit=16;
bool alignBody=false, missionView=false;
uintptr_t lastMount=0;
float heading[2]={0,0};
// Catalog entity resource IDs. Unknown seats and attachments defer to the game.
int vehicleGroup(uint64_t kind){
    switch(kind){
    case 0x0DF7E312F561F8B9ULL:case 0xCC21C7FFD3EBEFB9ULL:case 0x9B2140378640432EULL:
    case 0x2D85BFE3D8717FE5ULL:case 0xE9CD1D0D118886AFULL:return 1;
    case 0x16474112801385B6ULL:case 0xB0C9FAF4AF8903F9ULL:
    case 0xD58AE6A04EDB10DEULL:case 0x1FA1F596769225C2ULL:return 2;
    case 0x79E4B3D2DA5E45E3ULL:case 0xA526DC7D89FF696DULL:
    case 0x824B7E0C4C879EB5ULL:case 0xE5F64DCC3BFE9DD1ULL:
    case 0x0736BEE2D6328726ULL:case 0x65489809A8181B96ULL:return 4;
    case 0x9872EEB31A5F88FDULL:return 8;
    default:return 0;
    }
}
// -1 is an invalid or incomplete attachment chain, 0 a valid unknown mount.
// A known vehicle can be reached through an intermediate seat unit.
int mountGroup(uintptr_t object){
    uintptr_t seen[6]{};
    for(unsigned depth=0;object && depth<6;++depth){
        for(unsigned i=0;i<depth;++i)if(seen[i]==object)return -1;
        seen[depth]=object;
        uint32_t handle=0;
        if(!read(object+8,handle)||!handle||!alive(handle)||unitFrom(handle)!=(void*)object)return -1;
        if(int group=vehicleGroup(resource(handle)))return group;
        if(!read(object+0x1D0,object))return -1;
        if(!object)return 0;
    }
    return -1;
}
bool mountAllowed(int group,int mask,bool mission){
    if(group<0)return false;
    if(group>0)return (mask&(group|allVehiclesBit))!=0;
    // Unknown mission attachments are explicitly opt-in. Ship terminals
    // and other unidentified ship links must retain their native camera.
    return mission && (mask&allVehiclesBit)!=0;
}
// Independent horizontal and vertical controls: looking down must not
// drive the camera backward/down into a helmet or cancel its eye height.
// Retain the previous horizontal heading at the vertical singularity.
bool eyeTarget(const float head[3],const float axis[3],float out[3]){
    for(int i=0;i<3;++i)if(!std::isfinite(head[i])||!std::isfinite(axis[i]))return false;
    float len=std::hypot(axis[0],axis[1]);
    if(len>.001f){heading[0]=axis[0]/len;heading[1]=axis[1]/len;}
    out[0]=head[0]+heading[0]*forward*modelScale;
    out[1]=head[1]+heading[1]*forward*modelScale;
    out[2]=head[2]+height*modelScale;
    return true;
}
// Rotate the upright root only about world up. Preserve translation and scale.
bool faceView(float* root,const float* axis){
    if(!(root[8]>.70f))return false;
    float length=std::hypot(root[3],root[4])*std::hypot(axis[0],axis[1]);
    if(!(length>.06f))return false;
    float cosine=(root[3]*axis[0]+root[4]*axis[1])/length;
    float sine=(root[3]*axis[1]-root[4]*axis[0])/length;
    if(!std::isfinite(cosine)||!std::isfinite(sine)||cosine>.99995f)return false;
    for(int i=0;i<9;i+=3){float x=root[i],y=root[i+1];root[i]=cosine*x-sine*y;root[i+1]=sine*x+cosine*y;}
    return true;
}
std::atomic<DWORD> gameThread{};
bool observed=false,candidateLogged=false;
std::atomic<int> status{};

HfFn_UnitNumCameras countCameras;
HfFn_UnitLocalPose localPose;
HfFn_UnitLocalScale localScale;
HfFn_UnitSetLocalPosition originalPosition;
HfUnitRegistry* registry;
uint32_t lastCamera=0;
ULONGLONG blendStart=0,nextSearch=0;
uint32_t cachedCamera=0;
HfFn_UpdateUnit updateUnit;
HfFn_UnitSetLocalPose setLocalPose;
uintptr_t activeWorld=0,activeBody=0;
uint32_t activeEntity=0,activePhase=0;

void resetTracking(){
    gameThread=0;lastCamera=cachedCamera=diverUnit=headNode=0;
    lastMount=0;nextSearch=blendStart=0;heading[0]=heading[1]=0;
    observed=headReady=warnedHead=scaleKnown=candidateLogged=false;
    modelScale=1.f;chase.clear();
    activeWorld=activeBody=0;activeEntity=activePhase=0;
}
bool syncContext(uint32_t phase,uintptr_t world,uint32_t entity,uint32_t unit,uintptr_t body){
    if(activePhase==phase&&activeWorld==world&&activeEntity==entity&&diverUnit==unit&&activeBody==body)return false;
    resetTracking();
    activePhase=phase;activeWorld=world;activeEntity=entity;diverUnit=unit;activeBody=body;
    return true;
}
void waiting(int stage,const char* reason){
    const bool wasActive=activeWorld!=0||observed;
    resetTracking();
    const int before=status.exchange(stage);
    if(wasActive||before!=stage)api->log(owner,"HFE camera: %s",reason);
}
void loseCamera(){
    lastCamera=cachedCamera=0;blendStart=0;lastMount=0;
    heading[0]=heading[1]=0;observed=false;
    if(status==5||status==7)status=4;
}
// MainWorld publishes the world-unit array and the last rendered pose on this SDK build.
uint32_t renderedCamera(uintptr_t world){
    uint32_t count=0;uintptr_t units=0;float rendered[3];
    if(!read(world+0x2305B8,count)||count>100000||!read(world+0x2305C0,units)||!units||
       !read(world+0x230920+48,rendered))return 0;
    uint32_t best=0;float distance=1;
    for(uint32_t i=0;i<count;++i){
        uintptr_t obj=0;uint32_t handle=0;
        if(!read(units+i*sizeof(uintptr_t),obj)||!obj||!read(obj+8,handle)||!handle||unitFrom(handle)!=(void*)obj)continue;
        if(!alive(handle)||handle==diverUnit)continue;
        uintptr_t parent=0;if(!read(obj+0x1D0,parent)||parent)continue;
        if(resource(handle)!=UINT64_C(0x465f4895f3dc98d1) && (!countCameras||!countCameras(handle)))continue;
        float pos[3];auto ptr=position(handle,0);if(!ptr||!read(uintptr_t(ptr),pos))continue;
        float sq=0;for(int k=0;k<3;++k){float delta=pos[k]-rendered[k];sq+=delta*delta;}
        if(sq<distance){best=handle;distance=sq;}
    }
    return best;
}

void resolveUnitApi(HfMod* mod){
    auto engine=hf_global_EngineApi(mod);
    uintptr_t table=0,anchor=0;
    if(!engine || !position || !read(uintptr_t(&engine->unit),table) || !table ||
       !read(table+0x88,anchor) || anchor!=uintptr_t(position))return;
    // The SDK documents these Unit methods on build 25480438. Earlier
    // loaders may expose the table before publishing each individual name.
    if(!localPose)read(table+0x18,localPose);
    if(!localScale)read(table+0x10,localScale);
    if(!countCameras)read(table+0x6A0,countCameras);
    if(!alive)read(table+0x720,alive);
    if(!resource)read(table+0x750,resource);
    if(!nodeOf)read(table+0x6D8,nodeOf);
    if(!hasNode)read(table+0x6D0,hasNode);
}
bool cameraEye(uint32_t unit,int32_t node,const float input[3],const float forwardAxis[3],float out[3])
{
    if(node || !fpRequested.load() || gameThread.load()!=GetCurrentThreadId() ||
       !unit || unit==diverUnit || !alive || !resource || !position || !unitFrom || !mainWorld ||
       !alive(unit) || !alive(diverUnit))return false;
    if(resource(unit)!=UINT64_C(0x465f4895f3dc98d1) && (!countCameras || !countCameras(unit)))return false;
    uintptr_t body=uintptr_t(unitFrom(diverUnit)), parent=0;
    // WorldLinkUnit stores the parent at +0x1D0 on target build 25480438.
    if(!body || !read(body+0x1D0,parent))return false;
    // Head is in world space. Never submit it to a parent-relative rig,
    // including the on-foot transition after leaving a vehicle.
    uintptr_t camObject=uintptr_t(unitFrom(unit)),camParent=0;
    if(!camObject || !read(camObject+0x1D0,camParent) || camParent ||
       (parent && (!vehicleMask || !mountAllowed(mountGroup(parent),vehicleMask,missionView)))){
        // An unrelated linked camera may also submit a pose this frame.
        // It must not invalidate the active on-foot camera.
        if(unit==lastCamera||unit==cachedCamera){loseCamera();status=6;}
        return false;
    }
    if(lastMount!=parent){lastCamera=0;heading[0]=heading[1]=0;lastMount=parent;}
    float head[3], old[3], rendered[3];
    auto world=uintptr_t(mainWorld());
    auto eye=position(diverUnit,headNode), cam=position(unit,0);
    if(!world || !eye || !cam || api->read(uintptr_t(eye),head,sizeof head) ||
       api->read(uintptr_t(cam),old,sizeof old) ||
       api->read(world+0x230920+12*sizeof(float),rendered,sizeof rendered))return false;
    float cameraDistance=0,headDistance=0;
    for(unsigned i=0;i<3;++i){
        if(!std::isfinite(old[i])||!std::isfinite(rendered[i])||!std::isfinite(head[i])||!std::isfinite(input[i]))return false;
        float a=old[i]-rendered[i], b=head[i]-input[i];
        cameraDistance+=a*a;headDistance+=b*b;
    }
    // The last render is one frame behind. After acquisition it can be the
    // eye pose while the engine is already submitting the next chase pose.
    float reach=5.f*std::max(1.f,modelScale);
    float limit=parent?400.f:reach*reach;
    if(!((unit==lastCamera || cameraDistance<1) && headDistance<limit)){
        if(unit==lastCamera && headDistance>=limit){loseCamera();status=6;}
        return false;
    }
    auto now=GetTickCount64();
    if(lastCamera!=unit){lastCamera=unit;blendStart=now;heading[0]=heading[1]=0;}
    float target[3];
    if(!eyeTarget(head,forwardAxis,target))return false;
    float weight=std::min(1.f,float(now-blendStart)/120.f);
    for(unsigned i=0;i<3;++i)out[i]=input[i]+weight*(target[i]-input[i]);
    status=parent?7:5;
    if(!observed){observed=true;api->log(owner,"First-person camera pose applied.");}
    return true;
}
// Third-person uses only native submissions, not the per-frame FPV fallback.
bool cameraChase(uint32_t unit,int32_t node,const float input[3],float out[3]){
    if(node||!sizeTracking||!scaleKnown||fpRequested.load()||gameThread.load()!=GetCurrentThreadId()||
       !unit||unit==diverUnit||!alive||!resource||!position||!unitFrom||!mainWorld||
       !alive(unit)||!alive(diverUnit))return false;
    if(resource(unit)!=UINT64_C(0x465f4895f3dc98d1)&&(!countCameras||!countCameras(unit)))return false;
    uintptr_t body=uintptr_t(unitFrom(diverUnit)),cam=uintptr_t(unitFrom(unit)),parent=0,camParent=0;
    if(!body||!cam||!read(body+0x1D0,parent)||!read(cam+0x1D0,camParent)||parent||camParent){
        chase.clear();status=6;return false;
    }
    float root[3],old[3],rendered[3];
    auto world=uintptr_t(mainWorld());auto anchor=position(diverUnit,0),current=position(unit,0);
    if(!world||!anchor||!current||!read(uintptr_t(anchor),root)||!read(uintptr_t(current),old)||
       !read(world+0x230920+48,rendered)||!camera_size::finite3(root)||
       !camera_size::finite3(old)||!camera_size::finite3(rendered))return false;
    // Only the active rendered camera or our immediately preceding submission.
    if(camera_size::distance2(old,rendered)>=1.f &&
       !(chase.unit==unit&&camera_size::positionsMatch(old,chase.adjusted)))return false;
    if(chase.transform(unit,root,input,modelScale,out)){status=modelScale==1.f?9:8;return true;}
    status=modelScale==1.f?9:4;return false;
}
bool submissionPosition(uint32_t unit,int32_t node,const float* input,const float* axis,float* out){
    if(fpRequested.load())return cameraEye(unit,node,input,axis,out);
    return cameraChase(unit,node,input,out);
}
bool alignNativeBody(uint32_t unit,int32_t node,float* root){
    // Apply yaw to the local body's own native submission as well as the
    // camera fallback. Do not touch mounts, remote avatars, or loading frames.
    if(node||!alignBody||!fpRequested.load()||!lastCamera||status!=5||
       !unit||unit!=diverUnit||gameThread.load()!=GetCurrentThreadId()||
       !activeBody||!unitFrom||uintptr_t(unitFrom(unit))!=activeBody)return false;
    uintptr_t parent=0;
    if(!read(activeBody+0x1D0,parent)||parent)return false;
    const float axis[3]={heading[0],heading[1],0.f};
    return faceView(root,axis);
}
void pose(uint32_t unit,int32_t node,const float* incoming)
{
    float next[15];
    if(!submitting && !node && incoming && gameThread.load()==GetCurrentThreadId() &&
       !api->read(uintptr_t(incoming),next,sizeof next) &&
       (alignNativeBody(unit,node,next)||submissionPosition(unit,node,next+9,next+3,next+9))){
        Submission once;original(unit,node,next);return;
    }
    original(unit,node,incoming);
}
void setPosition(uint32_t unit,int32_t node,const float* incoming)
{
    if(!submitting && !node && incoming && gameThread.load()==GetCurrentThreadId() && unit && unit!=diverUnit &&
       localPose && alive && resource && alive(unit) && (resource(unit)==UINT64_C(0x465f4895f3dc98d1) || (countCameras && countCameras(unit)))){
        float input[3], axis[3], next[3];
        auto transform=localPose(unit,node);
        if(transform && !api->read(uintptr_t(incoming),input,sizeof input) &&
           !api->read(uintptr_t(transform+3),axis,sizeof axis) && submissionPosition(unit,node,input,axis,next)){
            Submission once;originalPosition(unit,node,next);return;
        }
    }
    originalPosition(unit,node,incoming);
}
// The entity descriptor identifies a registry slot. Reinforcement can reuse that
// slot with a different generation. Only a live Helldiver handle is eligible.
uint32_t avatarHandle(uint32_t index,uint64_t expected=diver){
    if(!registry || index>0x3fffffu)return 0;
    uint32_t count=0;uintptr_t generations=0;uint8_t generation=0;
    if(!read(uintptr_t(&registry->count),count) || index>=count ||
       !read(uintptr_t(&registry->generations),generations) || !generations ||
       !read(generations+index,generation))return 0;
    uint32_t handle=index|(uint32_t(generation)<<22);
    return handle&&alive(handle)&&resource(handle)==expected?handle:0;
}
void tick(HfMod* mod,uint32_t entity)
{
    gameThread=0;
    if(!requested&&!sizeTracking){resetTracking();status=0;return;}
    const auto state=api->game_state(mod);
    missionView=state==HF_STATE_MISSION;
    if((state!=HF_STATE_MISSION&&state!=HF_STATE_SHIP)||!entity){
        waiting(1,"waiting for current solo avatar / playable world");return;
    }
    const auto clock=GetTickCount64();
    // Retry unavailable named functions after loading; never install the
    // same callback twice. Refresh the registry independently every frame.
    if(!attempted||clock>=nextResolve){
        attempted=true;nextResolve=clock+1000;
        if(!alive)alive=hf_fn_UnitAlive(mod);
        if(!resource)resource=hf_fn_UnitResourceName(mod);
        if(!position)position=hf_fn_UnitNodeWorldPosition(mod);
        if(!nodeOf)nodeOf=hf_fn_UnitNode(mod);
        if(!hasNode)hasNode=hf_fn_UnitHasNode(mod);
        if(!mainWorld)mainWorld=hf_fn_MainWorld(mod);
        if(!unitFrom)unitFrom=hf_fn_UnitFromHandle(mod);
        const char* bones[]={"head","j_head","b_head","Head","head_joint","eyes","eye","camera"};
        for(unsigned i=0;i<8;++i)headNames[i]=uint32_t(api->resource_hash(bones[i])>>32);
        if(!countCameras)countCameras=hf_fn_UnitNumCameras(mod);
        if(!localPose)localPose=hf_fn_UnitLocalPose(mod);
        if(!localScale)localScale=hf_fn_UnitLocalScale(mod);
        if(!setLocalPose)setLocalPose=hf_fn_UnitSetLocalPose(mod);
        if(!updateUnit)updateUnit=hf_fn_UpdateUnit(mod);
        if(!alive||!resource||!nodeOf||!hasNode||!countCameras||!localPose||!localScale)resolveUnitApi(mod);
        if(position&&mainWorld&&alive&&resource&&unitFrom){
            if(localPose&&!positionHookTried){
                positionHookTried=true;
                if(hf_hook_UnitSetLocalPosition(mod,setPosition,&originalPosition,0))
                    api->log(mod,"First-person position callback unavailable.");
            }
            if(!poseHookTried){
                poseHookTried=true;
                if(hf_hook_UnitSetLocalPose(mod,pose,&original,0))
                    api->log(mod,"First-person camera pose hook unavailable.");
            }
        }
    }
    registry=hf_global_UnitRegistry(mod);
    if(!position||!mainWorld||!alive||!resource||!unitFrom||!registry||
       (!original&&!originalPosition&&(!requested||!setLocalPose||!updateUnit||!localPose))){
        waiting(2,"camera API or unit registry unavailable");return;
    }
    auto world=mainWorld();
    if(!world){waiting(1,"waiting for MainWorld");return;}
    auto descriptor=hf_fn_EntityDescriptor(mod);
    auto desc=descriptor?uintptr_t(descriptor(entity)):0;
    uint32_t ids[2]{},authority=0;uint64_t kind=0,expected=diver;
    if(!desc||!read(desc,kind)||kind!=diver||!read(desc+8,ids)||ids[0]!=entity||
       !read(desc+0x14,authority)||!(authority&1)){
        waiting(1,"waiting for locally authoritative Helldiver descriptor");return;
    }
    auto unitSettings=hf_fn_UnitSettings(mod);
    auto record=unitSettings?unitSettings(reinterpret_cast<void*>(desc)):nullptr;
    uint64_t actual=0;if(record&&read(uintptr_t(record)+offsetof(HfUnit,unit),actual)&&actual)expected=actual;
    if((ids[1]=avatarHandle(ids[1],expected))==0){
        waiting(1,"waiting for current Helldiver unit generation / resource");return;
    }
    auto body=uintptr_t(unitFrom(ids[1]));
    if(!body){waiting(1,"waiting for current Helldiver model");return;}
    if(syncContext(state,uintptr_t(world),entity,ids[1],body))
        api->log(mod,"HFE camera: acquired new %s avatar context; camera search restarted.",missionView?"mission":"ship");
    diverUnit=ids[1];modelScale=1.f;scaleKnown=false;
    float axes[3];const float* scale=localScale?localScale(diverUnit,0):nullptr;
    if(scale&&read(uintptr_t(scale),axes)&&camera_size::validUniform(axes)){
        modelScale=camera_size::uniform(axes);scaleKnown=true;
    }
    static bool previousFpv=false;
    if(previousFpv!=requested){loseCamera();nextSearch=0;chase.clear();previousFpv=requested;}
    if(!requested){
        if(!scaleKnown||(!original&&!originalPosition)){status=2;return;}
        status=modelScale==1.f?9:(status==8?8:4);
        gameThread=GetCurrentThreadId();return;
    }
    if(!hasNode||!nodeOf){loseCamera();status=2;return;}
    uint32_t headName=0;
    for (auto name:headNames) if (hasNode(ids[1],name)) {headName=name;break;}
    if (!headName) {loseCamera();status=3;
        if (!warnedHead) {api->log(mod,"Camera could not find the Helldiver head node."); warnedHead=true;}
        return;
    }
    if (!headReady) {api->log(mod,"Expansion camera head resolved");headReady=true;}
    if(!observed)status=4;
    headNode=nodeOf(diverUnit,headName); gameThread=GetCurrentThreadId();
    if(!setLocalPose||!localPose||!updateUnit)return;
    auto now=GetTickCount64();
    if(!cachedCamera && now>=nextSearch){cachedCamera=renderedCamera(uintptr_t(world));nextSearch=now+300;
        if(cachedCamera&&!candidateLogged){candidateLogged=true;api->log(mod,"HFE camera: located candidate in current world.");}}
    if(!cachedCamera)return;
    if(!alive(cachedCamera)){loseCamera();return;}
    auto object=unitFrom(cachedCamera);auto posePtr=localPose(cachedCamera,0);float data[15];
    if(!object || !posePtr || !read(uintptr_t(posePtr),data)){loseCamera();return;}
    float previous[3]={data[9],data[10],data[11]};
    if(!cameraEye(cachedCamera,0,previous,data+3,data+9)){loseCamera();return;}
    // If body yaw changes, refresh the head anchor before committing the
    // camera. Otherwise the camera tracks yesterday's body pose for a frame.
    if(alignBody && status==5){
        auto bodyObject=unitFrom(diverUnit);
        auto transform=localPose(diverUnit,0);
        float root[15];
        if(bodyObject && transform && read(uintptr_t(transform),root) && faceView(root,data+3)){
            {Submission once;(original?original:setLocalPose)(diverUnit,0,root);
            updateUnit(world,bodyObject);}
            float head[3],target[3];
            auto eye=position(diverUnit,headNode);
            if(eye && read(uintptr_t(eye),head) && eyeTarget(head,data+3,target)){
                // Preserve the acquisition blend rather than jumping on the first frame.
                float weight=std::min(1.f,float(GetTickCount64()-blendStart)/120.f);
                for(int i=0;i<3;++i)data[9+i]=previous[i]+weight*(target[i]-previous[i]);
            }
        }
    }
    {Submission once;(original?original:setLocalPose)(cachedCamera,0,data);
    updateUnit(world,object);}
}
}
