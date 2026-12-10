// Private visual editor: presentation state only. No new game or SDK operations.
#include "settings_navigation.h"
struct DevStyle {
    float x=0,y=0,w=0,h=0,font=19,pad=8,border=1,radius=0;
    unsigned fill=DARK,accent=HF_RGBA(136,0,0,255),text=PAPER,outline=HF_RGBA(53,51,61,255),hover=ACCENT,pendingFill=HF_RGBA(176,137,16,220),appliedFill=HF_RGBA(104,16,24,225),disabledFill=HF_RGBA(25,25,29,255);
    int hidden=0,align=0,face=0,mode=0; std::string label;
};
struct DevBox {float x,y,w,h;};
struct DevNode {std::string id,kind,name;DevBox b;DevStyle base;};
using DevMap=std::map<std::string,DevStyle>;
static DevMap devOverrides,devTypes;
static std::vector<DevNode> devNodes;
static std::map<std::string,int> devOccurrences;
struct DevSnapshot {FlowLists flows;DevMap individual,types;bool logo,merge,yesno;};
static std::deque<DevSnapshot> devUndo,devRedo;
static bool devClickClaimed=false;
static bool devMode=false,devAll=false,devDrag=false,devResize=false,devTop=false,devTyping=false;
static int devTab=0,devColor=0,devNext=1;
static bool devLogoVisible=false,devMerge=true,devYesNo=true;
static std::string devSelected,devStatus="F9: preview / design",devText;
static const HfInput* devPointer=nullptr;
static float devStartX,devStartY;static DevStyle devStart;
[[maybe_unused]] static float devPanelY(){return devTop?12.f:810.f;}
static bool devHit(const HfInput* i,float x,float y,float w,float h){return i&&i->x>=x&&i->x<x+w&&i->y>=y&&i->y<y+h;}
static bool devHit(const HfInput* i,DevBox b){return devHit(i,b.x,b.y,b.w,b.h);}
static void devClamp(DevStyle& s){
    auto cap=[](float& a,float lo,float hi){if(!std::isfinite(a))a=0;a=std::clamp(a,lo,hi);};
    cap(s.x,-6000,6000);cap(s.y,-2160,2160);cap(s.w,-6000,6000);cap(s.h,-2160,2160);cap(s.font,6,96);cap(s.pad,0,100);cap(s.border,0,24);cap(s.radius,0,100);
    s.align=std::clamp(s.align,0,2);s.face=std::clamp(s.face,0,1);s.hidden=!!s.hidden;s.mode=std::clamp(s.mode,0,2);if(s.label.size()>160)s.label.resize(160);
}
static DevStyle devStyle(const std::string& id,const std::string& kind,DevStyle base={}){
    auto i=devOverrides.find(id);if(i!=devOverrides.end())return i->second;auto k=devTypes.find(kind);return k==devTypes.end()?base:k->second;
}
static DevNode* devNode(){for(auto& n:devNodes)if(n.id==devSelected)return &n;return nullptr;}
[[maybe_unused]] static bool devSame(const DevStyle& a,const DevStyle& b){return a.x==b.x&&a.y==b.y&&a.w==b.w&&a.h==b.h&&a.font==b.font&&a.pad==b.pad&&a.border==b.border&&a.radius==b.radius&&a.fill==b.fill&&a.accent==b.accent&&a.text==b.text&&a.outline==b.outline&&a.hover==b.hover&&a.pendingFill==b.pendingFill&&a.appliedFill==b.appliedFill&&a.disabledFill==b.disabledFill&&a.hidden==b.hidden&&a.align==b.align&&a.face==b.face&&a.mode==b.mode&&a.label==b.label;}
static DevStyle* devCurrent(){auto n=devNode();if(!n)return nullptr;if(devAll)return &devTypes.try_emplace(n->kind,devStyle("",n->kind,n->base)).first->second;return &devOverrides.try_emplace(n->id,devStyle(n->id,n->kind,n->base)).first->second;}
static DevBox devBox(DevBox b,const DevStyle& s,float minW=2,float minH=2){return {b.x+s.x,b.y+s.y,std::max(minW,b.w+s.w),std::max(minH,b.h+s.h)};}
static DevSnapshot devSnapshot(){return {flowOrders,devOverrides,devTypes,devLogoVisible,devMerge,devYesNo};}
static void devCheckpoint(){devUndo.push_back(devSnapshot());if(devUndo.size()>40)devUndo.pop_front();devRedo.clear();}
[[maybe_unused]] static void devHistory(bool redo){auto& a=redo?devRedo:devUndo;auto& b=redo?devUndo:devRedo;if(a.empty())return;b.push_back(devSnapshot());flowOrders=a.back().flows;++layoutRevision;devOverrides=std::move(a.back().individual);devTypes=std::move(a.back().types);devLogoVisible=a.back().logo;devMerge=a.back().merge;devYesNo=a.back().yesno;a.pop_back();devTyping=devDrag=devResize=false;}
static std::filesystem::path (*devExportFolder)()=nullptr;
static std::filesystem::path devBundledPath;
static auto devPath(){return std::filesystem::path(pref).parent_path()/L"expansion-dev-design-v4.txt";}
static std::string devSerialize(){std::ostringstream out;out<<std::setprecision(9)<<"HFE_DESIGN_4 "<<devLogoVisible<<' '<<devMerge<<' '<<devYesNo<<' '<<devNext<<'\n';auto write=[&](char type,const auto& m){for(auto& e:m){auto& s=e.second;out<<type<<' '<<std::quoted(e.first)<<' '<<s.x<<' '<<s.y<<' '<<s.w<<' '<<s.h<<' '<<s.font<<' '<<s.pad<<' '<<s.border<<' '<<s.radius<<' '<<s.fill<<' '<<s.accent<<' '<<s.text<<' '<<s.outline<<' '<<s.hover<<' '<<s.pendingFill<<' '<<s.appliedFill<<' '<<s.disabledFill<<' '<<s.hidden<<' '<<s.align<<' '<<s.face<<' '<<s.mode<<' '<<std::quoted(s.label)<<'\n';}};write('I',devOverrides);write('T',devTypes);for(const auto& group:flowOrders)for(const auto& key:group.second)
        out<<"O "<<std::quoted(group.first)<<' '<<std::quoted(key)<<'\n';
    return out.str();}
