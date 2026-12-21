#include "ammo_picker.h"
#include <mutex>
#include <atomic>
#include <cassert>
using DWORD=unsigned;
static std::recursive_mutex editorMutex;
static std::atomic<bool> visible{},capturing{};
static unsigned GetForegroundWindow(){return 1;}
static unsigned GetCurrentProcessId(){return 1;}
static void GetWindowThreadProcessId(unsigned,DWORD* pid){*pid=1;}
static unsigned padButtons(){return 0;}
static ammo_wheel::EquippedPreview snapshot;
ammo_wheel::EquippedPreview ammo_equipped_preview(){return snapshot;}
static ammo_wheel::AmmoPicker ammoPicker;
static unsigned ammoDisplayScale=100,ammoDisplayX=50,ammoDisplayY=50,ammoDisplayDelay=350;
static unsigned ACCENT=0xff0000ff,PAPER=0xffffffff;
static ammo_wheel::IconPainter ammoGameIcon=nullptr;
static int selected=-1;
bool ammo_request_extra(const ammo_wheel::Request& r){selected=r.entry.projectile;return true;}
static bool button(const HfDraw*,const HfInput*,float,float,float,const char*,int,const std::string&){return false;}
static void preference(const wchar_t*,unsigned){}
#include "ammo_wheel_preview.inc"
int main(){
 HfDraw d{};d.size=sizeof d;d.width=1920;d.height=1080;
 d.rect=[](float,float,float,float,HfColour,HfColour,float){};
 d.text_width=[](const char*,float,uint32_t){return 10.f;};
 d.text=[](float,float,const char*,float,uint32_t,uint32_t,HfColour){return 0.f;};
 snapshot.weapon="Test";snapshot.resource=1;snapshot.entity=1;snapshot.session=1;snapshot.slots.enabled=1;
 snapshot.extras={{{ammo_wheel::Origin::extra,0},7,"Donor",""}};
 HfInput in{};ammoPicker.begin(snapshot,0);
 drawAmmoWheelPreview(&d,&in,200);
 assert(drawAmmoDisplay(nullptr,&d,&in,0)&&ammoPicker.open);
 in.x=700;in.y=560;in.pressed=HF_MOUSE_LEFT;
 assert(drawAmmoDisplay(nullptr,&d,&in,0)&&selected==7&&!ammoPicker.open);
 in.closing=1;assert(!drawAmmoDisplay(nullptr,&d,&in,0));
}
