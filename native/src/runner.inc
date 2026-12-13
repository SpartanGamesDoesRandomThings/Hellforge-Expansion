// Hellpod Runner: fixed 120 Hz arcade simulation, entirely local to the overlay.
struct Runner {
    enum Hazard { Barricade, Mine, Drone };
    float height=0,velocity=0,obstacle=670,time=0,delay=0,slideTime=0,jumpBuffer=0;
    int score=0,best=0,kind=Barricade;
    bool playing=false,over=false,paused=false,passed=false;
    float speed()const{return 280.f+std::min(240,score*9);}
    int stage()const{return 1+score/5;}
    int hurdleHeight()const{return kind==Drone?23:kind==Mine?18:30+std::min(22,score);}
    int hurdleWidth()const{return kind==Drone?45:kind==Mine?26:22+std::min(18,score/2);}
    int hurdleBottom()const{return kind==Drone?28:0;}
    int playerHeight()const{return slideTime>0?19:43;}
    void reset(){
        height=velocity=time=delay=slideTime=jumpBuffer=0;obstacle=670;
        score=0;kind=Barricade;playing=over=paused=passed=false;
    }
    void launch(){
        velocity=520;height=0;jumpBuffer=0;slideTime=0;
        if(hoverEnabled)runnerEffect=1;
    }
    void jump(){
        if(over)reset();
        if(paused)return;
        playing=true;
        if(height<=0 && velocity<=0)launch();
        else if(velocity<0 && height<24)jumpBuffer=.12f;
    }
    void slide(){if(playing&&!paused&&height<=0&&velocity<=0&&slideTime<=0)slideTime=.78f;}
    void pause(){if(playing&&!over){paused=!paused;delay=0;}}
    void spawn(){
        // Deterministic, varied sequence; each hazard has at least one second of approach time.
        constexpr int sequence[]={Barricade,Mine,Barricade,Drone,Mine,Drone,Barricade};
        kind=sequence[(score+score/7)%7];if(score<3&&kind==Drone)kind=Barricade;
        obstacle=std::max(650.f,105.f+speed()*1.05f)+float((score*37)%std::max(8,80-score*2));
        passed=false;
    }
    void step(float dt){
        if(!playing||paused)return;
        delay+=std::clamp(dt,0.f,.1f);
        while(delay>=1.f/120 && playing){
            constexpr float tick=1.f/120;delay-=tick;time+=tick;
            slideTime=std::max(0.f,slideTime-tick);
            jumpBuffer=std::max(0.f,jumpBuffer-tick);
            if(height>0||velocity>0){
                velocity-=1330*tick;height+=velocity*tick;
                if(height<=0){height=velocity=0;if(jumpBuffer>0)launch();}
            }
            obstacle-=speed()*tick;
            // Collision bounds agree with the rendered player and hazard rectangles.
            if(obstacle<122 && obstacle+hurdleWidth()>96 &&
               height<hurdleBottom()+hurdleHeight() && height+playerHeight()>hurdleBottom()){
                over=true;playing=false;if(hoverEnabled)runnerEffect=2;break;
            }
            if(!passed&&obstacle+hurdleWidth()<=96){passed=true;++score;best=std::max(best,score);}
            if(obstacle+hurdleWidth()<0)spawn();
        }
    }
};
static Runner runner;
static void drawRunner(const HfDraw* d,const HfInput* in,float dt){
    // Key events are presses, not held state; the slide is a timed action.
    for(unsigned k=0;k<in->key_count;++k){
        switch(in->keys[k]){
        case VK_SPACE:case 0x26:runner.jump();break; // Up
        case 0x28:case 'S':runner.slide();break; // Down
        case 'P':runner.pause();break;
        case 'R':runner.reset();break;
        }
    }
    runner.step(dt);
    const float scale=std::min(1.f,std::max(.25f,(d->width-64.f)/760.f));
    const float x=(d->width-760*scale)/2,y=590;
    auto pixel=[&](float a,float b,float w,float h,unsigned c){
        d->rect(x+a*scale,y+b*scale,x+(a+w)*scale,y+(b+h)*scale,c,0,0);
    };
    auto label=[&](float a,float b,const char* s,float size,unsigned color,unsigned align=0,unsigned face=0){
        d->text(x+a*scale,y+b*scale,s,size*scale,face,align,color);
    };
    constexpr unsigned panel=HF_RGBA(12,14,20,255),sky=HF_RGBA(29,20,31,255);
    constexpr unsigned farColor=HF_RGBA(47,33,46,255),nearColor=HF_RGBA(72,42,42,255);
    constexpr unsigned gold=HF_RGBA(255,191,75,255),steel=HF_RGBA(109,119,135,255);
    pixel(0,-325,760,410,panel);pixel(0,-325,760,3,ACCENT);
    label(18,-295,"HELLPOD RUNNER",34,ACCENT,0,HF_FACE_TITLE);
    label(18,-261,"HELLFORGE ARCADE  /  OVERDRIVE",16,PAPER);
    std::string score="CLEARED "+std::to_string(runner.score)+"   BEST "+std::to_string(runner.best);
    label(742,-295,score.c_str(),20,PAPER,2);
    std::string stage="THREAT "+std::to_string(runner.stage());
    label(742,-261,stage.c_str(),17,gold,2);
    pixel(0,-225,760,225,sky);
    pixel(581,-205,58,54,HF_RGBA(202,81,48,255));
    pixel(588,-212,44,68,HF_RGBA(202,81,48,255));
    for(int i=0;i<26;++i)pixel(float((i*137+13)%750),-219+(i*71)%90,2,2,steel);
    // Parallax skyline and moving deck stripes, clipped manually to the playfield.
    for(int i=0;i<10;++i){
        float a=float(i*88)-float(int(runner.time*20)%88);
        float h=30.f+float((i*37)%70);
        float left=std::max(0.f,a),right=std::min(760.f,a+56);
        if(right>left)pixel(left,-h,right-left,h,farColor);
        if(a>0&&a+48<760){
            pixel(a+10,-h-14,2,14,steel);
            pixel(a+9,-h-17,4,3,ACCENT);
            for(int w=0;w<4;++w)pixel(a+5+w*11,-h+8,5,3,w==i%4?gold:nearColor);
        }
    }
    for(int i=0;i<13;++i){
        float a=float(i*64)-float(int(runner.time*64)%64);
        float left=std::max(0.f,a),right=std::min(760.f,a+25);
        if(right>left)pixel(left,-12,right-left,12,nearColor);
    }
    for(int i=0;i<23;++i){
        float a=float(i*37)-float(int(runner.time*runner.speed())%37);
        float left=std::max(0.f,a),right=std::min(760.f,a+19);
        if(right>left)pixel(left,7,right-left,4,steel);
    }
    pixel(0,0,760,4,ACCENT);
    float j=-runner.height;
    if(runner.slideTime>0){
        pixel(96,j-19,26,14,PAPER);pixel(111,j-16,11,5,ACCENT);pixel(96,j-5,21,5,steel);
    }else{
        pixel(96,j-43,26,17,PAPER);pixel(109,j-39,13,5,ACCENT);
        pixel(98,j-26,22,16,steel);pixel(96,j-25,7,13,ACCENT);
        pixel(88,j-24,10,9,ACCENT);pixel(79,j-26,10,5,ACCENT);
        pixel(113,j-38,7,2,gold);pixel(107,j-21,13,4,PAPER);
        int stride=runner.height==0&&int(runner.time*10)%2?3:0;
        pixel(98-stride/2,j-10,7,10,PAPER);pixel(111+stride,j-10,7,10,PAPER);
    }
    float left=std::max(0.f,runner.obstacle),right=std::min(760.f,runner.obstacle+runner.hurdleWidth());
    float h=float(runner.hurdleHeight()),b=float(runner.hurdleBottom());
    if(right>left){
        pixel(left,-b-h,right-left,h,runner.kind==Runner::Mine?gold:ACCENT);
        pixel(left,-b-h+4,right-left,3,PAPER);
        if(runner.kind==Runner::Drone)pixel(left,-b-4,right-left,4,steel);
        if(right-left>=runner.hurdleWidth()){
            if(runner.kind==Runner::Drone){
                pixel(left+8,-b-16,29,9,panel);pixel(left+12,-b-14,6,4,gold);
                for(int off:{3,34})pixel(left+off,-b,7,3+int(runner.time*24)%5,gold);
            }else if(runner.kind==Runner::Mine){
                pixel(left+4,-13,18,9,panel);pixel(left+10,-11,6,5,int(runner.time*8)%2?ACCENT:PAPER);
            }else{
                for(int row=0;row<3;++row)pixel(left+3+row*4,-h+10+row*4,8,4,panel);
                pixel(left,-5,right-left,5,steel);
            }
        }
        if(runner.kind==Runner::Mine)pixel(left,-b-3,right-left,3,nearColor);
    }
    if(!runner.playing||runner.paused){
        pixel(147,-176,466,98,panel);
        label(380,-149,runner.over?"MISSION FAILED":runner.paused?"PAUSED":"READY TO DROP",30,ACCENT,1,HF_FACE_TITLE);
        label(380,-111,runner.over?"Space to redeploy":runner.paused?"P to resume":"Space or Up to launch",18,PAPER,1);
    }
    label(380,35,"SPACE / UP: JUMP     DOWN / S: SLIDE     P: PAUSE     R: RESET",17,PAPER,1);
    label(380,63,"Jump mines and barricades. Slide under drones. Survive rising threat levels.",15,steel,1);
}
