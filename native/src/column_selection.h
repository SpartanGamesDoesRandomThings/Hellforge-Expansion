#pragma once
#include <algorithm>
#include <cmath>

struct DevBox {float x,y,w,h;};
inline void devDrawShape(const HfDraw* d,DevBox b,unsigned fill,unsigned stroke,float border,float radius){
    // SDK rect is square. Rounded shapes use a convex polygon + outline in canvas coordinates.
    float r=std::min({radius,b.w/2,b.h/2});if(r<1||!d->polygon||!d->lines){d->rect(b.x,b.y,b.x+b.w,b.y+b.h,fill,stroke,border);return;}
    HfPoint pts[28];for(int q=0;q<4;q++){float cx=(q==0||q==3)?b.x+r:b.x+b.w-r,cy=q<2?b.y+r:b.y+b.h-r;for(int j=0;j<7;j++){float a=(180+q*90+j*15)*3.14159265f/180;pts[q*7+j]={cx+r*std::cos(a),cy+r*std::sin(a)};}}
    if(fill>>24)d->polygon(pts,28,fill);
    if(border>0&&(stroke>>24))d->lines(pts,28,stroke,border,1);
}
// Lightweight UI-only bloom approximation: low-alpha halos behind a crisp theme-colored core.
inline void devGlowStrip(const HfDraw* d,DevBox b,unsigned color,DevBox bounds,bool lit=true,float scale=1.f){
    if(b.w<=0||b.h<=0||!(color>>24))return;
    if(lit){
        for(int layer=0;layer<3;++layer){
            const float spread=(6.f-2.f*layer)*scale;
            const unsigned alpha=((color>>24)*(layer==0?10u:layer==1?20u:34u))/255u;
            const float x=std::max(bounds.x,b.x-spread),y=std::max(bounds.y,b.y-spread);
            const float r=std::min(bounds.x+bounds.w,b.x+b.w+spread),bottom=std::min(bounds.y+bounds.h,b.y+b.h+spread);
            if(alpha&&r>x&&bottom>y)d->rect(x,y,r,bottom,(color&0x00ffffffu)|(alpha<<24),0,0);
        }
    }
    d->rect(b.x,b.y,b.x+b.w,b.y+b.h,color,0,0);
}
inline void devDrawEdge(const HfDraw* d,DevBox b,unsigned accent,float scale=1.f){
    const float inset=std::min(2.f*scale,b.h*.25f);
    devGlowStrip(d,{b.x,b.y+inset,std::min(3.f*scale,b.w),b.h-2*inset},accent,b,true,scale);
}
// Draw the selected face slightly inset and lower, without changing its hit area.
inline DevBox devRecessedFace(DevBox b,float scale=1.f){
    const float inset=std::min({2.f*scale,b.w*.12f,b.h*.12f});
    return {b.x+inset,b.y+inset,b.w-2*inset,b.h-inset};
}
// Selection has no surrounding outline: preserve the face/status fill and light only the edge.
// Return the drawn geometry so text, icons and the selection trim move with the face.
inline DevBox devDrawColumnSelection(const HfDraw* d,DevBox b,unsigned fill,unsigned accent,float radius,bool recess=true,float scale=1.f){
    const DevBox face=recess?devRecessedFace(b,scale):b;
    devDrawShape(d,face,fill,0,0,radius);
    devDrawEdge(d,face,accent,scale);
    return face;
}
