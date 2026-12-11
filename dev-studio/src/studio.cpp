#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <windows.h>
#include "hellforge_mod.h"
#define PAPER HF_RGBA(241,239,243,255)
#define ACCENT HF_RGBA(241,106,128,255)
#define DARK HF_RGBA(32,32,39,255)
static wchar_t pref[1024]{};
#include "text_input.inc"
static bool saveRequested;
#define HFE_STUDIO_INSPECTOR
#include "studio_flow.inc"
#include "dev_design.inc"

extern "C" __declspec(dllexport) int hfe_studio_frame_v1(const HfDraw* draw,const HfInput* input,int page,const char* initial,const char* entries,void(*accept)(const char*,int)){
    if(initial){std::istringstream in(initial);readDesign(in);devMode=true;devDrag=devResize=false;draggingSlot={};resizing={};devRedo.clear();devUndo.clear();}
    designPage=page;devBegin();std::istringstream in(entries);char tag;
    while(in>>tag){
        if(tag=='N'){DevNode n;auto& b=n.b;auto& s=n.base;
            if(!(in>>std::quoted(n.id)>>std::quoted(n.kind)>>std::quoted(n.name)>>b.x>>b.y>>b.w>>b.h>>s.x>>s.y>>s.w>>s.h>>s.font>>s.pad>>s.border>>s.radius>>s.fill>>s.accent>>s.text>>s.outline>>s.hover>>s.pendingFill>>s.appliedFill>>s.disabledFill>>s.hidden>>s.align>>s.face>>s.mode>>std::quoted(s.label)))break;devNodes.push_back(std::move(n));}
        else if(tag=='F'){FlowSlot f;if(!(in>>std::quoted(f.group)>>std::quoted(f.key)>>f.box.x>>f.box.y>>f.box.w>>f.box.h))break;flowSlots.push_back(f);}
        else if(tag=='O'){std::string group,key;if(!(in>>std::quoted(group)>>std::quoted(key)))break;frameOrders[group].push_back(key);}
        else if(tag=='S'){Splitter p;if(!(in>>std::quoted(p.left)>>std::quoted(p.right)>>p.x>>p.a>>p.b>>p.units))break;splitters.push_back(p);}
        else break;
    }
    auto before=devSerialize();devUpdateDrag(input);devPanel(draw,input);auto after=devSerialize();
    if(saveRequested||after!=before)accept(after.c_str(),saveRequested);saveRequested=false;return devMode;
}
HF_MOD_EXPORT int hellforge_mod_init(const HfApi* api,HfMod*){return api->version<17;}
