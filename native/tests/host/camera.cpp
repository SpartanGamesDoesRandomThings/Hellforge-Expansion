#include <algorithm>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstring>
#include <iostream>
#define __declspec(x)
#include <hellforge_mod.h>
using DWORD=uint32_t;
using ULONGLONG=uint64_t;
static ULONGLONG timeMs=1000;
static DWORD GetCurrentThreadId(){return 7;}
static ULONGLONG GetTickCount64(){return timeMs;}
static const uint64_t diver=0x4D1C334D294DFA97ULL;
static HfApi service{};
static HfApi* api=&service;
static HfMod* owner=nullptr;
static std::atomic<bool> fpRequested{true};
template<class T> static bool read(uintptr_t address,T& value){
    if(!address)return false;
    std::memcpy(&value,reinterpret_cast<const void*>(address),sizeof value);
    return true;
}
// Reproduce the legacy Win32 near macro in the portable camera regression test.
#define near
#include "../../src/camera.inc"
#undef near
static unsigned char body[0x200],vehicle[0x200],rig[0x200],world[0x230980];
static float head[]={0,0,2},cameraPosition[]={0,-2,2},bodyRoot[]={0,0,0};
static void logEvent(HfMod*,const char*,...){}
int main(){
    constexpr uint32_t avatar=(1u<<22)|3u,cameraUnit=7;
    camera::alive=[](uint32_t h)->uint8_t{return h==avatar || h==cameraUnit;};
    camera::resource=[](uint32_t h)->uint64_t{return h==avatar?diver:0x465f4895f3dc98d1ULL;};
    camera::unitFrom=[](uint32_t)->void*{return body;};
    camera::mainWorld=[]()->void*{return world;};
    camera::position=[](uint32_t h,int32_t node)->const float*{return h==avatar?(node?head:bodyRoot):cameraPosition;};
    camera::headNode=1;
    service.log=logEvent;
    service.read=[](uintptr_t src,void* dst,size_t size)->int{std::memcpy(dst,reinterpret_cast<void*>(src),size);return 0;};
    HfUnitRegistry registry{};uint8_t generations[]={0,0,0,1};
    registry.count=4;registry.generations=generations;camera::registry=&registry;
    assert(camera::avatarHandle(3)==avatar && camera::avatarHandle(4)==0);
    std::memcpy(world+0x230920+12*sizeof(float),cameraPosition,sizeof cameraPosition);
    uint32_t worldCount=1;uintptr_t objectTable[]={uintptr_t(body)};
    uintptr_t tableAddress=uintptr_t(objectTable);
    memcpy(world+0x2305B8,&worldCount,sizeof worldCount);
    memcpy(world+0x2305C0,&tableAddress,sizeof tableAddress);
    memcpy(body+8,&cameraUnit,sizeof cameraUnit);
    assert(camera::renderedCamera(uintptr_t(world))==cameraUnit);
    cameraPosition[0]=25;
    assert(camera::renderedCamera(uintptr_t(world))==0);
    cameraPosition[0]=0;
    camera::diverUnit=avatar;camera::gameThread=7;
    float out[3],axis[]={0,1,0};
    auto sample=[&](){return camera::cameraEye(cameraUnit,0,cameraPosition,axis,out);};
    assert(sample() && out[1]==cameraPosition[1]);
    timeMs+=120;assert(sample() && std::abs(out[1]-.24f)<.001f);
    // Previous render is first person, while the next native pose starts in third person.
    memcpy(world+0x230920+48,out,sizeof out);
    for(int i=0;i<120;++i){timeMs+=16;assert(sample());assert(std::abs(out[1]-.24f)<.001f);}
    memcpy(world+0x230920+48,cameraPosition,sizeof cameraPosition);
    uintptr_t mount=1;std::memcpy(body+0x1D0,&mount,sizeof mount);
    assert(!sample() && camera::status==6);
    mount=0;std::memcpy(body+0x1D0,&mount,sizeof mount);
    assert(sample() && out[1]==cameraPosition[1]);
    timeMs+=120;assert(sample() && std::abs(out[1]-.24f)<.001f);
    camera::height=.16f;assert(sample() && std::abs(out[2]-2.16f)<.001f);
    float pitched[]={0,.5f,-.8660254f},verticalAxis[]={0,0,-1};
    assert(camera::cameraEye(cameraUnit,0,cameraPosition,pitched,out));
    assert(std::abs(out[1]-.24f)<.001f && std::abs(out[2]-2.16f)<.001f);
    assert(camera::cameraEye(cameraUnit,0,cameraPosition,verticalAxis,out));
    assert(std::abs(out[1]-.24f)<.001f && std::abs(out[2]-2.16f)<.001f);
    camera::forward=-.12f;assert(sample() && std::abs(out[1]+.12f)<.001f);
    camera::forward=.24f;
    float badAxis[]={NAN,1,0};assert(!camera::cameraEye(cameraUnit,0,cameraPosition,badAxis,out));
    float root[]={1,0,0,0,1,0,0,0,1,3,4,5,1,1,1};
    float back[]={0,-1,0},vertical[]={0,0,1};
    assert(camera::faceView(root,back) && root[4]==-1 && root[9]==3 && root[11]==5 && root[14]==1);
    assert(!camera::faceView(root,vertical));assert(!camera::faceView(root,back));
    assert(camera::vehicleGroup(0x16474112801385B6ULL)==2 && camera::vehicleGroup(0x79E4B3D2DA5E45E3ULL)==4);
    assert(camera::vehicleGroup(0x9872EEB31A5F88FDULL)==8 && camera::vehicleGroup(0)==0);
    constexpr uint32_t car=11;
    camera::alive=[](uint32_t h)->uint8_t{return h==avatar||h==cameraUnit||h==car;};
    camera::resource=[](uint32_t h)->uint64_t{return h==avatar?diver:h==car?0xCC21C7FFD3EBEFB9ULL:0x465f4895f3dc98d1ULL;};
    camera::unitFrom=[](uint32_t h)->void*{return h==avatar?body:h==car?vehicle:rig;};
    memcpy(vehicle+8,&car,sizeof car);mount=uintptr_t(vehicle);memcpy(body+0x1D0,&mount,sizeof mount);
    camera::vehicleMask=2;assert(!sample());
    camera::vehicleMask=1;assert(sample() && camera::status==7);
    camera::vehicleMask=camera::allVehiclesBit;assert(sample() && camera::status==7);
    assert(camera::mountAllowed(1,16,false) && camera::mountAllowed(8,16,true));
    assert(!camera::mountAllowed(2,1,true) && !camera::mountAllowed(-1,16,true));
    camera::resource=[](uint32_t h)->uint64_t{return h==avatar?diver:h==car?0x123456789ULL:0x465f4895f3dc98d1ULL;};
    camera::missionView=false;assert(!sample());
    camera::missionView=true;assert(sample() && camera::status==7);
    camera::vehicleMask=1;assert(!sample()); // individual settings do not include unknown models
    camera::vehicleMask=16;assert(sample());
    memcpy(vehicle+0x1D0,&mount,sizeof mount);assert(!sample()); // cyclic attachment
    uintptr_t zero=0;memcpy(vehicle+0x1D0,&zero,sizeof zero);
    assert(sample());
    memcpy(rig+0x1D0,&mount,sizeof mount);assert(!sample()); // camera-local coordinates differ
    mount=0;memcpy(body+0x1D0,&mount,sizeof mount);assert(!sample()); // still parent-relative
    memcpy(rig+0x1D0,&mount,sizeof mount);assert(sample() && camera::status==5);
    mount=0;memcpy(body+0x1D0,&mount,sizeof mount);assert(sample() && camera::status==5);
    timeMs+=120; // finish reacquisition blend after dismount before checking the final scaled eye
    camera::modelScale=2;head[2]=4;assert(sample() && std::abs(out[1]-.48f)<.001f && std::abs(out[2]-4.32f)<.001f);
    camera::modelScale=.5f;head[2]=1;assert(sample() && std::abs(out[1]-.12f)<.001f && std::abs(out[2]-1.08f)<.001f);
    camera::modelScale=1;head[2]=2;assert(sample() && std::abs(out[1]-.24f)<.001f && std::abs(out[2]-2.16f)<.001f);
    fpRequested=false;assert(!sample());
    camera::sizeTracking=true;camera::scaleKnown=true;camera::modelScale=2;
    memcpy(rig+0x1D0,&mount,sizeof mount); // previous mounted-camera test left its parent set
    float input[]={0,-2,2};memcpy(world+0x230920+48,cameraPosition,sizeof cameraPosition);
    assert(camera::cameraChase(cameraUnit,0,input,out)&&out[1]==-4&&out[2]==4);
    float echo[]={out[0],out[1],out[2]};
    for(int n=0;n<100;++n)assert(camera::cameraChase(cameraUnit,0,echo,out)&&out[1]==-4&&out[2]==4);
    camera::modelScale=.5f;assert(camera::cameraChase(cameraUnit,0,input,out)&&out[1]==-1&&out[2]==1);
    camera::modelScale=1;float smallEcho[]={0,-1,1};
    assert(camera::cameraChase(cameraUnit,0,smallEcho,out)&&out[1]==-2&&out[2]==2);
    assert(!camera::cameraChase(cameraUnit,0,input,out));
    camera::modelScale=2;mount=uintptr_t(vehicle);memcpy(body+0x1D0,&mount,sizeof mount);
    assert(!camera::cameraChase(cameraUnit,0,input,out));mount=0;memcpy(body+0x1D0,&mount,sizeof mount);
    float distant[]={0,-30,2};assert(!camera::cameraChase(cameraUnit,0,distant,out));
    float axes[]={2,2,2},bad[]={2,1,2};assert(camera_size::uniform(axes)==2&&camera_size::uniform(bad)==1);
    camera_size::Chase test;float translated[]={10,20,3},native[]={10,18,5};
    assert(test.transform(7,translated,native,2,out)&&out[0]==10&&out[1]==16&&out[2]==7);
    assert(test.transform(7,translated,native,.05f,out)&&out[1]==19.5f&&out[2]==3.5f);
    assert(!test.transform(8,translated,native,1,out));
    assert(!test.transform(7,translated,native,NAN,out));
    camera::scaleKnown=false;assert(!camera::cameraChase(cameraUnit,0,input,out));
    // A world or phase can change even if the numeric entity and unit handles
    // are reused. No previous head, camera, blend, mount or chase may survive.
    fpRequested=true;
    assert(camera::syncContext(HF_STATE_SHIP,uintptr_t(world),42,avatar,uintptr_t(body)));
    camera::headNode=1;camera::cachedCamera=camera::lastCamera=cameraUnit;
    camera::observed=true;camera::gameThread=7;camera::nextSearch=99999;
    camera::heading[1]=1;camera::status=5;camera::alignBody=true;
    float nativeRoot[]={1,0,0,0,-1,0,0,0,1,3,4,5,1,1,1};
    assert(camera::alignNativeBody(avatar,0,nativeRoot)&&nativeRoot[4]==1);
    assert(!camera::alignNativeBody(cameraUnit,0,nativeRoot));
    assert(!camera::syncContext(HF_STATE_SHIP,uintptr_t(world),42,avatar,uintptr_t(body)));
    assert(camera::syncContext(HF_STATE_MISSION,uintptr_t(world)+1,42,avatar,uintptr_t(body)));
    assert(!camera::lastCamera&&!camera::cachedCamera&&!camera::headNode&&!camera::nextSearch&&
           !camera::observed&&!camera::gameThread&&!camera::heading[1]);
    assert(!camera::alignNativeBody(avatar,0,nativeRoot));
    camera::headNode=1;camera::gameThread=7;
    memcpy(world+0x230920+48,cameraPosition,sizeof cameraPosition);
    assert(sample());timeMs+=120;assert(sample()&&camera::status==5);
    camera::waiting(1,"fixture loading");
    assert(!camera::diverUnit&&!camera::activeWorld&&!camera::cachedCamera&&!camera::gameThread);
    assert(camera::syncContext(HF_STATE_SHIP,uintptr_t(world),42,avatar,uintptr_t(body)));
    camera::headNode=1;camera::gameThread=7;
    assert(sample());timeMs+=120;assert(sample()&&camera::status==5);
    std::cout<<"Camera fixture passed for reused avatar handles, eye position, mount, dismount and toggle.\n";
}
