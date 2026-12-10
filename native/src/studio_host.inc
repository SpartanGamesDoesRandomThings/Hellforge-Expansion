
static void writeStudioFrame(std::ostream& out){
    for(const auto& n:devNodes){const auto& s=n.base;
        out<<"N "<<std::quoted(n.id)<<' '<<std::quoted(n.kind)<<' '<<std::quoted(n.name)<<' '<<n.b.x<<' '<<n.b.y<<' '<<n.b.w<<' '<<n.b.h<<' '
           <<s.x<<' '<<s.y<<' '<<s.w<<' '<<s.h<<' '<<s.font<<' '<<s.pad<<' '<<s.border<<' '<<s.radius<<' '<<s.fill<<' '<<s.accent<<' '<<s.text<<' '<<s.outline<<' '<<s.hover<<' '<<s.pendingFill<<' '<<s.appliedFill<<' '<<s.disabledFill<<' '<<s.hidden<<' '<<s.align<<' '<<s.face<<' '<<s.mode<<' '<<std::quoted(s.label)<<'\n';}
    for(const auto& p:flowSlots)out<<"F "<<std::quoted(p.group)<<' '<<std::quoted(p.key)<<' '<<p.box.x<<' '<<p.box.y<<' '<<p.box.w<<' '<<p.box.h<<'\n';
    for(const auto& g:frameOrders)for(const auto& k:g.second)out<<"O "<<std::quoted(g.first)<<' '<<std::quoted(k)<<'\n';
    for(const auto& p:splitters)out<<"S "<<std::quoted(p.left)<<' '<<std::quoted(p.right)<<' '<<p.x<<' '<<p.a<<' '<<p.b<<' '<<p.units<<'\n';
}
using StudioFrame=int(*)(const HfDraw*,const HfInput*,int,const char*,const char*,void(*)(const char*,int));
static void acceptStudioDesign(const char* text,int save){
    std::istringstream stream(text);readDesign(stream);if(save){devSave();sessionCapture.record("studio_design","","","save requested");}
}
static int drawStudioFrame(const HfDraw* draw,const HfInput* in,bool opening){
    HMODULE mod=nullptr;
    if(!GetModuleHandleExW(0,L"hfe_dev_studio.dll",&mod))return 0;
    auto frame=reinterpret_cast<StudioFrame>(GetProcAddress(mod,"hfe_studio_frame_v1"));
    int mode=0;if(frame){std::ostringstream nodes;nodes<<std::setprecision(9);writeStudioFrame(nodes);
        auto initial=opening?devSerialize():std::string();auto snapshot=nodes.str();mode=frame(draw,in,designPage,opening?initial.c_str():nullptr,snapshot.c_str(),acceptStudioDesign);}
    FreeLibrary(mod);return mode;
}
