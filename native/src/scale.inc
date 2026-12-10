#include <vector>
#if defined(EXPANSION_DEV_DESIGN) || defined(HFE_RELEASE_UI)
#include "menu_backdrop.inc"
#endif
// Scale the overlay coordinates and their hit targets together, around the screen centre.
static int scalePercent=100;
static thread_local const HfDraw* hostDraw;
static thread_local float zoom,dx,dy;
static float screenX(float x){return dx+x*zoom;}
static float screenY(float y){return dy+y*zoom;}
static HfColour screenTint(HfColour c){
#if defined(EXPANSION_DEV_DESIGN) || defined(HFE_RELEASE_UI)
    unsigned r=c&255,g=(c>>8)&255,b=(c>>16)&255;
    if(theme && r>g*2 && r>b*2 && r>50){
        auto shade=[&](int shift){return ((ACCENT>>shift)&255)*r/255;};
        return HF_RGBA(shade(0),shade(8),shade(16),c>>24);
    }
#endif
    return c;
}
static int scaledDraw(void* user,const HfDraw* host,const HfInput* input,float dt){
    hostDraw=host;
    if(host->width<=0 || host->height<=0)return 1;
    zoom=std::min({scalePercent/100.f,host->width/1320.f,host->height/1080.f});
    float width=std::max(1320.f,host->width);
    dx=(host->width-width*zoom)/2;dy=(host->height-1080*zoom)/2;
    HfDraw canvas{};memcpy(&canvas,host,std::min<size_t>(sizeof canvas,host->size));canvas.width=width;canvas.height=1080;
    canvas.rect=[](float a,float b,float c,float e,HfColour fill,HfColour stroke,float thick){
        hostDraw->rect(screenX(a),screenY(b),screenX(c),screenY(e),screenTint(fill),screenTint(stroke),thick*zoom);};
    canvas.lines=[](const HfPoint* pts,uint32_t n,HfColour c,float thickness,int closed){std::vector<HfPoint> p; p.reserve(n);for(uint32_t k=0;k<n;k++)p.push_back({screenX(pts[k].x),screenY(pts[k].y)});hostDraw->lines(p.data(),n,c,thickness*zoom,closed);};
    canvas.polygon=[](const HfPoint* pts,uint32_t n,HfColour c){std::vector<HfPoint> p;p.reserve(n);for(uint32_t k=0;k<n;k++)p.push_back({screenX(pts[k].x),screenY(pts[k].y)});hostDraw->polygon(p.data(),n,c);};
    if(!host->lines)canvas.lines=nullptr;if(!host->polygon)canvas.polygon=nullptr;
    canvas.circle=[](float x,float y,float r,HfColour fill,HfColour stroke,float thick){
        hostDraw->circle(screenX(x),screenY(y),r*zoom,screenTint(fill),screenTint(stroke),thick*zoom);};
    canvas.text=[](float x,float y,const char* t,float size,uint32_t face,uint32_t align,HfColour color){
        return hostDraw->text(screenX(x),screenY(y),t,size*zoom,face,align,color)/zoom;};
    canvas.text_width=[](const char* t,float size,uint32_t face){return hostDraw->text_width(t,size*zoom,face)/zoom;};
    canvas.clip_push=[](float a,float b,float c,float e){hostDraw->clip_push(screenX(a),screenY(b),screenX(c),screenY(e));};
    canvas.image=[](HfImage* image,const HfRect* box,const HfRect* part,HfColour tint){
        HfRect dest{screenX(box->x0),screenY(box->y0),screenX(box->x1),screenY(box->y1)};
        hostDraw->image(image,&dest,part,tint);};
    HfInput pointer=*input;pointer.x=(input->x-dx)/zoom;pointer.y=(input->y-dy)/zoom;
#if defined(EXPANSION_DEV_DESIGN) || defined(HFE_RELEASE_UI)
    const auto backdropMode=drawMenuBackdrop(host,input->closing!=0,coverHud);
#ifdef HFE_STUDIO_HOST
    // Log backdrop mode transitions, not every render frame.
    static MenuBackdropMode previousBackdrop=MenuBackdropMode::None;
    if(backdropMode!=previousBackdrop){
        previousBackdrop=backdropMode;
        if(backdropMode!=MenuBackdropMode::None)
            api->log(owner,"HFE menu backdrop: %s (host draw ABI %u bytes; legacy snapshot never called).",
                     menuBackdropModeName(backdropMode),host->size);
    }
    repeatPrintable(pointer);
    bool opening=false;
    for(unsigned k=0;k<pointer.key_count;k++)if(pointer.keys[k]==VK_F9&&!pointer.closing){
        if(devMode || GetModuleHandleW(L"hfe_dev_studio.dll")){devMode=!devMode;opening=devMode;pointer.key_count=0;}break;
    }
    if(pointer.closing)devMode=false;
    if(devMode){
        devBegin();
        auto blocked=pointer;blocked.x=blocked.y=-10000;blocked.pressed=blocked.down=blocked.released=blocked.key_count=0;blocked.wheel=0;
        int result=draw(user,&canvas,&blocked,dt);devDecorations(&canvas);
        devMode=drawStudioFrame(&canvas,&pointer,opening)!=0;return result;
    }
#else
    (void)backdropMode; // Host replay has no production logger.
#endif
    devBegin();int result=draw(user,&canvas,&pointer,dt);if(result)devDecorations(&canvas);return result;
#endif
    return draw(user,&canvas,&pointer,dt);
}
