#pragma once
#include "ammo_wheel_display.h"

namespace ammo_wheel {
inline bool validMenuHold(unsigned key){
    return (key>0&&key<255&&key!=27&&key!=119&&key!=120)||(key>=256&&key<272);
}

// Shared by the binding watcher and screen callback under editorMutex.
// A highlighted row is tentative until the same hold ends normally.
class Picker {
    Selection selection_;
    float remainder_=0;
    unsigned lastPad_=0;
    bool drawn_=false;
public:
    bool open(const EquippedPreview& v,unsigned pad){
        remainder_=0;lastPad_=pad&3u;drawn_=false;
        return selection_.open(v.context(),v.choices(),v.current());
    }
    void cancel(){selection_.cancel();}
    bool valid(const EquippedPreview& v){return v.available()&&selection_.validate(v.context());}
    void navigate(Context c,float wheel,unsigned pad,std::optional<size_t> clicked){
        if(!selection_.validate(c))return;
        pad&=3u;
        if(clicked&&*clicked<selection_.choices().size()){
            while(selection_.selected()!=*clicked)selection_.step(c,1);
            remainder_=0;
        }else{
            if(std::isfinite(wheel))remainder_+=std::clamp(wheel,-32.f,32.f);
            int steps=static_cast<int>(remainder_);
            remainder_-=steps;
            if(!steps&&!lastPad_&&(pad==1||pad==2))steps=pad==1?1:-1;
            for(int i=0;i<std::abs(steps);++i)selection_.step(c,steps>0?-1:1);
        }
        lastPad_=pad;
    }
    DisplayChoices rows(const EquippedPreview& v)const{
        DisplayChoices out;
        out.entries=selection_.choices();
        out.highlighted=selection_.selected();
        for(size_t i=0;i<out.entries.size();++i)
            if(v.pendingExtra&&v.pendingExtra==out.entries[i].projectile)out.loading=i;
        return out;
    }
    void rendered(){drawn_=true;}
    std::optional<Request> finish(const EquippedPreview& v,bool released){
        if(!released||!drawn_||!valid(v)){cancel();return {};}
        auto request=selection_.release(v.context());
        if(request&&v.resolve(*request))return request;
        return {};
    }
};
}
