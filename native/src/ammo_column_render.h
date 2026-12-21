#pragma once
#include "ammo_picker.h"
#include "ammo_wheel_render.h"
namespace ammo_wheel {
struct ColumnLayout { std::vector<Rect> rows; };
inline ColumnLayout columnLayout(size_t count,Rect native,Rect safe,float scale){
    ColumnLayout out;
    if(!count||count>maxExtras+2||!validRect(native)||!validRect(safe)||
       !std::isfinite(scale)||scale<=0||native.left<safe.left||native.right>safe.right||
       native.top<safe.top||native.bottom>safe.bottom)return out;
    const float width=204*scale,height=44*scale,gap=5*scale,margin=12*scale;
    const float total=count*height+(count-1)*gap;
    if(total>safe.bottom-safe.top)return out;
    // Prefer left; flip as a unit if the native menu sits too close to the edge.
    float x=native.left-margin-width;
    if(x<safe.left)x=native.right+margin;
    if(x<safe.left||x+width>safe.right)return out;
    const float y=std::clamp((native.top+native.bottom-total)*.5f,safe.top,safe.bottom-total);
    for(size_t i=0;i<count;++i){
        const float top=y+i*(height+gap);
        out.rows.push_back({x,top,x+width,top+height});
    }
    return out;
}
inline bool renderColumn(const HfDraw* d,const DisplayChoices& choices,Rect native,Rect safe,float scale,
                         HfColour accent,IconPainter icon=nullptr,void* user=nullptr){
    if(!d||d->size<offsetof(HfDraw,text_width)+sizeof(d->text_width)||
       !d->rect||!d->text||!d->text_width||!std::isfinite(d->width)||!std::isfinite(d->height)||
       safe.left<0||safe.top<0||safe.right>d->width||safe.bottom>d->height||
       (choices.highlighted&&*choices.highlighted>=choices.entries.size())||
       (choices.loading&&*choices.loading>=choices.entries.size()))return false;
    const auto layout=columnLayout(choices.entries.size(),native,safe,scale);
    if(layout.rows.empty())return false;
    for(size_t i=0;i<layout.rows.size();++i){
        const auto& box=layout.rows[i];const auto& entry=choices.entries[i];
        const bool active=choices.highlighted&&*choices.highlighted==i;
        const bool loading=choices.loading&&*choices.loading==i;
        d->rect(box.left,box.top,box.right,box.bottom,active?selectedFill(accent):wheelFill,
                active?(accent|0xff000000u):wheelBorder,(active?2.f:1.f)*scale);
        const float middle=(box.top+box.bottom)*.5f;
        if(active)d->rect(box.left+2*scale,box.top+2*scale,box.left+5*scale,box.bottom-2*scale,accent,0,0);
        HfRect art{box.left+10*scale,middle-13*scale,box.left+54*scale,middle+13*scale};
        const bool painted=icon&&!entry.icon.empty()&&icon(user,d,entry,art,wheelInk);
        const float tx=box.left+(painted?62:12)*scale;
        float size=16*scale;
        const auto label=fitLabel(d,entry.name,box.right-tx-8*scale,size,scale);
        if(!label.empty())d->text(tx,middle-(loading?7:0)*scale,label.c_str(),size,HF_FACE_BODY,HF_ALIGN_LEFT,wheelInk);
        if(loading)d->text(tx,middle+10*scale,"Loading",11*scale,HF_FACE_BODY,HF_ALIGN_LEFT,wheelInk);
    }
    return true;
}

inline bool renderPicker(const HfDraw* d,const HfInput* in,Picker& picker,const EquippedPreview& view,
                         unsigned pad,Rect anchor,Rect safe,float scale,HfColour accent,IconPainter icon=nullptr){
    if(!picker.valid(view)||!d||!in){picker.cancel();return false;}
    const auto layout=columnLayout(view.choices().size(),anchor,safe,scale);
    if(layout.rows.empty()){picker.cancel();return false;}
    std::optional<size_t> clicked;
    if(in->pressed&HF_MOUSE_LEFT){
        for(size_t i=0;i<layout.rows.size();++i){
            const auto& r=layout.rows[i];
            if(in->x>=r.left&&in->x<=r.right&&in->y>=r.top&&in->y<=r.bottom)clicked=i;
        }
    }
    picker.navigate(view.context(),in->wheel,pad,clicked);
    if(!renderColumn(d,picker.rows(view),anchor,safe,scale,accent,icon)){
        picker.cancel();return false;
    }
    picker.rendered();
    const auto& last=layout.rows.back();
    if(last.bottom+32*scale<=safe.bottom){
        d->rect(last.left,last.bottom+3*scale,last.right,last.bottom+32*scale,wheelFill,0,0);
        d->text(last.left+9*scale,last.bottom+18*scale,"Release to select  /  Esc cancel",13*scale,HF_FACE_BODY,HF_ALIGN_LEFT,wheelInk);
    }
    return true;
}
}