[[maybe_unused]] static void devSave(){auto snapshot=devSerialize();auto writeFile=[&](const std::filesystem::path& path){auto temp=path;temp+=L".tmp";std::ofstream file(temp,std::ios::binary|std::ios::trunc);file<<snapshot;file.close();if(!file)return false;
#ifdef _WIN32
        return MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
        std::error_code error;std::filesystem::rename(temp,path,error);return !error;
#endif
    };
    bool saved=pref[0]&&writeFile(devPath());bool exported=false;if(devExportFolder){auto folder=devExportFolder();if(!folder.empty())exported=writeFile(folder/L"expansion-dev-design-v4.txt");}
    devStatus=exported?"Saved copy in Downloads: expansion-dev-design-v4.txt":saved?("Saved: "+devPath().u8string()):"Save failed (settings and Downloads)";}
static void readDesign(std::istream& in){
    std::string magic;if(!(in>>magic)||(magic!="HFE_DESIGN_2"&&magic!="HFE_DESIGN_4"))return;
    bool logo,merge,yesno; int next;
    if(!(in>>logo>>merge>>yesno>>next))return;
    DevMap individual,types;
    FlowLists flows;
    while(true){
        in>>std::ws;
        if(in.bad())return;
        if(in.eof())break;
        char type;std::string id;
        if(!(in>>type>>std::quoted(id)) || id.empty() || id.size()>=512)return;
        if(type=='O'){
            std::string key;
            if(!(in>>std::quoted(key)) || key.empty())return;
            flows[id].push_back(key);
            continue;
        }
        DevStyle s;
        if((type!='I' && type!='T') ||
           !(in>>s.x>>s.y>>s.w>>s.h>>s.font>>s.pad>>s.border>>s.radius
               >>s.fill>>s.accent>>s.text>>s.outline>>s.hover>>s.pendingFill>>s.appliedFill>>s.disabledFill
               >>s.hidden>>s.align>>s.face>>s.mode>>std::quoted(s.label)))return;
        devClamp(s);
        (type=='I'?individual:types)[id]=std::move(s);
    }
    devOverrides.swap(individual);devTypes.swap(types);flowOrders.swap(flows);
    devLogoVisible=logo;devMerge=merge;devYesNo=yesno;devNext=next;++layoutRevision;
}
[[maybe_unused]] static void devLoad(bool bundledOnly=false){
    std::ifstream in;
    if(!bundledOnly && pref[0]){in.open(devPath());if(!in){in.clear();in.open(devPath().parent_path()/L"expansion-dev-design-v3.txt");}}
    if(!in.is_open()){in.clear();in.open(devBundledPath);}
    readDesign(in);
}
[[maybe_unused]] static std::string devId(const std::string& label){return "button/"+label+"/"+std::to_string(devOccurrences[label]++);}
struct FlowSlot{std::string group,key;DevBox box;};
struct Splitter{std::string left,right;float x,a,b,units;};
static Splitter resizing{};
static std::vector<Splitter> splitters;
static std::vector<FlowSlot> flowSlots;
static FlowLists frameOrders;
static bool structural=true;
static FlowSlot draggingSlot;
[[maybe_unused]] static void flowSlot(const std::string& group,const std::string& key,const std::vector<std::string>& order,DevBox box){
    if(!devMode)return;
    frameOrders.try_emplace(group,order);flowSlots.push_back({group,key,box});
}
[[maybe_unused]] static void flowGesture(const HfInput* in,bool overPanel){
    if(structural && !overPanel && (in->pressed&HF_MOUSE_LEFT) && in->y>=245 && in->y<290){
        for(const auto& split:splitters)if(std::abs(in->x-split.x)<=8){resizing=split;devCheckpoint();break;}
    }
    if(!resizing.left.empty()){
        float leftMin=std::min(resizing.a,resizing.left=="tuners"?.33f:.14f);
        float rightMin=std::min(resizing.b,resizing.right=="tuners"?.33f:.14f);
        float delta=std::clamp((in->x-resizing.x)/resizing.units,leftMin-resizing.a,resizing.b-rightMin);
        devOverrides["layout/weight/"+resizing.left].w=resizing.a+delta;
        devOverrides["layout/weight/"+resizing.right].w=resizing.b-delta;
        if(!(in->down&HF_MOUSE_LEFT))resizing={};return;
    }
    if(!structural || overPanel){if(!(in->down&HF_MOUSE_LEFT))draggingSlot={};return;}
    if(in->pressed&HF_MOUSE_LEFT)for(auto& slot:flowSlots)if(devHit(in,slot.box)){draggingSlot=slot;break;}
    if(!draggingSlot.key.empty() && !(in->down&HF_MOUSE_LEFT)){
        for(const auto& dest:flowSlots)if(dest.group==draggingSlot.group && dest.key!=draggingSlot.key && devHit(in,dest.box)){
            auto order=frameOrders[dest.group];
            auto a=std::find(order.begin(),order.end(),draggingSlot.key),b=std::find(order.begin(),order.end(),dest.key);
            if(a==order.end()||b==order.end())break;
            auto target=b-order.begin();order.erase(a);order.insert(order.begin()+target,draggingSlot.key);
            devCheckpoint();flowOrders[dest.group]=std::move(order);++layoutRevision;devStatus="Moved "+draggingSlot.key;break;
        }
        draggingSlot={};
    }
}
static void devBegin(){splitters.clear();flowSlots.clear();frameOrders.clear();devNodes.clear();devOccurrences.clear();devClickClaimed=false;}
static void devRegister(const std::string& id,const std::string& kind,const std::string& name,DevBox b,DevStyle base){if(devMode)devNodes.push_back({id,kind,name,b,base});}
static void devDrawShape(const HfDraw* d,DevBox b,unsigned fill,unsigned stroke,float border,float radius){
    // SDK rect is square. Rounded shapes use a convex polygon + outline in canvas coordinates.
    float r=std::min({radius,b.w/2,b.h/2});if(r<1||!d->polygon||!d->lines){d->rect(b.x,b.y,b.x+b.w,b.y+b.h,fill,stroke,border);return;}
    HfPoint pts[28];for(int q=0;q<4;q++){float cx=(q==0||q==3)?b.x+r:b.x+b.w-r,cy=q<2?b.y+r:b.y+b.h-r;for(int j=0;j<7;j++){float a=(180+q*90+j*15)*3.14159265f/180;pts[q*7+j]={cx+r*std::cos(a),cy+r*std::sin(a)};}}
    if(fill>>24)d->polygon(pts,28,fill);if(border>0&&(stroke>>24))d->lines(pts,28,stroke,border,1);
}
// Lightweight UI-only bloom approximation: low-alpha halos behind a crisp theme-colored core.
static void devGlowStrip(const HfDraw* d,DevBox b,unsigned color,DevBox bounds,bool lit=true){
    if(b.w<=0||b.h<=0||!(color>>24))return;
    if(lit){
        for(int layer=0;layer<3;++layer){
            const float spread=6.f-2.f*layer;
            const unsigned alpha=((color>>24)*(layer==0?10u:layer==1?20u:34u))/255u;
            const float x=std::max(bounds.x,b.x-spread),y=std::max(bounds.y,b.y-spread);
            const float r=std::min(bounds.x+bounds.w,b.x+b.w+spread),bottom=std::min(bounds.y+bounds.h,b.y+b.h+spread);
            if(alpha&&r>x&&bottom>y)d->rect(x,y,r,bottom,(color&0x00ffffffu)|(alpha<<24),0,0);
        }
    }
    d->rect(b.x,b.y,b.x+b.w,b.y+b.h,color,0,0);
}
static void devDrawEdge(const HfDraw* d,DevBox b,unsigned accent){
    const float inset=std::min(2.f,b.h*.25f);
    devGlowStrip(d,{b.x,b.y+inset,std::min(3.f,b.w),b.h-2*inset},accent,b);
}
// Draw the selected face slightly inset and lower, without changing its hit area.
static DevBox devRecessedFace(DevBox b){
    const float inset=std::min({2.f,b.w*.12f,b.h*.12f});
    return {b.x+inset,b.y+inset,b.w-2*inset,b.h-inset};
}
// Selection has no surrounding outline: preserve the face/status fill and light only the edge.
// Return the drawn geometry so text, icons and the selection trim move with the face.
static DevBox devDrawColumnSelection(const HfDraw* d,DevBox b,unsigned fill,unsigned accent,float radius,bool recess=true){
    const DevBox face=recess?devRecessedFace(b):b;
    devDrawShape(d,face,fill,0,0,radius);
    devDrawEdge(d,face,accent);
    return face;
}
// Presentation only: use the game's directional convention for fine and coarse tuning.
[[maybe_unused]] static constexpr const char* devTunerLabel(int steps){
    return steps<0?(steps==-1?"<":"<<"):(steps==1?">":">>");
}
// Runtime search fields stay opaque black even with a previously saved design.
static constexpr unsigned devSearchFill=HF_RGBA(0,0,0,255);
[[maybe_unused]] static bool devBinaryLabel(const char* label){
    const std::string name(label);
    return name=="Yes"||name=="No"||name=="On"||name=="Off"||name=="YES"||name=="NO"||name=="ON"||name=="OFF";
}
// Binary controls use the value state, not the last click, to light the bottom rail.
static float devDrawBinaryButton(const HfDraw* d,DevBox b,const DevStyle& style,unsigned accent,bool selected,bool enabled,bool hover,bool focused){
    // Match the bundled ordinary button translucency (alpha 1). Do not turn a saved transparent face opaque.
    const unsigned neutral=HF_RGBA(32,32,39,1);
    const unsigned faceFill=((enabled?style.fill:style.disabledFill)&0x00ffffffu)|(neutral&0xff000000u);
    const unsigned stroke=focused&&enabled?HF_RGBA(171,168,178,255):hover&&enabled?HF_RGBA(100,97,108,255):style.outline;
    DevBox face=b;
    unsigned fill=faceFill;
    if(selected&&enabled){
        // Recess only the drawn face; the original hit area and layout stay fixed.
        // No solid backing: preserve the same translucent face when selected.
        face=devRecessedFace(b);
        fill=(faceFill&0xff000000u)|(((faceFill&0xffu)*3u/4u))|
             ((((faceFill>>8)&0xffu)*3u/4u)<<8)|((((faceFill>>16)&0xffu)*3u/4u)<<16);
    }
    devDrawShape(d,face,fill,stroke,style.border,style.radius);
    const float side=std::min(5.f,face.w*.18f);
    const float margin=std::min(3.f,face.h*.15f);
    const float rail=std::min(3.f,face.h*.16f);
    const float bottom=face.y+face.h-margin;
    const unsigned railColor=!enabled?HF_RGBA(53,51,59,255):selected?accent:HF_RGBA(87,85,94,255);
    devGlowStrip(d,{face.x+side,bottom-rail,face.w-2*side,rail},railColor,face,enabled&&selected);
    return face.y+(face.h-margin-rail)*.5f;
}
static void devLabel(const HfDraw* d,const std::string& id,const char* label,float x,float y,float font,unsigned col,unsigned face=0){DevStyle base;base.font=font;base.text=col;base.face=face;base.pad=0;base.border=0;auto s=devStyle(id,"text",base);const char* t=s.label.empty()?label:s.label.c_str();auto b=devBox({x,y-font/2,std::max(12.f,d->text_width(t,s.font,s.face)),font},s);if(!s.hidden){float tx=b.x+(s.align==1?b.w/2:s.align==2?b.w:0);d->text(tx,b.y+b.h/2,t,s.font,s.face,s.align,s.text);}devRegister(id,"text",label,b,base);}
static void devTrim(const HfDraw* d,const std::string& id,const char* name,DevBox b,unsigned col,unsigned outline=0,float border=0){DevStyle base;base.fill=col;base.outline=outline;base.border=border;auto s=devStyle(id,"trim",base);b=devBox(b,s);if(!s.hidden){
    // Only narrow trim elements emit light; broad header fills remain ordinary surfaces.
    if(std::min(b.w,b.h)<=8.f && s.fill>>24){
        DevBox bounds{b.x-6,b.y-6,b.w+12,b.h+12};
        devGlowStrip(d,b,s.fill,bounds);
    }else devDrawShape(d,b,s.fill,s.outline,s.border,s.radius);
}devRegister(id,"trim",name,b,base);}
// Outer menu frame geometry is independent of the inner content frame.
static constexpr float devOuterFrameBorder=3.f,devOuterFrameLeg=46.f;
// Keep the background and studio style, but draw the frame only at its four corners.
static void devCornerTrim(const HfDraw* d,const std::string& id,const char* name,DevBox b,unsigned col,unsigned outline,float border,float leg){
    DevStyle base;base.fill=col;base.outline=outline;base.border=border;
    auto s=devStyle(id,"trim",base);b=devBox(b,s);
    if(!s.hidden){
        if(s.fill>>24)devDrawShape(d,b,s.fill,0,0,s.radius);
        const float arm=std::min({leg,b.w*.25f,b.h*.25f});
        const float t=std::min(s.border,arm*.5f);
        if(t>0&&(s.outline>>24)){
            // Filled strips stay inside the frame, with no doubled alpha at the joins.
            const float x=b.x,y=b.y,r=x+b.w,bot=y+b.h;
            auto strip=[&](float x0,float y0,float x1,float y1){devGlowStrip(d,{x0,y0,x1-x0,y1-y0},s.outline,b);};
            strip(x,y,x+arm,y+t);strip(x,y+t,x+t,y+arm);
            strip(r-arm,y,r,y+t);strip(r-t,y+t,r,y+arm);
            strip(x,bot-t,x+arm,bot);strip(x,bot-arm,x+t,bot-t);
            strip(r-arm,bot-t,r,bot);strip(r-t,bot-arm,r,bot-t);
        }
    }
    devRegister(id,"trim",name,b,base);
}
// Continuous inner top/bottom rails with short inward-facing ends and open sides.
// Draw the union of each rail and its ends once per glow layer, then the crisp core.
static void devHorizontalTrim(const HfDraw* d,const std::string& id,const char* name,DevBox b,unsigned col,unsigned outline,float border,float leg){
    DevStyle base;base.fill=col;base.outline=outline;base.border=border;
    auto s=devStyle(id,"trim",base);b=devBox(b,s);
    // The shipped legacy crimson outline is the default theme accent, not a fixed color.
    const unsigned color=s.outline==HF_RGBA(254,0,0,255)?outline:s.outline;
    if(!s.hidden){
        if(s.fill>>24)devDrawShape(d,b,s.fill,0,0,s.radius);
        const float arm=std::min({leg,b.w*.25f,b.h*.25f});
        const float t=std::min(s.border,arm*.5f);
        if(t>0&&(color>>24)){
            const float x=b.x,y=b.y,r=x+b.w,bot=y+b.h;
            auto layer=[&](float spread,unsigned c){
                if(!(c>>24))return;
                const float depth=std::min(t+spread,b.h*.5f);
                const float reach=std::min(arm+spread,b.h*.5f);
                const float end=std::min(t+spread,b.w*.5f);
                auto strip=[&](float x0,float y0,float x1,float y1){
                    if(x1>x0&&y1>y0)d->rect(x0,y0,x1,y1,c,0,0);
                };
                strip(x,y,r,y+depth);
                strip(x,y+depth,x+end,y+reach);
                strip(r-end,y+depth,r,y+reach);
                strip(x,bot-depth,r,bot);
                strip(x,bot-reach,x+end,bot-depth);
                strip(r-end,bot-reach,r,bot-depth);
            };
            for(int i=0;i<3;++i){
                const unsigned alpha=((color>>24)*(i==0?10u:i==1?20u:34u))/255u;
                layer(6.f-2.f*i,(color&0x00ffffffu)|(alpha<<24));
            }
            layer(0,color);
        }
    }
    devRegister(id,"trim",name,b,base);
}
static int designPage;
[[maybe_unused]] static void devDecorations(const HfDraw* d){for(const auto& e:devOverrides){if(e.first.rfind("custom/",0)!=0)continue;
    const auto marker=e.first.find("/page-");if(marker!=std::string::npos && std::atoi(e.first.c_str()+marker+6)!=designPage)continue;
    // The saved Controls divider is shared by every Settings destination, retaining its Studio ID and style.
    if(e.first=="custom/shape/2" && !settings_navigation::isSettingsPage(designPage))continue;auto& s=e.second;if(e.first.rfind("custom/text/",0)==0){devLabel(d,e.first,"New text",60,75,s.font,PAPER);}else devTrim(d,e.first,"Custom shape",{60,75,150,24},ACCENT);}}
static bool devDragChanged=false;
static int studioGrid=1;
[[maybe_unused]] static void devUpdateDrag(const HfInput* i){if(!(i->down&HF_MOUSE_LEFT)){devDrag=devResize=devDragChanged=false;return;}if(!devDrag&&!devResize)return;float dx=i->x-devStartX,dy=i->y-devStartY;if(!devDragChanged&&std::abs(dx)+std::abs(dy)<1)return;auto n=devNode();if(!n)return;if(!devDragChanged){devCheckpoint();devDragChanged=true;}auto s=devCurrent();if(!s)return;*s=devStart;if(devDrag){s->x+=dx;s->y+=dy;}else{s->w+=dx;s->h+=dy;}if(studioGrid>1){auto snap=[](float v){return std::round(v/studioGrid)*studioGrid;};if(devDrag){s->x=snap(s->x);s->y=snap(s->y);}else{s->w=snap(s->w);s->h=snap(s->h);}}devClamp(*s);}
#ifdef HFE_STUDIO_INSPECTOR
#include "inspector.inc"
#endif
