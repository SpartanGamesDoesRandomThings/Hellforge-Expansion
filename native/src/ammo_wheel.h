#pragma once
// Pure presentation/selection model. No game writes, input hooks or platform dependencies.
// The runtime adapter must enumerate only verified native modes and compatible extras.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include <utility>

namespace ammo_wheel {
enum class Origin { factory, extra };
struct Key {
    Origin origin;
    uint32_t value; // native mode token (zero is valid), or stable extra slot index 0..2
    bool operator==(const Key& other) const { return origin==other.origin && value==other.value; }
    bool operator!=(const Key& other) const { return !(*this==other); }
};
struct Entry {
    Key key;
    uint32_t projectile; // zero is valid for a native mode with no known projectile ID
    std::string name, icon;
};
inline constexpr unsigned maxExtras=3;
inline constexpr uint32_t invalidProjectile=UINT32_MAX;
inline std::vector<Entry> entries(const std::vector<Entry>& factory,
                                  const std::vector<Entry>& extras, unsigned enabledSlots) {
    std::vector<Entry> out;
    for(const auto& e:factory) {
        if(e.key.origin!=Origin::factory || e.name.empty()) continue;
        if(std::none_of(out.begin(),out.end(),[&](const Entry& x){return x.key==e.key;}))
            out.push_back(e);
    }
    // No authoritative native mode: fail closed rather than invent a factory return.
    if(out.empty()) return out;
    for(unsigned slot=0;slot<std::min(enabledSlots,maxExtras);++slot) {
        auto it=std::find_if(extras.begin(),extras.end(),[&](const Entry& e){
            return e.key.origin==Origin::extra && e.key.value==slot &&
                e.projectile!=0 && e.projectile!=invalidProjectile && !e.name.empty();
        });
        if(it==extras.end()) continue;
        // Existing HFE donor cycling deduplicates equal extra payloads. Never collapse
        // distinct native modes or count them against the extra allowance.
        if(std::none_of(out.begin(),out.end(),[&](const Entry& x){
            return x.key.origin==Origin::extra && x.projectile==it->projectile;
        })) out.push_back(*it);
    }
    return out;
}
struct Context {
    uint64_t session, resource, revision;
    uint32_t entity;
    bool operator==(const Context& o) const {
        return session==o.session && resource==o.resource && revision==o.revision && entity==o.entity;
    }
};
struct Request { Context context; Entry entry; };
// Menu lifetime is explicit. The caller supplies the live, authoritative active
// mode and invalidates revision on config/reset or external ammo changes.
class Selection {
    std::optional<Context> context_;
    std::vector<Entry> entries_;
    size_t start_=0, pending_=0;
public:
    bool active() const {return context_.has_value();}
    const std::vector<Entry>& choices() const {return entries_;}
    size_t selected() const {return pending_;}
    void cancel(){context_.reset();entries_.clear();start_=pending_=0;}
    bool open(Context context,std::vector<Entry> choices,Key current){
        cancel();
        if(!context.session || !context.resource || !context.entity || choices.size()<2) return false;
        auto it=std::find_if(choices.begin(),choices.end(),[&](const Entry& e){return e.key==current;});
        if(it==choices.end())return false;
        start_=pending_=size_t(it-choices.begin());
        entries_=std::move(choices);context_=context;return true;
    }
    bool validate(Context context){
        if(!context_ || !(*context_==context)){cancel();return false;}
        return true;
    }
    bool step(Context context,int direction){
        if(!validate(context) || !direction)return false;
        const auto n=entries_.size();
        pending_=direction>0?(pending_+1)%n:(pending_+n-1)%n;
        return true;
    }
    // Only a verified normal release may call this. Unexpected close calls cancel().
    // No request for open/close or a full wrap back to the original entry.
    std::optional<Request> release(Context context){
        if(!validate(context))return {};
        std::optional<Request> result;
        if(start_!=pending_) result=Request{context,entries_[pending_]};
        cancel();return result;
    }
};

struct Wedge {float start, end;}; // radians, screen coordinate angles; top to bottom on left
inline std::vector<Wedge> layout(size_t count,bool allowSingle=false){
    if(!count || (count<2&&!allowSingle))return {};
    constexpr float pi=3.14159265358979323846f;
    const float span=std::min(160.f,40.f*static_cast<float>(count))*pi/180.f;
    const float step=span/static_cast<float>(count);
    const float gap=std::min(2.f*pi/180.f,step*.12f);
    std::vector<Wedge> result;result.reserve(count);
    for(size_t i=0;i<count;++i){
        const float start=pi+span*.5f-step*static_cast<float>(i);
        result.push_back({start-gap*.5f,start-step+gap*.5f});
    }
    return result;
}

// Geometry in the host's logical screen units. The caller supplies the measured
// vanilla menu rectangle, viewport safe area and HUD scale, not a guessed anchor.
struct Point {float x,y;};
struct Rect {float left,top,right,bottom;};
struct Slice {
    Wedge angles;
    std::vector<Point> outer,inner;
    Point label;
};
inline bool validRect(Rect r){
    return std::isfinite(r.left)&&std::isfinite(r.top)&&std::isfinite(r.right)&&
        std::isfinite(r.bottom)&&r.right>r.left&&r.bottom>r.top;
}
inline std::vector<Slice> geometry(size_t count,Rect menu,Rect safe,float scale,bool allowSingle=false){
    auto wedges=layout(count,allowSingle);
    if(wedges.empty() || !validRect(menu) || !validRect(safe) ||
       !std::isfinite(scale) || scale<=0 ||
       menu.left<safe.left || menu.right>safe.right ||
       menu.top<safe.top || menu.bottom>safe.bottom)return {};
    Point center{(menu.left+menu.right)*.5f,(menu.top+menu.bottom)*.5f};
    const float innerRadius=std::hypot((menu.right-menu.left)*.5f,
                                      (menu.bottom-menu.top)*.5f)+8.f*scale;
    const float verticalFraction=std::max(std::abs(std::sin(wedges.front().start)),
                                          std::abs(std::sin(wedges.back().end)));
    const float maxRadius=std::min(center.x-safe.left,
        std::min(center.y-safe.top,safe.bottom-center.y)/verticalFraction);
    const float outerRadius=std::min(innerRadius+112.f*scale,maxRadius);
    // Fail closed if a legible ring cannot fit; never cover the native menu.
    if(!std::isfinite(innerRadius)||!std::isfinite(outerRadius)||
       outerRadius-innerRadius<64.f*scale)return {};
    auto point=[&](float angle,float radius){
        return Point{center.x+std::cos(angle)*radius,center.y+std::sin(angle)*radius};
    };
    std::vector<Slice> result;result.reserve(wedges.size());
    for(auto angles:wedges){
        Slice slice{angles,{},{},point((angles.start+angles.end)*.5f,
                                      (outerRadius+innerRadius)*.5f)};
        // Matching vertices permit convex quad strips, avoiding reliance on
        // concave polygon tessellation in the overlay renderer.
        constexpr int segments=12;
        for(int i=0;i<=segments;++i){
            float a=angles.start+(angles.end-angles.start)*(float(i)/segments);
            slice.outer.push_back(point(a,outerRadius));
            slice.inner.push_back(point(a,innerRadius));
        }
        result.push_back(std::move(slice));
    }
    return result;
}
} // namespace ammo_wheel
