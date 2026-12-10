// Full viewport, before the scaled foreground. Never request either capture API.
enum class MenuBackdropMode { None, Opaque, LiveDim };
static MenuBackdropMode menuBackdropMode(const HfDraw* host,bool closing,bool opaque){
    if(closing || !host || host->width<=0 || host->height<=0)return MenuBackdropMode::None;
    if(opaque)return MenuBackdropMode::Opaque;
    return MenuBackdropMode::LiveDim;
}
[[maybe_unused]] static const char* menuBackdropModeName(MenuBackdropMode mode){
    switch(mode){
        case MenuBackdropMode::None:return "closed";
        case MenuBackdropMode::Opaque:return "opaque";
        case MenuBackdropMode::LiveDim:return "live dim only";
    }
    return "unknown";
}
static MenuBackdropMode drawMenuBackdrop(const HfDraw* host,bool closing,bool opaque){
    const auto mode=menuBackdropMode(host,closing,opaque);
    switch(mode){
        case MenuBackdropMode::Opaque:
            if(host->rect)host->rect(0,0,host->width,host->height,HF_RGBA(14,13,15,255),0,0);
            break;
        case MenuBackdropMode::LiveDim:
            // Preserve the moving scene with the existing 32% black tint.
            if(host->rect)host->rect(0,0,host->width,host->height,HF_RGBA(0,0,0,82),0,0);
            break;
        default:break;
    }
    return mode;
}
