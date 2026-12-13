#pragma once
#include <algorithm>
#include <cstdint>

namespace arcade_music {
struct Track {const wchar_t* file;const char* title;};
constexpr Track tracks[]={
    {L"Wand_01.mp3","Orbital Sunrise"},
    {L"Wand_02.mp3","Beacon in the Dust"},
    {L"Wand_06.mp3","Redline Convoy"},
    {L"Wand_07.mp3","Skyward Bound"},
    {L"Wand_10.mp3","Signal Blue"},
    {L"Wand_11.mp3","Midnight Drop"},
    {L"Wand_12.mp3","Afterburn"},
    {L"Wand_13.mp3","Last Shuttle"},
    {L"Wand_14.mp3","Homeward Orbit"}
};
constexpr int count=sizeof(tracks)/sizeof(tracks[0]);
enum Mode {Shuffle,Ordered,Repeat};
struct Queue {
    uint32_t seed;
    int current=-1,remaining=0,bag[count]={};
    explicit Queue(uint32_t s):seed(s?s:1){}
    void select(int index){current=index;remaining=0;skipSelected=true;}
    int advance(Mode mode,bool skip=false){
        if(mode==Repeat&&!skip&&current>=0)return current;
        if(mode!=Shuffle){select((current+1)%count);return current;}
        if(!remaining){
            for(int i=0;i<count;++i)bag[i]=i;
            remaining=count;
            // A manually selected track counts as the first play in a new set.
            if(current>=0&&skipSelected){
                std::swap(bag[current],bag[--remaining]);
            }
        }
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        int slot=int(seed%remaining);
        if(bag[slot]==current&&remaining>1)slot=(slot+1)%remaining;
        current=bag[slot];bag[slot]=bag[--remaining];
        skipSelected=false;
        return current;
    }
    bool skipSelected=true;
};
}
