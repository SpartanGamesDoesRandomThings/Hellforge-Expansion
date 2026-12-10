#pragma once
#include "ammo_wheel_native_input.h"
#include "ammo_wheel_snapshot.h"

namespace ammo_wheel {
// Provider boundary: all dimensions are measured native-menu logical units.
// No fallback anchor, guessed reload binding, modal screen or input polling.
struct LiveLayout {
    Rect menu{}, safe{};
    float scale=0, width=0, height=0;
    bool fits(size_t n)const {
        return std::isfinite(width)&&std::isfinite(height)&&width>0&&height>0&&
            safe.left>=0&&safe.top>=0&&safe.right<=width&&safe.bottom<=height&&
            n>=2&&n<=maxExtras+1&&geometry(n,menu,safe,scale).size()==n;
    }
    bool operator==(const LiveLayout& o)const {
        auto equal=[](Rect a,Rect b){return a.left==b.left&&a.top==b.top&&a.right==b.right&&a.bottom==b.bottom;};
        return equal(menu,o.menu)&&equal(safe,o.safe)&&scale==o.scale&&width==o.width&&height==o.height;
    }
};
struct LiveFrame {
    Context context{};
    uint64_t gesture=0, presentation=0;
    LiveLayout layout;
    Selection selection;
};
// Game-thread coordinator. The future registered passive renderer copies the
// frame under its own synchronization and acknowledges successful drawing on
// the game thread. A release is never submitted for an unseen selection.
// A provider must certify menu events/input routing and report loss as unknown.
class LiveWheel {
    NativeInputAdapter input_;
    std::optional<LiveFrame> frame_;
    uint64_t serial_=0, presented_=0;
    Key starting_{Origin::factory,0};
    void clearFrame(){frame_.reset();presented_=0;}
    void cancel(NativeObservation o){
        o.event=MenuEvent::cancelled;input_.update(o);clearFrame();
    }
public:
    std::optional<LiveFrame> frame()const{return frame_;}
    AdapterStatus status()const{return input_.status();}
    // The caller acknowledges only when the renderer returned true for this
    // exact frame; old render callbacks cannot acknowledge a new gesture.
    bool acknowledge(uint64_t presentation,uint64_t gesture,Context context){
        if(!frame_||frame_->presentation!=presentation||frame_->gesture!=gesture||
           !(frame_->context==context))return false;
        presented_=presentation;return true;
    }
    std::optional<Request> update(NativeObservation o,const EquippedPreview& view,
                                  std::optional<LiveLayout> layout={}){
        const auto choices=view.choices();
        if(!view.available()||!view.session||!(o.context==view.context())||
           choices.size()<2||choices.size()>maxExtras+1){
            cancel(o);return {};
        }
        if(o.event==MenuEvent::opened){
            if(!layout||!layout->fits(choices.size())){cancel(o);return {};}
            if(frame_&&frame_->gesture==o.gesture&&
                (!(frame_->layout==*layout)||!(frame_->context==o.context))){
                cancel(o);return {};
            }
            if(!frame_||frame_->gesture!=o.gesture){clearFrame();starting_=view.current();}
        }else if(o.event==MenuEvent::held||o.event==MenuEvent::released){
            // Resizing or losing the layout during a gesture cancels rather
            // than silently moving the wheel or allowing invisible input.
            if(!frame_||frame_->gesture!=o.gesture||!(frame_->context==o.context)||
               view.current()!=starting_||(o.event==MenuEvent::held&&!layout)||
               (layout&&(!(frame_->layout==*layout)||!layout->fits(choices.size())))){
                cancel(o);return {};
            }
            if(o.event==MenuEvent::released&&presented_!=frame_->presentation){
                cancel(o);return {};
            }
        }
        auto request=input_.update(o,choices,view.current());
        if(o.event==MenuEvent::released){
            clearFrame();
            return request&&view.resolve(*request).has_value()?request:std::nullopt;
        }
        if(!input_.selection().active()){clearFrame();return {};}
        if(!layout){cancel(o);return {};}
        const auto& selection=input_.selection();
        if(!frame_||frame_->gesture!=o.gesture||frame_->selection.selected()!=selection.selected()){
            ++serial_;if(!serial_)++serial_;
            frame_=LiveFrame{o.context,o.gesture,serial_,*layout,selection};presented_=0;
        }
        return {};
    }
};
} // namespace ammo_wheel
