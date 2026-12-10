#pragma once
#include "ammo_wheel_input.h"

namespace ammo_wheel {
// Provider-neutral adapter for a cumulative signed wheel counter, in 120
// units per notch (NEST API 7 is one possible source). No OS/global hooks.
// All calls on the game thread. The provider must certify the native menu
// and the input routing; raw key levels or a counter alone are insufficient.
struct NativeObservation {
    Context context{};
    uint64_t gesture=0;
    MenuEvent event=MenuEvent::unknown;
    bool solo=false, playerActive=false, focused=false, menuVerified=false,
         inputRouted=false, editorClosed=false;
    std::optional<int64_t> wheelTotal;
    std::optional<float> controller;
    double seconds=0;
};
enum class AdapterStatus { unavailable, blocked, idle, active, cancelled, released };
class NativeInputAdapter {
    InputSession input_;
    std::optional<int64_t> baseline_;
    uint64_t gesture_=0;
    Context activeContext_{};
    bool armed_=false, wheelSource_=false, controllerSource_=false;
    double lastSeconds_=0;
    AdapterStatus status_=AdapterStatus::unavailable;
public:
    const Selection& selection() const{return input_.selection();}
    AdapterStatus status() const{return status_;}
    std::optional<Request> update(const NativeObservation& o,
                                    const std::vector<Entry>& choices={},Key current={Origin::factory,0}){
        // Always move the baseline, including when blocked: no scroll from
        // normal gameplay, focus loss, or a previous menu leaks into a wheel.
        auto previous=baseline_;
        baseline_=o.wheelTotal;
        const bool eligible=o.solo && o.playerActive && o.focused && o.menuVerified &&
                            o.inputRouted && o.editorClosed && o.gesture &&
                            (o.wheelTotal.has_value() || o.controller.has_value()) &&
                            std::isfinite(o.seconds) && o.seconds>=0 &&
                            (!o.controller || (std::isfinite(*o.controller) && std::abs(*o.controller)<=1.f));
        if(!eligible || o.event==MenuEvent::unknown || o.event==MenuEvent::cancelled){
            input_.cancel();armed_=false;
            if(o.gesture)gesture_=o.gesture; // cannot re-arm the same cancelled gesture
            status_=!o.menuVerified || (!o.wheelTotal && !o.controller)?AdapterStatus::unavailable:
                (o.event==MenuEvent::cancelled?AdapterStatus::cancelled:AdapterStatus::blocked);
            return {};
        }
        if(o.event==MenuEvent::opened){
            if(o.gesture==gesture_)return {};
            input_.cancel();gesture_=o.gesture;armed_=true;
            wheelSource_=o.wheelTotal.has_value();controllerSource_=o.controller.has_value();
            lastSeconds_=o.seconds;
        }else if(!armed_ || o.gesture!=gesture_){
            input_.cancel();armed_=false;status_=AdapterStatus::cancelled;return {};
        }
        // A provider reconnect, source dropout or clock restart must not
        // re-arm a held controller or confirm an invisible/stale selection.
        if(o.seconds<lastSeconds_ || wheelSource_!=o.wheelTotal.has_value() ||
           controllerSource_!=o.controller.has_value() ||
           (o.event!=MenuEvent::opened && !input_.selection().active())){
            input_.cancel();armed_=false;status_=AdapterStatus::cancelled;return {};
        }
        lastSeconds_=o.seconds;
        const bool matching= input_.selection().active() && o.context==activeContext_;
        if(o.event==MenuEvent::released && !matching){
            input_.cancel();armed_=false;status_=AdapterStatus::cancelled;return {};
        }
        if(o.event==MenuEvent::opened)activeContext_=o.context;
        float scroll=0;
        if(o.event==MenuEvent::held && previous && o.wheelTotal){
            // Widen first to avoid overflow on a restarted/corrupt provider.
            const long double delta=static_cast<long double>(*o.wheelTotal)-
                                    static_cast<long double>(*previous);
            if(std::abs(delta)>120.L*32){
                // A counter reset or unobserved burst is not a verified input.
                input_.cancel();armed_=false;status_=AdapterStatus::cancelled;return {};
            }
            scroll=static_cast<float>(delta/120.L);
        }
        auto request=input_.update({o.context,o.gesture,o.event,true,scroll,
                                     o.controller.value_or(0),o.seconds},choices,current);
        if(o.event==MenuEvent::released){
            armed_=false;status_=AdapterStatus::released;
        }else if(input_.selection().active())status_=AdapterStatus::active;
        else {
            armed_=false;status_=o.event==MenuEvent::opened?AdapterStatus::idle:AdapterStatus::cancelled;
        }
        return request;
    }
};
} // namespace ammo_wheel
