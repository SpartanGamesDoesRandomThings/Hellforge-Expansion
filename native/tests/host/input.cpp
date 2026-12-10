#include <algorithm>
#include <cassert>
#include <cctype>
#include <string>
#include "hellforge_overlay.h"
using ULONGLONG=unsigned long long;
enum {VK_BACK=8,VK_RETURN=13,VK_SHIFT=16,VK_SPACE=32,VK_OEM_MINUS=189,
      VK_OEM_PERIOD=190,VK_OEM_2=191,VK_OEM_5=220};
static ULONGLONG now;
static bool held;
static int GetAsyncKeyState(int){return held?0x8000:0;}
static int GetKeyState(int){return 0;}
static ULONGLONG GetTickCount64(){return now;}
#include "../../src/text_input.inc"
#include "../../src/click_selection.h"
int main(){
    ClickSelection selection;
    selection.begin(true);selection.choose("workspace/stratagems");
    assert(selection.highlighted("workspace/stratagems"));
    selection.begin(false);assert(selection.highlighted("workspace/stratagems")); // hover/wheel
    selection.begin(true);selection.choose("settings/nav/controls");
    assert(!selection.highlighted("workspace/stratagems")&&selection.highlighted("settings/nav/controls"));
    selection.begin(true);assert(!selection.highlighted("settings/nav/controls")); // blank click
    selection.choose("section/select/Handling",true);
    assert(!selection.highlighted("section/select/Handling")); // scroll drives this trim instead
    selection.choose("item/select/12");assert(!selection.highlighted("item/select/13"));
    selection.begin(false,true);assert(!selection.highlighted("item/select/12"));

    HfInput in{};std::string query;bool focus=true;
    for(char c:std::string("STALWART"))in.keys[in.key_count++]=c;
    textKeys(&in,query,48,focus);assert(query=="stalwart");
    held=true;in.keys[0]=VK_BACK;in.key_count=1;
    textKeys(&in,query,48,focus);assert(query=="stalwar");
    in.key_count=0;now=349;textKeys(&in,query,48,focus);assert(query=="stalwar");
    now=350;textKeys(&in,query,48,focus);assert(query=="stalwa");
    now+=45;textKeys(&in,query,48,focus);assert(query=="stalw");
    held=false;now+=1000;textKeys(&in,query,48,focus);assert(query=="stalw");
    in={};held=true;now=0;in.keys[0]='A';in.key_count=1;repeatPrintable(in);
    in.key_count=0;now=349;repeatPrintable(in);assert(in.key_count==0);
    now=350;repeatPrintable(in);assert(in.key_count==1 && in.keys[0]=='A');
    in.key_count=0;now=395;repeatPrintable(in);assert(in.key_count==1);
    in.key_count=0;in.pressed=1;now=440;repeatPrintable(in);assert(in.key_count==0);
}
