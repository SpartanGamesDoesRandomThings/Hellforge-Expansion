#include "../../src/ammo_column_render.h"
#include <cassert>
#include <iostream>
using namespace ammo_wheel;
static int rows,highlights,labels;
static HfColour theme;
static Rect native,safe,face;
int main(){
 HfDraw d{};d.size=sizeof d;d.width=1920;d.height=1080;
 d.rect=[](float x,float y,float x1,float y1,HfColour fill,HfColour outline,float thickness){
    assert(x>=safe.left&&x1<=safe.right&&y>=safe.top&&y1<=safe.bottom);
    assert(x1<=native.left||x>=native.right);
    assert(outline!=theme);
    if(fill==wheelFill){
        ++rows;
        if(!thickness){assert(!outline);face={x,y,x1,y1};}
        else assert(outline==wheelBorder);
    }
    if(fill==theme){
        ++highlights;
        assert(!outline&&!thickness&&x==face.left&&x1-x==3.f&&y==face.top+2&&y1==face.bottom-2);
    }
 };
 d.text_width=[](const char* s,float size,uint32_t){return std::string(s).size()*size*.5f;};
 d.text=[](float,float,const char* s,float,uint32_t,uint32_t,HfColour color){assert(*s);if(std::string(s)=="Ammo control")assert(!labels&&color==theme);++labels;return 0.f;};
 safe={16,16,1904,1064};native={850,420,1070,660};
 theme=HF_RGBA(42,181,255,255);
 for(size_t n=2;n<=5;++n){
    DisplayChoices v;
    for(size_t i=0;i<n;++i)v.entries.push_back({{i<2?Origin::factory:Origin::extra,(uint32_t)i},(uint32_t)i,"Ammunition",""});
    for(size_t selected=0;selected<n;++selected){
       v.highlighted=selected;rows=highlights=labels=0;
       assert(renderColumn(&d,v,native,safe,1,theme));
       assert(rows==(int)n&&highlights==1&&labels==(int)n);
       const auto r=columnLayout(n,native,safe,1).rows[selected];
       assert(face.left==r.left+2&&face.right==r.right-2&&face.top==r.top+2&&face.bottom==r.bottom);
    }
    v.highlighted.reset();rows=highlights=labels=0;
    assert(renderColumn(&d,v,native,safe,1,theme)&&highlights==0);
 }
 {
    DisplayChoices v;
    v.entries.push_back({{Origin::factory,0},0,"Stun",""});
    native={850,16,1070,56};
    labels=rows=highlights=0;
    assert(renderColumn(&d,v,native,safe,1,theme,nullptr,nullptr,"Ammo control"));
    assert(labels==2&&rows==2&&face.top==safe.top);
    assert(face.bottom+3==columnLayout(1,native,safe,1,true).rows.front().top);
    native={850,420,1070,660};
 }
 assert(columnLayout(0,native,safe,1).rows.empty());
 assert(columnLayout(6,native,safe,1).rows.empty());
 auto right=columnLayout(5,{20,400,240,600},safe,1);
 assert(right.rows.size()==5&&right.rows.front().left>240);
 assert(columnLayout(5,{30,400,200,600},{16,16,250,1064},1).rows.empty());
 // AC-8 reference: 1326x755, center at (641,337), original column ends
 // near 478 and the native left panel starts near 368.
 auto shot=[&](unsigned left){
    Rect viewport{16,16,1310,739};
    auto a=liveColumn(641,337,viewport,1.33f,{left,3});
    auto l=columnLayout(5,a.bounds,viewport,a.scale);
    assert(l.rows.size()==5);
    return l.rows[0];
 };
 assert(std::abs(shot(0).right-478)<2);
 assert(shot(8).right<368&&shot(4).right<368);
 for(float width:{1280.f,1920.f,2560.f})for(float scale:{.5f,1.f,1.5f})
 for(float center:{.2f,.5f,.9f})for(unsigned left:{0u,4u,8u,2u}){
    Rect viewport{16,16,width-16,1064};
    auto a=liveColumn(center*width,540,viewport,scale,{left,3});
    auto boxes=columnLayout(5,a.bounds,viewport,a.scale);
    assert(boxes.rows.size()==5);
    for(const auto& row:boxes.rows){
        assert(row.left>=viewport.left&&row.right<=viewport.right);
        assert(row.right<=a.bounds.left||row.left>=a.bounds.right);
    }
 }
 EquippedPreview v;
 v.session=1;v.resource=2;v.revision=3;v.entity=4;v.weapon="Sample";
 v.slots=decodeSlots(3,{7,0,15},[](uint32_t){return true;});
 v.extras=v.slots.extras([](uint32_t n){return std::to_string(n);});
 Picker picker;
 HfInput input{};
 input.pressed=HF_MOUSE_LEFT;
 auto boxes=columnLayout(3,native,safe,1).rows;
 input.x=boxes[2].left+5;input.y=boxes[2].top+5;
 assert(picker.open(v,0));
 assert(renderPicker(&d,&input,picker,v,0,native,safe,1,theme));
 auto selected=picker.finish(v,true);
 assert(selected&&v.resolve(*selected)==15);
 assert(picker.open(v,0));
 input.y=boxes[1].bottom+2;
 assert(renderPicker(&d,&input,picker,v,0,native,safe,1,theme));
 assert(!picker.finish(v,true));
 assert(picker.open(v,0));
 input.pressed=0;input.wheel=-1;
 assert(renderPicker(&d,&input,picker,v,0,native,safe,1,theme));
 assert(!renderPicker(&d,&input,picker,v,0,native,{0,0,32,32},1,theme));
 assert(!picker.finish(v,true));
 std::cout<<"Ammo column and picker: row counts, exclusive highlights and safe placement passed.\n";
}
