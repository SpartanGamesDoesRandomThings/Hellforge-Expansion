// Private visual editor: presentation state only. No new game or SDK operations.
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
    if(!(in>>devLogoVisible>>devMerge>>devYesNo>>devNext))return;
    devOverrides.clear();devTypes.clear();flowOrders.clear();++layoutRevision;
    char type;std::string id;DevStyle s;
    while(in>>type>>std::quoted(id)){if(type=='O'){std::string key;if(!(in>>std::quoted(key)))break;flowOrders[id].push_back(key);continue;}if(!(in>>s.x>>s.y>>s.w>>s.h>>s.font>>s.pad>>s.border>>s.radius>>s.fill>>s.accent>>s.text>>s.outline>>s.hover>>s.pendingFill>>s.appliedFill>>s.disabledFill>>s.hidden>>s.align>>s.face>>s.mode>>std::quoted(s.label)))break;devClamp(s);if(id.size()<512&&(type=='I'||type=='T'))(type=='I'?devOverrides:devTypes)[id]=s;}}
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
static void devLabel(const HfDraw* d,const std::string& id,const char* label,float x,float y,float font,unsigned col,unsigned face=0){DevStyle base;base.font=font;base.text=col;base.face=face;base.pad=0;base.border=0;auto s=devStyle(id,"text",base);const char* t=s.label.empty()?label:s.label.c_str();auto b=devBox({x,y-font/2,std::max(12.f,d->text_width(t,s.font,s.face)),font},s);if(!s.hidden){float tx=b.x+(s.align==1?b.w/2:s.align==2?b.w:0);d->text(tx,b.y+b.h/2,t,s.font,s.face,s.align,s.text);}devRegister(id,"text",label,b,base);}
static void devTrim(const HfDraw* d,const std::string& id,const char* name,DevBox b,unsigned col,unsigned outline=0,float border=0){DevStyle base;base.fill=col;base.outline=outline;base.border=border;auto s=devStyle(id,"trim",base);b=devBox(b,s);if(!s.hidden)devDrawShape(d,b,s.fill,s.outline,s.border,s.radius);devRegister(id,"trim",name,b,base);}
static int designPage;
[[maybe_unused]] static void devDecorations(const HfDraw* d){for(const auto& e:devOverrides){if(e.first.rfind("custom/",0)!=0)continue;
    const auto marker=e.first.find("/page-");if(marker!=std::string::npos && std::atoi(e.first.c_str()+marker+6)!=designPage)continue;
    if(e.first=="custom/shape/2" && designPage!=2)continue;auto& s=e.second;if(e.first.rfind("custom/text/",0)==0){devLabel(d,e.first,"New text",60,75,s.font,PAPER);}else devTrim(d,e.first,"Custom shape",{60,75,150,24},ACCENT);}}
static bool devDragChanged=false;
static int studioGrid=1;
[[maybe_unused]] static void devUpdateDrag(const HfInput* i){if(!(i->down&HF_MOUSE_LEFT)){devDrag=devResize=devDragChanged=false;return;}if(!devDrag&&!devResize)return;float dx=i->x-devStartX,dy=i->y-devStartY;if(!devDragChanged&&std::abs(dx)+std::abs(dy)<1)return;auto n=devNode();if(!n)return;if(!devDragChanged){devCheckpoint();devDragChanged=true;}auto s=devCurrent();if(!s)return;*s=devStart;if(devDrag){s->x+=dx;s->y+=dy;}else{s->w+=dx;s->h+=dy;}if(studioGrid>1){auto snap=[](float v){return std::round(v/studioGrid)*studioGrid;};if(devDrag){s->x=snap(s->x);s->y=snap(s->y);}else{s->w=snap(s->w);s->h=snap(s->h);}}devClamp(*s);}
#ifdef HFE_STUDIO_INSPECTOR
#include "inspector.inc"
#endif
