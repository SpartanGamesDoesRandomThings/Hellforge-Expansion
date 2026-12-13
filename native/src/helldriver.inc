// HFE overlay-only arcade game. No game entities, stats or SDK writes.
struct HellDriver {
    enum Kind { Terminid, Automaton, Illuminate, Seaf, Debris };
    struct Target {int lane,kind;float y;bool resolved=false;};
    static constexpr int lanes=4;
    static constexpr float carY=465.f;
    std::vector<Target> targets;
    int lane=1,score=0,best=0,hull=3,combo=0,waves=0;
    int saved=0,missed=0;
    float time=0,accumulator=0,nextWave=.35f,flash=0,noticeTime=0;
    const char* notice="";
    uint32_t rng=0x4f6a218du;
    bool playing=false,paused=false,over=false;
    int threat()const{return 1+waves/8;}
    float speed()const{return 190.f+std::min(210.f,waves*4.f);}
    float interval()const{return std::max(.82f,1.6f-waves*.018f);}
    int multiplier()const{return 1+std::min(4,combo/5);}
    uint32_t random(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
    void points(int n){score=std::max(0,score+n);best=std::max(best,score);}
    void message(const char* s){notice=s;noticeTime=1.25f;}
    void reset(){
        targets.clear();lane=1;score=combo=waves=saved=missed=0;hull=3;

        time=accumulator=flash=noticeTime=0;nextWave=.35f;notice="";
        playing=paused=over=false;
    }
    void start(){if(over)reset();if(!paused)playing=true;}
    void move(int direction){if(playing&&!paused&&!over)lane=std::clamp(lane+direction,0,lanes-1);}
    void pause(){if(playing&&!over){paused=!paused;accumulator=0;}}
    void spawn(){
        // Distinct lanes, always at least one completely open lane per wave.
        const int freeLane=int(random()%lanes);
        const int count=waves<4?1:waves<12?2:waves<22?2+int(random()%2):3;
        const bool rescue=waves%3!=2;
        int available[3],n=0;
        for(int i=0;i<lanes;++i)if(i!=freeLane)available[n++]=i;
        for(int i=0;i<count;++i){
            int j=i+int(random()%uint32_t(n-i));std::swap(available[i],available[j]);
            constexpr int hazards[]={Terminid,Automaton,Illuminate,Debris};
            int k=rescue&&i==0?Seaf:hazards[random()%4];
            targets.push_back({available[i],k,-20.f,false});
        }
        ++waves;
    }
    void resolve(Target& t){
        if(t.resolved)return;
        t.resolved=true;
        if(t.lane!=lane){
            if(t.kind==Seaf){++missed;combo=0;message("RESCUE MISSED");}
            return;
        }
        if(t.kind==Seaf){
            ++saved;++combo;
            points(100*multiplier());
            message("SEAF-CHAN ABOARD");
            if(hoverEnabled&&runnerEffect!=2)runnerEffect=1;
        }else{
            combo=0;--hull;flash=.3f;
            message("HULL DAMAGED");
            if(hoverEnabled)runnerEffect=2;
            if(hull==0){playing=false;over=true;}
        }
    }
    void step(float dt){
        if(!playing||paused)return;
        accumulator+=std::clamp(dt,0.f,.1f);
        constexpr float tick=1.f/120;
        while(accumulator>=tick&&playing){
            accumulator-=tick;time+=tick;
            flash=std::max(0.f,flash-tick);noticeTime=std::max(0.f,noticeTime-tick);
            nextWave-=tick;if(nextWave<=0){spawn();nextWave+=interval();}
            const float dy=speed()*tick;
            for(auto& t:targets){
                t.y+=dy;
                // Score exactly once at the encounter line, even at maximum speed.
                if(!t.resolved&&t.y>=carY){resolve(t);if(over)break;}
            }
            targets.erase(std::remove_if(targets.begin(),targets.end(),[](const Target& t){return t.y>550.f;}),targets.end());
        }
    }
};
static HellDriver helldriver;
static void drawHellDriver(const HfDraw* d,const HfInput* in,float dt){
    for(unsigned i=0;i<in->key_count;++i)switch(in->keys[i]){
        case 0x25:case 'A':helldriver.move(-1);break;
        case 0x27:case 'D':helldriver.move(1);break;
        case VK_SPACE:helldriver.start();break;
        case 'P':helldriver.pause();break;
        case 'R':helldriver.reset();break;
    }
    helldriver.step(dt);
    const float scale=std::min(1.f,std::max(.25f,(d->width-64.f)/760.f));
    const float x=(d->width-760*scale)/2,y=185;
    constexpr unsigned black=HF_RGBA(12,14,20,255),road=HF_RGBA(35,38,45,255),stripe=HF_RGBA(105,112,121,255);
    constexpr unsigned dirt=HF_RGBA(61,40,36,255),gold=HF_RGBA(255,198,71,255),blue=HF_RGBA(87,166,255,255);
    constexpr unsigned red=HF_RGBA(241,70,68,255),cyan=HF_RGBA(100,233,242,255),orange=HF_RGBA(220,137,53,255);
    constexpr unsigned metal=HF_RGBA(154,163,178,255),green=HF_RGBA(112,214,132,255),shadow=HF_RGBA(8,9,12,255);
    auto pixel=[&](float a,float b,float w,float h,unsigned c){
        d->rect(x+a*scale,y+b*scale,x+(a+w)*scale,y+(b+h)*scale,c,0,0);
    };
    auto label=[&](float a,float b,const char* s,float sz,unsigned color,unsigned align=0,unsigned face=0){
        d->text(x+a*scale,y+b*scale,s,sz*scale,face,align,color);
    };
    // All sprites are original pixel patterns drawn with the overlay primitives.
    const char* const car[]={"..WWWW..",".WBBBBW.","KWWWWWWK","KWWGGWWK",".WGGGGW.","KWWWWWWK","KWWWWWWK","..YYYY.."};
    const char* const bug[]={"O......O",".O.OO.O.","..OOOO..","OOOOOOOO",".OOOOOO.","OO.OO.OO","O..OO..O","..O..O.."};
    const char* const bot[]={"..MMMM..",".MRMMRM.",".MMMMMM.","..MMMM..","MMMMMMMM","M.MMMM.M","..M..M..",".MM..MM."};
    const char* const squid[]={".CCCCCC.","CCWCCWCC","CCCCCCCC",".CCCCCC.","..CCCC..",".C.CC.C.","C..CC..C",".C....C."};
    const char* const seaf[]={"..BBBB..",".BBWWBB.","BBYYYYBB","BYKYYKYB","B.YYYY.B","WWBBBBWW","..BWWB..",".BB..BB."};
    const char* const debris[]={"...MM...","..MMMM..",".MMMMMM.","MMYMMYMM","MMMMMMMM",".MMMMMM.","..M..M..","........"};
    auto sprite=[&](float cx,float cy,const char* const* art,float px){
        for(int row=0;row<8;++row)for(int col=0;col<8;++col){
            unsigned color=0;
            switch(art[row][col]){
                case 'W':color=PAPER;break;case 'B':color=blue;break;case 'Y':color=gold;break;
                case 'K':color=shadow;break;case 'G':color=green;break;case 'O':color=orange;break;
                case 'M':color=metal;break;case 'R':color=red;break;case 'C':color=cyan;break;
            }
            if(color)pixel(cx+(col-4)*px,cy+(row-4)*px,px,px,color);
        }
    };
    auto laneX=[](int lane){return 140.f+160.f*lane;};
    pixel(0,0,760,742,black);pixel(0,0,760,3,ACCENT);
    label(18,30,"HELLDRIVER",34,ACCENT,0,HF_FACE_TITLE);
    label(742,30,("SCORE "+std::to_string(helldriver.score)+"  BEST "+std::to_string(helldriver.best)).c_str(),20,PAPER,2);
    label(18,66,("THREAT "+std::to_string(helldriver.threat())+"   COMBO x"+std::to_string(helldriver.multiplier())).c_str(),18,gold);
    label(742,66,("HULL "+std::to_string(helldriver.hull)+"/3  RESCUED "+std::to_string(helldriver.saved)).c_str(),18,green,2);
    pixel(0,90,760,540,dirt);pixel(60,90,640,540,road);
    for(int i=0;i<2;++i)pixel(i?700:56,90,4,540,gold);
    for(int lane=1;lane<4;++lane){
        float offset=float(int(helldriver.time*helldriver.speed())%68);
        for(int j=-1;j<9;++j){
            float a=std::max(0.f,j*68.f+offset),b=std::min(540.f,j*68.f+offset+29);
            if(b>a)pixel(58+160*lane,90+a,4,b-a,stripe);
        }
    }
    for(int i=0;i<10;++i){
        float a=float((i*61+int(helldriver.time*95))%530);
        pixel(12+(i%2)*18,90+a,10,5,orange);pixel(719+(i%2)*18,90+a,10,5,orange);
    }
    // Target sprites and car remain inside the road. The hit line is shown explicitly.
    pixel(60,90+HellDriver::carY,640,2,stripe);
    for(const auto& t:helldriver.targets){
        if(t.resolved||t.y<44||t.y>510)continue;
        const char* const* art=t.kind==HellDriver::Terminid?bug:t.kind==HellDriver::Automaton?bot:t.kind==HellDriver::Illuminate?squid:t.kind==HellDriver::Seaf?seaf:debris;
        float cx=laneX(t.lane),cy=90+t.y;
        pixel(cx-21,cy+17,42,6,shadow);
        if(t.kind==HellDriver::Seaf){
            pixel(cx-30,cy-24,60,48,HF_RGBA(28,65,99,255));
            pixel(cx-30,cy+22,60,3,green);
            pixel(cx-4,cy-21,8,42,blue);
            label(cx,cy-34,"+ SEAF-Chan",16,green,1);
        }else{
            pixel(cx-15,cy+21,30,3,red);
        }
        sprite(laneX(t.lane),90+t.y,art,5);

    }
    if(helldriver.flash>0)pixel(laneX(helldriver.lane)-31,90+HellDriver::carY-35,62,70,red);
    for(int sign:{-1,1}){
        float cx=laneX(helldriver.lane)+sign*17;
        pixel(cx-4,526,8,21,HF_RGBA(255,230,142,64));
        pixel(cx-4,583,8,6+int(helldriver.time*22)%7,orange);
    }
    sprite(laneX(helldriver.lane),90+HellDriver::carY,car,7);
    if(helldriver.noticeTime>0)label(380,605,helldriver.notice,19,gold,1);
    if(!helldriver.playing||helldriver.paused){
        pixel(130,246,500,126,black);
        label(380,276,helldriver.over?"VEHICLE LOST":helldriver.paused?"PAUSED":"RESCUE CONVOY",29,ACCENT,1,HF_FACE_TITLE);
        label(380,316,helldriver.over?"Space to redeploy":helldriver.paused?"P to resume":"Space to start your engine",18,PAPER,1);
        label(380,345,("RESCUED "+std::to_string(helldriver.saved)+"  MISSED "+std::to_string(helldriver.missed)).c_str(),16,gold,1);
    }
    label(380,653,"LEFT / A    RIGHT / D     SPACE: START     P: PAUSE     R: RESET",17,PAPER,1);
    label(380,682,"Collect blue SEAF-Chan for 100 points. Avoid everything else.",17,gold,1);
    label(380,710,"Every five rescues raises the bonus. A miss or crash breaks the streak.",15,metal,1);
}
