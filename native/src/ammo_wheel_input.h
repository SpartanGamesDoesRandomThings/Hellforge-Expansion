#pragma once
#include "ammo_wheel.h"

namespace ammo_wheel {
// Signals are normalized by an authoritative adapter, not raw keyboard
// guesses. No polling, hooks, global scroll consumption or gameplay writes.
enum class MenuEvent { unknown, opened, held, released, cancelled };
struct InputFrame {
    Context context{};
    uint64_t menuToken=0;
    MenuEvent event=MenuEvent::unknown;
    bool eligible=false; // adapter certifies native menu, alive owner and authorized session
    float scroll=0; // positive: previous; negative: next
    float controller=0; // normalized signed axis: negative previous, positive next
    double seconds=0; // monotonic adapter clock
};
class InputSession {
    Selection selection_;
    uint64_t token_=0;
    float wheel_=0;
    int axis_=0;
    double repeatAt_=0,lastTime_=0;
    bool neutral_=false;
    void resetInput(){wheel_=0;axis_=0;repeatAt_=0;lastTime_=0;neutral_=false;}
    void navigate(const InputFrame& f){
        if(std::isfinite(f.scroll)){
            wheel_+=std::clamp(f.scroll,-32.f,32.f);
            int notches=static_cast<int>(wheel_);
            wheel_-=notches;
            // Preserve multiple notches and fractional high-resolution scrolling.
            for(int i=0;i<std::abs(notches);++i)selection_.step(f.context,notches>0?-1:1);
            if(notches){axis_=0;neutral_=false;return;}
        }
        if(!std::isfinite(f.controller)||!std::isfinite(f.seconds)||f.seconds<lastTime_){
            axis_=0;neutral_=false;return;
        }
        lastTime_=f.seconds;
        const float magnitude=std::abs(f.controller);
        if(magnitude<=.35f){axis_=0;neutral_=true;return;}
        if(!neutral_)return; // a stick already held on opening cannot select
        if(magnitude<.65f && !axis_)return;
        const int direction=f.controller>0?1:-1;
        if(direction!=axis_){
            if(magnitude<.65f)return;
            axis_=direction;repeatAt_=f.seconds+.32;
            selection_.step(f.context,axis_);
        }else if(f.seconds>=repeatAt_){
            // At most one repeat per observed frame; no burst after a stall.
            repeatAt_=f.seconds+.12;selection_.step(f.context,axis_);
        }
    }
public:
    const Selection& selection() const{return selection_;}
    void cancel(){selection_.cancel();resetInput();}
    std::optional<Request> update(const InputFrame& f,
                                   const std::vector<Entry>& choices={},Key current={Origin::factory,0}){
        if(!f.eligible || !f.menuToken || f.event==MenuEvent::unknown || f.event==MenuEvent::cancelled){
            cancel();return {};
        }
        if(f.event==MenuEvent::opened){
            // Repeated open notifications cannot reopen a cancelled gesture.
            if(f.menuToken==token_)return {};
            cancel();token_=f.menuToken;
            if(selection_.open(f.context,choices,current)){
                lastTime_=std::isfinite(f.seconds)?f.seconds:0;
                neutral_=std::isfinite(f.controller)&&std::abs(f.controller)<=.35f;
            }
            return {};
        }
        if(f.menuToken!=token_ || !selection_.validate(f.context)){cancel();return {};}
        if(f.event==MenuEvent::released){
            auto request=selection_.release(f.context);resetInput();return request;
        }
        if(f.event==MenuEvent::held)navigate(f);
        return {};
    }
};
} // namespace ammo_wheel
