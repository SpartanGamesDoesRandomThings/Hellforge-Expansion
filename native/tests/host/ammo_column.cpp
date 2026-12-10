#include "../../src/ammo_column_render.h"
#include <cassert>
#include <iostream>
using namespace ammo_wheel;
static int rows,highlights,labels;
static HfColour theme;
static Rect native,safe;
int main(){
 HfDraw d{};d.size=sizeof d;d.width=1920;d.height=1080;
 d.rect=[](float x,float y,float x1,float y1,HfColour fill,HfColour outline,float thickness){
    assert(x>=safe.left&&x1<=safe.right&&y>=safe.top&&y1<=safe.bottom);
    assert(x1<=native.left||x>=native.right);
    if(thickness>0){++rows;if(outline==theme)++highlights;assert(fill==wheelFill||fill==selectedFill(theme));}
 };
 d.text_width=[](const char* s,float size,uint32_t){return std::string(s).size()*size*.5f;};
 d.text=[](float,float,const char* s,float,uint32_t,uint32_t,HfColour){assert(*s);++labels;return 0.f;};
 safe={16,16,1904,1064};native={850,420,1070,660};
 theme=HF_RGBA(42,181,255,255);
 for(size_t n=2;n<=5;++n){
    DisplayChoices v;
    for(size_t i=0;i<n;++i)v.entries.push_back({{i<2?Origin::factory:Origin::extra,(uint32_t)i},(uint32_t)i,"Ammunition",""});
    for(size_t selected=0;selected<n;++selected){
       v.highlighted=selected;rows=highlights=labels=0;
       assert(renderColumn(&d,v,native,safe,1,theme));
       assert(rows==(int)n&&highlights==1&&labels==(int)n);
    }
    v.highlighted.reset();rows=highlights=labels=0;
    assert(renderColumn(&d,v,native,safe,1,theme)&&highlights==0);
 }
 assert(columnLayout(0,native,safe,1).rows.empty());
 assert(columnLayout(6,native,safe,1).rows.empty());
 auto right=columnLayout(5,{20,400,240,600},safe,1);
 assert(right.rows.size()==5&&right.rows.front().left>240);
 assert(columnLayout(5,{30,400,200,600},{16,16,250,1064},1).rows.empty());
 std::cout<<"Passive ammunition column: row counts, exclusive highlights and safe placement passed.\n";
}
