// Modal HFE picker. The game thread owns screen_show and applies queued requests.
static int drawAmmoDisplay(void*,const HfDraw* d,const HfInput* in,float){
    std::lock_guard<std::recursive_mutex> lock(editorMutex);
    if(in->closing){ammoPicker.open=false;return 0;}
    DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
    const auto view=ammo_equipped_preview();
    if(!ammoPicker.valid(view)||visible.load()||capturing.load()||pid!=GetCurrentProcessId()||
       !std::isfinite(d->width)||!std::isfinite(d->height)){
        ammoPicker.open=false;return 1;
    }
    const auto choices=ammo_wheel::pickerChoices(view);
    const float scale=ammoDisplayScale/100.f;
    const float x=d->width*ammoDisplayX/100.f,y=d->height*ammoDisplayY/100.f;
    const ammo_wheel::Rect anchor{x-110*scale,y-90*scale,x+110*scale,y+90*scale};
    const ammo_wheel::Rect safe{16,16+32*scale,d->width-16,d->height-16-52*scale};
    const auto layout=ammo_wheel::columnLayout(choices.entries.size(),anchor,safe,scale);
    if(!ammo_wheel::renderColumn(d,choices,anchor,safe,scale,ACCENT,ammoGameIcon)){
        ammoPicker.open=false;return 1;
    }
    const auto request=ammoPicker.input(view,choices,layout,*in,padButtons());
    if(request)ammo_request_extra(*request);
    if(!ammoPicker.open)return 1;
    const auto& row=layout.rows[ammoPicker.cursor];
    d->rect(row.left-3*scale,row.top-2*scale,row.right+3*scale,row.bottom+2*scale,0,PAPER,2*scale);
    const float top=layout.rows.front().top,bottom=layout.rows.back().bottom;
    d->rect(row.left,top-30*scale,row.right,top-3*scale,ammo_wheel::wheelFill,0,0);
    d->text(row.left+8*scale,top-17*scale,"Choose ammunition",16*scale,HF_FACE_TITLE,HF_ALIGN_LEFT,PAPER);
    d->rect(row.left,bottom+3*scale,row.right,bottom+50*scale,ammo_wheel::wheelFill,0,0);
    d->text(row.left+8*scale,bottom+16*scale,"Click or scroll + Enter",13*scale,HF_FACE_BODY,HF_ALIGN_LEFT,PAPER);
    d->text(row.left+8*scale,bottom+36*scale,"D-pad + A    Esc / B cancels",13*scale,HF_FACE_BODY,HF_ALIGN_LEFT,PAPER);
    return 1;
}
static void drawAmmoWheelPreview(const HfDraw* d,const HfInput* in,float left){
    if(d->width-left<890.f)return;
    const float panelLeft=left+510.f,panelRight=d->width-40.f;
    d->text(panelLeft,215,"Ammunition display preview",23,HF_FACE_TITLE,HF_ALIGN_LEFT,PAPER);
    d->text(panelLeft,245,"Hold the weapon menu, then release to choose.",15,HF_FACE_BODY,HF_ALIGN_LEFT,PAPER);
    static unsigned count=3,sampleActive=0;
    static bool equippedMode=false;
    if(button(d,in,panelLeft,274,150,equippedMode?"Equipped weapon":"Sample weapon",0,"ammo-wheel-preview/source"))
        equippedMode=!equippedMode;
    ammo_wheel::DisplayChoices extra;
    if(equippedMode){
        const auto v=ammo_equipped_preview();
        extra=ammo_wheel::pickerChoices(v);
        d->text(panelLeft,318,v.available()?v.weapon.c_str():"Equip a mapped weapon in a solo mission.",16,HF_FACE_BODY,HF_ALIGN_LEFT,PAPER);
        if(v.pendingExtra)d->text(panelLeft,344,"Loading donor; effective selection remains highlighted.",15,HF_FACE_BODY,HF_ALIGN_LEFT,PAPER);
    }else{
        if(button(d,in,panelLeft+164,274,120,("Extras: "+std::to_string(count)).c_str(),0,"ammo-wheel-preview/count")){
            count=count==3?1:count+1;sampleActive=0;
        }
        if(button(d,in,panelLeft,318,150,"Demo next",0,"ammo-wheel-preview/next"))sampleActive=(sampleActive+1)%(count+1);
        const std::vector<ammo_wheel::Entry> sample{
            {{ammo_wheel::Origin::extra,0},7,"Penetrator","AR-23P Liberator Penetrator"},
            {{ammo_wheel::Origin::extra,1},40,"Eruptor","R-36 Eruptor"},
            {{ammo_wheel::Origin::extra,2},15,"Verdict","P-113 Verdict"}
        };
        extra.entries={{{ammo_wheel::Origin::factory,0},0,"Factory ammo","SG-20 Halt"}};
        extra.entries.insert(extra.entries.end(),sample.begin(),sample.begin()+count);
        extra.highlighted=sampleActive;
    }
    const ammo_wheel::Rect safe{panelLeft,365,panelRight,750};
    const float centerX=panelRight-104.f;
    const ammo_wheel::Rect mock{centerX-70,500,centerX+70,600};
    d->rect(mock.left,mock.top,mock.right,mock.bottom,HF_RGBA(25,28,30,190),HF_RGBA(100,105,108,180),1);
    d->text(centerX,535,"Native menu",16,HF_FACE_BODY,HF_ALIGN_CENTRE,PAPER);
    d->text(centerX,559,extra.highlighted&&extra.entries[*extra.highlighted].key.origin==ammo_wheel::Origin::extra?"HFE active":"Factory active",14,HF_FACE_BODY,HF_ALIGN_CENTRE,extra.highlighted&&extra.entries[*extra.highlighted].key.origin==ammo_wheel::Origin::extra?ACCENT:PAPER);
    if(extra.entries.empty())d->text(panelLeft,425,"No configured selectable extras.",15,HF_FACE_BODY,HF_ALIGN_LEFT,PAPER);
    else if(!ammo_wheel::renderColumn(d,extra,mock,safe,.8f,ACCENT,ammoGameIcon))
        d->text(panelLeft,730,"Preview needs more horizontal space.",15,HF_FACE_BODY,HF_ALIGN_LEFT,PAPER);
    d->text(panelLeft,775,"Picker position, size and hold delay",16,HF_FACE_TITLE,HF_ALIGN_LEFT,PAPER);
    auto adjust=[&](float y,const char* label,unsigned& value,unsigned lo,unsigned hi,unsigned step,const wchar_t* key){
        d->text(panelLeft,y+20,(std::string(label)+": "+std::to_string(value)).c_str(),15,HF_FACE_BODY,HF_ALIGN_LEFT,PAPER);
        const auto id=std::string("ammo-display/")+label;
        if(button(d,in,panelLeft+135,y,50,"-",0,id+"/minus")){value=value>lo+step?value-step:lo;preference(key,value);}
        if(button(d,in,panelLeft+195,y,50,"+",0,id+"/plus")){value=std::min(hi,value+step);preference(key,value);}
    };
    adjust(798,"Center X %",ammoDisplayX,20,90,5,L"ammoDisplayX");
    adjust(838,"Center Y %",ammoDisplayY,20,80,5,L"ammoDisplayY");
    adjust(878,"Scale %",ammoDisplayScale,50,150,10,L"ammoDisplayScale");
    adjust(918,"Hold ms",ammoDisplayDelay,100,1000,50,L"ammoDisplayDelay");
}
