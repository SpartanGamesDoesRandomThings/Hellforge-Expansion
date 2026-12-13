// Flight deck coordinates are shared by simulation and rendering.
struct Extraction {
    struct Gate {float x,center,gap;bool cleared=false;};
    std::vector<Gate> gates;
    int score=0,best=0,sector=0;
    float altitude=180,velocity=0,time=0,delay=0;
    bool playing=false,paused=false,over=false;
    float speed()const{return 170.f+std::min(140,score*5);}
    float opening()const{return 164.f-std::min(68,score*3);}
    void reset(){int record=best;*this=Extraction{};best=record;}
    void pause(){if(playing){paused=!paused;delay=0;}}
    void boost(){
        if(paused)return;
        if(over)reset();
        if(!playing){playing=true;gates.push_back({530,180,opening()});}
        velocity=-235;
        if(hoverEnabled)runnerEffect=1;
    }
    void step(float dt){
        if(!playing||paused)return;
        delay+=std::clamp(dt,0.f,.1f);
        constexpr float tick=1.f/120;
        while(playing&&delay>=tick){
            delay-=tick;time+=tick;
            velocity=std::min(365.f,velocity+860*tick);
            altitude+=velocity*tick;
            bool crash=altitude<11||altitude>349;
            for(auto& g:gates){
                g.x-=speed()*tick;
                if(g.x<178&&g.x+46>130&&
                   (altitude-11<g.center-g.gap/2||altitude+11>g.center+g.gap/2))crash=true;
                if(!crash&&!g.cleared&&g.x+46<=130){
                    g.cleared=true;++score;best=std::max(best,score);
                }
            }
            if(crash){over=true;playing=false;if(hoverEnabled)runnerEffect=2;break;}
            if(gates.back().x<=450){
                // Limit consecutive elevation changes even at maximum speed.
                constexpr int delta[]={-60,40,72,-30,-68,48,56,-78,20};
                float center=std::clamp(gates.back().center+delta[sector++%9],104.f,256.f);
                gates.push_back({760,center,opening()});
            }
            if(gates.front().x<=-46)gates.erase(gates.begin());
        }
    }
};
static Extraction extraction;
static void drawExtraction(const HfDraw* d,const HfInput* in,float dt){
    auto& game=extraction;
    for(unsigned i=0;i<in->key_count;++i)switch(in->keys[i]){
        case VK_SPACE:case 0x26:game.boost();break;
        case 'R':game.reset();break;
        case 'P':game.pause();break;
    }
    game.step(dt);
    float scale=std::min(1.f,(d->width-64)/760),x=(d->width-760*scale)/2;
    auto box=[&](float a,float b,float w,float h,unsigned c){
        float l=std::max(0.f,a),r=std::min(760.f,a+w);
        if(l<r)d->rect(x+l*scale,300+b*scale,x+r*scale,300+(b+h)*scale,c,0,0);
    };
    auto title=[&](float y,const std::string& s,int size,unsigned c){
        d->text(d->width/2,300+y*scale,s.c_str(),size*scale,HF_FACE_TITLE,1,c);
    };
    constexpr unsigned dark=HF_RGBA(13,18,33,255),steel=HF_RGBA(69,84,110,255);
    constexpr unsigned amber=HF_RGBA(255,183,65,255),ice=HF_RGBA(99,234,255,255);
    box(0,-100,760,560,dark);box(0,-100,760,3,ACCENT);
    title(-67,"PELICAN EXTRACTION",31,PAPER);
    title(-28,"GATES "+std::to_string(game.score)+"     THREAT "+std::to_string(1+game.score/5)+"     BEST "+std::to_string(game.best),18,amber);
    for(int i=0;i<12;++i)box(0,i*30,760,30,HF_RGBA(28+i*12,34+i*5,68+i*3,255));
    for(int i=-5;i<=5;++i){
        int w=51-i*i*2;
        box(575-w,185+i*9,2*w,8,amber);
    }
    for(int i=0;i<36;++i){
        float a=float((i*121+800-int(game.time*29)%800)%800)-20;
        box(a,(i*71)%165,2,2,PAPER);
        float h=float(16+(i*37)%75);
        box(i*24-int(game.time*50)%24,360-h,25,h,steel);
    }
    for(auto g:game.gates){
        for(int side:{-1,1}){
            float edge=g.center+side*g.gap/2;
            float top=side<0?0:edge,h=side<0?edge:360-edge;
            box(g.x,top,46,h,dark);box(g.x+6,top,8,h,steel);
            box(g.x+30,top,3,h,steel);
            for(float i=16;i<h-6;i+=24)box(g.x+18,top+i,8,4,ACCENT);
            float lip=side<0?edge-10:edge;
            box(g.x,lip,46,10,amber);
            for(int k=0;k<4;++k)box(g.x+3+k*11,lip+2,5,6,dark);
            box(g.x+19,side<0?edge-3:edge,8,3,ice);
        }
    }
    float y=game.altitude;
    float jet=game.velocity<0?26:13;
    box(130-jet,y-2,jet,6,amber);box(120,y-1,10,4,PAPER);
    box(130,y-11,7,19,steel);box(130,y-6,43,14,PAPER);
    box(149,y-11,18,6,PAPER);box(158,y-9,12,6,ice);
    box(171,y-3,7,9,steel);box(137,y+5,27,6,dark);
    box(136,y-3,18,8,steel);box(139,y-1,9,3,amber);
    if(!game.playing||game.paused){
        box(192,117,376,117,dark);
        title(154,game.paused?"HOLDING":game.over?"SIGNAL LOST":"LIFT OFF",28,amber);
        title(201,game.paused?"P to resume":game.over?"Space to retry":"Tap Space or Up to launch",18,PAPER);
    }
    title(394,"SPACE / UP   Boost      P   Pause      R   Reset",18,PAPER);
    title(427,"Coast to descend. Clear the beacons as the gaps narrow.",16,ice);
}
