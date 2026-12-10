#include "../../src/ammo_wheel.h"
#include <cassert>
#include <iostream>
using namespace ammo_wheel;
int main(){
    const Entry primary{{Origin::factory,0},10,"Primary","p"};
    const Entry alternate{{Origin::factory,1},10,"Alternate","a"};
    const Entry extra0{{Origin::extra,0},20,"Extra one","e"};
    const Entry extra1{{Origin::extra,1},0,"Empty",""};
    const Entry extra2{{Origin::extra,2},30,"Extra three","f"};
    const Entry duplicate{{Origin::extra,1},20,"Duplicate","e"};
    const Entry valid1{{Origin::extra,1},25,"Extra two",""};
    for(unsigned natives=1;natives<=2;++natives){
        std::vector<Entry> factory{primary};
        if(natives==2)factory.push_back(alternate);
        for(unsigned slots=0;slots<=3;++slots){
            auto list=entries(factory,{extra0,valid1,extra2},slots);
            assert(list.size()==natives+slots);
            auto wedges=layout(list.size());
            assert(wedges.size()==(list.size()==1?0:list.size()));
            for(size_t i=0;i<wedges.size();++i){
                assert(wedges[i].start>wedges[i].end);
                assert(wedges[i].start<4.72f && wedges[i].end>1.56f);
                if(i)assert(wedges[i-1].end>wedges[i].start);
            }
        }
    }
    assert(entries({}, {extra0},3).empty());
    auto list=entries({primary,alternate,primary},{extra2,extra1,extra0},3);
    assert(list.size()==4 && list[2].key==extra0.key && list[3].key==extra2.key);
    assert(entries({primary},{extra0,duplicate,extra2},3).size()==3);
    assert(entries({primary},{{{Origin::extra,0},UINT32_MAX,"Invalid",""}},3).size()==1);
    assert(entries({primary},{extra0,valid1,extra2},0).size()==1);
    Context c{7,42,1,9}, otherWeapon{7,42,1,10}, changed{7,42,2,9};
    Selection s;
    assert(!s.open(c,{primary},primary.key));
    assert(!s.open(c,list,{Origin::factory,9}));
    assert(s.open(c,list,primary.key) && s.selected()==0);
    assert(!s.release(c) && !s.active());
    assert(s.open(c,list,primary.key) && s.step(c,-1) && s.selected()==3);
    auto request=s.release(c);
    assert(request && request->entry.key==extra2.key && request->context==c);
    assert(s.open(c,list,alternate.key) && s.step(c,1) && s.step(c,-1));
    assert(!s.release(c));
    assert(s.open(c,list,extra2.key) && s.step(c,1) && s.selected()==0);
    request=s.release(c);assert(request && request->entry.key==primary.key);
    assert(s.open(c,list,primary.key) && s.step(c,1));
    assert(!s.release(otherWeapon) && !s.active());
    assert(s.open(c,list,primary.key) && !s.step(changed,1) && !s.active());
    assert(s.open(c,list,primary.key));s.cancel();assert(!s.release(c));
    assert(!s.open(Context{0,42,1,9},list,primary.key));
    // Synthetic measured menu bounds, not claims about real in-game placement.
    for(float width:{1440.f,1920.f,2560.f,3440.f}){
        for(float scale:{.75f,1.f,1.25f}){
            Rect safe{16,16,width-16,1064};
            Rect menu{width*.5f-110*scale,540-90*scale,
                      width*.5f+110*scale,540+90*scale};
            for(size_t n=2;n<=5;++n){
                auto slices=geometry(n,menu,safe,scale);
                assert(slices.size()==n);
                auto check=[&](Point p){
                    assert(p.x>=safe.left-.01f && p.x<=safe.right+.01f);
                    assert(p.y>=safe.top-.01f && p.y<=safe.bottom+.01f);
                    assert(p.x<menu.left || p.x>menu.right || p.y<menu.top || p.y>menu.bottom);
                };
                for(const auto& slice:slices){
                    assert(slice.inner.size()==13 && slice.outer.size()==13);
                    check(slice.label);
                    for(auto p:slice.inner)check(p);
                    for(auto p:slice.outer)check(p);
                }
            }
        }
    }
    assert(geometry(5,{10,10,110,110},{0,0,200,200},1).empty());
    assert(geometry(1,{600,400,800,600},{0,0,1440,1080},1).empty());
    assert(geometry(2,{600,400,800,600},{0,0,1440,1080},0).empty());
    std::cout<<"Ammo wheel: list, layout, wrap, release and context cancellation passed.\n";
}
