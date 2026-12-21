#pragma once
#include "ammo_column_render.h"

namespace ammo_wheel {
// Observe the game's existing hold. Only take modal input AFTER key-up.
class PickerGesture {
    DisplayHold hold_;
    bool ready_=false;
    Context owner_{};
public:
    bool release(bool down,bool eligible,uint64_t now,Context context,uint64_t delay){
        const bool open=eligible&&!down&&ready_&&owner_==context;
        ready_=hold_.update(down,eligible,now,context,delay);
        if(ready_)owner_=context;
        return open;
    }
};

inline DisplayChoices pickerChoices(const EquippedPreview& view){
    DisplayChoices out;
    out.entries=view.choices();
    if(!view.session||out.entries.size()<2)return {};
    out.entries.front().name="Factory ammo";
    for(size_t i=0;i<out.entries.size();++i){
        if(out.entries[i].key==view.effective())out.highlighted=i;
        if(view.pendingExtra&&out.entries[i].projectile==view.pendingExtra)out.loading=i;
    }
    return out;
}

struct AmmoPicker {
    Context owner{};
    bool open=false;
    size_t cursor=0;
    unsigned previousPad=0;
    float wheel=0;
    void begin(const EquippedPreview& view,unsigned pad){
        const auto choices=pickerChoices(view);
        owner=view.context();open=!choices.entries.empty();
        cursor=choices.loading.value_or(choices.highlighted.value_or(0));
        previousPad=pad;wheel=0;
    }
    bool valid(const EquippedPreview& view)const{return open&&owner==view.context();}
    std::optional<Request> input(const EquippedPreview& view,const DisplayChoices& choices,
                                 const ColumnLayout& layout,const HfInput& in,unsigned pad){
        const auto count=choices.entries.size();
        const unsigned pressed=pad&~previousPad;
        previousPad=pad;
        if(!valid(view)||layout.rows.size()!=count||cursor>=count||in.closing||
           (in.pressed&HF_MOUSE_RIGHT)||(pressed&(1u<<11))){
            open=false;return {};
        }
        bool confirm=(pressed&(1u<<10))!=0;
        int step=int(bool(pressed&2))-int(bool(pressed&1));
        for(unsigned i=0;i<in.key_count&&i<16;++i){
            switch(in.keys[i]){
                case 27:open=false;return {};
                case 13:confirm=true;break;
                case 38:--step;break;
                case 40:++step;break;
            }
        }
        if(std::isfinite(in.wheel)){
            wheel+=std::clamp(in.wheel,-32.f,32.f);
            step-=int(wheel);wheel-=int(wheel);
        }
        cursor=size_t((int(cursor)+step%int(count)+int(count))%int(count));
        if(in.pressed&HF_MOUSE_LEFT){
            for(size_t i=0;i<count;++i){
                const auto& r=layout.rows[i];
                if(in.x>=r.left&&in.x<=r.right&&in.y>=r.top&&in.y<=r.bottom){
                    cursor=i;confirm=true;break;
                }
            }
        }
        if(!confirm)return {};
        open=false;
        Request request{owner,choices.entries[cursor]};
        if(!view.resolve(request)||request.entry.key==view.current())return {};
        return request;
    }
};
}
