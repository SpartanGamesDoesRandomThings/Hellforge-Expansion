[[maybe_unused]] static void devPanel(const HfDraw* d,const HfInput* i){if(!devMode)return;
    float x=24,y=devPanelY(),w=d->width-48;bool over=devHit(i,x,y,w,248);bool click=(i->pressed&HF_MOUSE_LEFT)!=0;
    flowGesture(i,over);
    if(!draggingSlot.key.empty()){for(auto& slot:flowSlots)if(slot.group==draggingSlot.group && devHit(i,slot.box))d->rect(slot.box.x,slot.box.y,slot.box.x+slot.box.w,slot.box.y+slot.box.h,0,ACCENT,3);}
    if(resizing.left.empty()&&draggingSlot.key.empty()&&!over&&(click||(i->pressed&HF_MOUSE_RIGHT))){for(auto it=devNodes.rbegin();it!=devNodes.rend();++it){auto b=it->b;if(it->kind=="trim"){if(b.w<8){b.x-=(8-b.w)/2;b.w=8;}if(b.h<8){b.y-=(8-b.h)/2;b.h=8;}}if(!devHit(i,b)||(!click&&it->kind!="row"))continue;devSelected=it->id;devAll=false;devTyping=false;if(click){devStart=devStyle(it->id,it->kind,it->base);devStartX=i->x;devStartY=i->y;devResize=i->x>=b.x+b.w-12&&i->y>=b.y+b.h-12;devDrag=!devResize;devDragChanged=false;}break;}}
    if(auto n=devNode()){auto b=n->b;d->rect(b.x,b.y,b.x+b.w,b.y+b.h,0,HF_RGBA(80,180,255,255),2);d->rect(b.x+b.w-9,b.y+b.h-9,b.x+b.w,b.y+b.h,HF_RGBA(80,180,255,255),0,0);}
    d->rect(x,y,x+w,y+248,HF_RGBA(19,23,31,255),HF_RGBA(80,180,255,255),2);
    auto btn=[&](float a,float b,float width,const char* t,bool selected=false){bool h=devHit(i,a,b,width,27);d->rect(a,b,a+width,b+27,selected?HF_RGBA(40,81,115,255):h?HF_RGBA(53,77,100,255):HF_RGBA(36,43,54,255),HF_RGBA(82,95,115,255),1);d->clip_push(a,b,a+width,b+27);d->text(a+5,b+13,t,15,0,0,PAPER);d->clip_pop();return h&&click;};
    d->text(x+10,y+14,"DEVELOPER STUDIO | Arrange: drag tabs, column headers or tuners to a sibling | F9 preview",17,0,0,PAPER);
    float a=x+10,b=y+30;auto tool=[&](const char* t,float width,bool active=false){bool hit=btn(a,b,width,t,active);a+=width+5;return hit;};
    if(tool(structural?"Arrange":"Free edit",98,structural)){structural=!structural;draggingSlot={};}
    if(tool("Save",65)){saveRequested=true;devStatus="Save requested";}if(tool("Undo",65))devHistory(false);if(tool("Redo",65))devHistory(true);if(tool("Preview",85)){devMode=false;devTyping=devDrag=devResize=false;return;}if(tool(devTop?"Dock bottom":"Dock top",110)){devTop=!devTop;return;}
    if(tool("Previous",85)){if(!devNodes.empty()){auto n=devNode();size_t k=n?(size_t)(n-devNodes.data()):0;devSelected=devNodes[(k+devNodes.size()-1)%devNodes.size()].id;devAll=false;devTyping=false;}}
    if(tool("Next",65)){if(!devNodes.empty()){auto n=devNode();size_t k=n?(size_t)(n-devNodes.data()+1):0;devSelected=devNodes[k%devNodes.size()].id;devAll=false;devTyping=false;}}
    if(tool("Add text",90)){devCheckpoint();DevStyle s;s.label="New text";devSelected="custom/text/page-"+std::to_string(designPage)+"/"+std::to_string(devNext++);devOverrides[devSelected]=s;devAll=false;}
    if(tool("Add shape",100)){devCheckpoint();DevStyle s;s.fill=ACCENT;devSelected="custom/shape/page-"+std::to_string(designPage)+"/"+std::to_string(devNext++);devOverrides[devSelected]=s;devAll=false;}
    if(tool("Reset all",100)){devCheckpoint();flowOrders.clear();++layoutRevision;devOverrides.clear();devTypes.clear();devLogoVisible=false;devMerge=true;devYesNo=true;devStatus="Reset all; Save to persist";devTyping=false;}
    if(tool(("Grid "+std::to_string(studioGrid)).c_str(),74))studioGrid=studioGrid==1?4:studioGrid==4?8:1;
    if(!devTyping&&!structural&&devNode())for(unsigned k=0;k<i->key_count;k++){
        unsigned key=i->keys[k];if(key<37||key>40)continue;
        devCheckpoint();auto s=devCurrent();s->x+=key==37?-studioGrid:key==39?studioGrid:0;s->y+=key==38?-studioGrid:key==40?studioGrid:0;devClamp(*s);
    }
    auto n=devNode();std::string title=n? n->kind+" / "+n->name+"   ["+n->id+"]":"Select a component (or use Previous / Next)";d->clip_push(x+10,y+62,x+w-10,y+85);d->text(x+10,y+73,title.c_str(),16,0,0,PAPER);d->clip_pop();
    a=x+10;b=y+87;if(tool("Individual",100,!devAll)){devAll=false;devTyping=false;}if(tool("Type template",125,devAll)){devAll=true;devTyping=false;}
    if(tool("Layout",80,devTab==0)){devTab=0;devTyping=false;}if(tool("Colors",80,devTab==1)){devTab=1;devTyping=false;}if(tool("Text",65,devTab==2)){devTab=2;devTyping=false;}if(tool("Options",85,devTab==3)){devTab=3;devTyping=false;}
    if(tool("Layers",85,devTab==4)){devTab=4;devTyping=false;}
    if(tool("Reset selected",125)&&n){devCheckpoint();if(devAll)devTypes.erase(n->kind);else if(n->id.rfind("custom/",0)==0)devOverrides.erase(n->id);else devOverrides.erase(n->id);devTyping=false;}
    if(devTab==4){
        static std::string filter;static bool taking=false;static int start=0;
        auto previous=filter;if(taking)textKeys(i,filter,60,taking);
        if(previous!=filter)start=0;
        if(btn(x+10,y+119,245,(taking||!filter.empty()?("Find  "+filter+(taking?" |":"")):"Find a layer...").c_str()))taking=true;
        else if(click)taking=false;
        std::vector<const DevNode*> found;
        for(auto it=devNodes.rbegin();it!=devNodes.rend();++it){
            std::string hay=it->kind+" "+it->name+" "+it->id;
            if(filter.empty() || std::search(hay.begin(),hay.end(),filter.begin(),filter.end(),[](unsigned char a,unsigned char b){return std::tolower(a)==std::tolower(b);})!=hay.end())found.push_back(&*it);
        }
        if(btn(x+262,y+119,82,"Earlier"))start-=6;
        if(btn(x+349,y+119,82,"Later"))start+=6;
        if(over&&i->wheel)start+=i->wheel>0?-3:3;
        start=std::clamp(start,0,std::max(0,(int)found.size()-6));
        float width=(w-30)/3;
        for(int j=0;j<6 && start+j<(int)found.size();++j){
            auto node=found[start+j];float xx=x+10+(j%3)*(width+3),yy=y+153+(j/3)*33;
            if(btn(xx,yy,width,(node->kind+" / "+node->name).c_str(),devSelected==node->id)){devSelected=node->id;devAll=false;devTab=0;}
        }
    }
    else if(devTab==3){a=x+10;b=y+125;if(tool(devLogoVisible?"Menu logo ON":"Menu logo OFF",160)){devCheckpoint();devLogoVisible=!devLogoVisible;}if(tool(devMerge?"Dropdown rows merged":"Dropdown rows split",220)){devCheckpoint();devMerge=!devMerge;}if(tool(devYesNo?"Toggles: Yes / No":"Toggles: Off / On",195)){devCheckpoint();devYesNo=!devYesNo;}d->text(x+10,y+176,"Menu logo setting does not affect the launcher thumbnail. Merged rows keep Reset separate.",16,0,0,PAPER);}
    else if(n){DevStyle initial=devStyle(devAll?"":n->id,n->kind,n->base),working=initial;auto s=&working;if(s){
      auto tune=[&](float a,float yy,const char* name,float& v,float step){char t[80];snprintf(t,sizeof t,"%s %.0f",name,v);d->text(a,yy,t,15,0,0,PAPER);if(btn(a,yy+12,48,"-")){devCheckpoint();v-=step;}if(btn(a+53,yy+12,48,"+")){devCheckpoint();v+=step;}};
      if(devTab==0){float z=x+10;for(auto p:std::vector<std::pair<const char*,float*>>{{"X offset",&s->x},{"Y offset",&s->y},{"Width delta",&s->w},{"Height delta",&s->h},{"Padding",&s->pad},{"Border",&s->border},{"Rounding",&s->radius},{"Font",&s->font}}){tune(z,y+136,p.first,*p.second, (z<x+10+4*128)?4:1);z+=128;}if(btn(x+10,y+186,120,s->hidden?"Show":"Hide")){devCheckpoint();s->hidden=!s->hidden;}d->text(x+145,y+200,"Drag anywhere; use dock switch to reach covered elements. Hidden items remain selectable in the list.",15,0,0,PAPER);}
      if(devTab==1){unsigned* cols[]={&s->fill,&s->accent,&s->text,&s->outline,&s->hover,&s->pendingFill,&s->appliedFill,&s->disabledFill};const char* names[]={"Fill","Active / thumb","Text","Border / track","Hover","Pending fill","Applied fill","Disabled fill"};a=x+10;b=y+119;for(int k=0;k<8;k++)if(tool(names[k],125,devColor==k))devColor=k;unsigned& c=*cols[devColor];for(int k=0;k<4;k++){float xx=x+10+k*235,yy=y+168;unsigned v=(c>>(8*k))&255;char t[30];snprintf(t,sizeof t,"%s %u",k==0?"Red":k==1?"Green":k==2?"Blue":"Alpha",v);d->text(xx,yy,t,15,0,0,PAPER);for(int j=0;j<100;j++){unsigned sample=(c&~(255u<<(8*k)))|((unsigned)(j*255/99)<<(8*k));d->rect(xx+j*2,yy+12,xx+j*2+2,yy+30,sample,0,0);}d->rect(xx+v*200/255.f-2,yy+10,xx+v*200/255.f+2,yy+32,PAPER,0,0);if(devHit(i,xx,yy+8,200,27)&&(i->down&HF_MOUSE_LEFT||click)){if(click)devCheckpoint();v=(unsigned)std::clamp((i->x-xx)*255/200,0.f,255.f);c=(c&~(255u<<(8*k)))|(v<<(8*k));}}char hex[40];snprintf(hex,sizeof hex,"#%02X%02X%02X%02X",c&255,(c>>8)&255,(c>>16)&255,c>>24);d->rect(x+970,y+159,x+1015,y+204,c,PAPER,1);d->text(x+1025,y+181,hex,17,0,0,PAPER);}
      if(devTab==2){if(btn(x+10,y+122,160,devTyping?"Typing... Enter":"Edit display text")){devCheckpoint();devText=s->label.empty()?n->name:s->label;devTyping=true;}if(btn(x+175,y+122,110,"Original text")){devCheckpoint();s->label.clear();devTyping=false;}if(btn(x+290,y+122,115,"Align: cycle")){devCheckpoint();s->align=(s->align+1)%3;}if(btn(x+410,y+122,115,"Font: cycle")){devCheckpoint();s->face=1-s->face;}if(btn(x+530,y+122,110,"Clear input")){devCheckpoint();devText.clear();devTyping=true;s->label.clear();}if(devTyping){textKeys(i,devText,160,devTyping);s->label=devText;}auto text=s->label.empty()?n->name:s->label;d->clip_push(x+10,y+157,x+w-10,y+189);d->text(x+10,y+173,text.c_str(),19,0,0,PAPER);d->clip_pop();tune(x+10,y+198,"Font",s->font,1);d->text(x+140,y+214,"Display label only; does not change the underlying action.",15,0,0,PAPER);}
      devClamp(*s);if(!devSame(initial,*s))(devAll?devTypes[n->kind]:devOverrides[n->id])=*s;
    }}
    d->text(x+w-10,y+235,devStatus.c_str(),14,0,HF_ALIGN_RIGHT,PAPER);
}
