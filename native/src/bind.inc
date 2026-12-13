// One action in this process. The optional Lua addon owns the Bingus binding;
// without it only the configured shortcut is sampled while the game has focus.
static volatile LONG* bindingWire;
static std::atomic<unsigned> openKey{VK_F7};
static std::atomic<bool> visible{}, capturing{};
static bool waitingForRelease;
#include "ammo_wheel_shortcuts.h"
#include "ammo_wheel_display.h"
void ammo_native_cycle_mode(unsigned);
static unsigned ammoCycleMode=1;
static unsigned ammoDisplayKeys[2]={0,0};
static unsigned ammoDisplayX=50,ammoDisplayY=50,ammoDisplayScale=100,ammoDisplayDelay=350;
static std::atomic<bool> ammoDisplayVisible{};
static int ammoDisplayScreen=0;
static bool displayKeyUsed(unsigned k){return k&&(k==ammoDisplayKeys[0]||k==ammoDisplayKeys[1]);}
static void saveDisplayKey(unsigned i,unsigned k){ammoDisplayKeys[i]=k;preference(i?L"ammoDisplayPad":L"ammoDisplayKey",k);}

static ammo_wheel::ShortcutKeys ammoKeys{}; // defaults loaded after existing bindings
static int capturingAmmo=-1;
static bool ammoKeyUsed(unsigned k){return k&&std::find(ammoKeys.begin(),ammoKeys.end(),k)!=ammoKeys.end();}
static constexpr const wchar_t* ammoKeyNames[]={L"native",L"extra1",L"extra2",L"extra3",L"cycle"};
static constexpr const char* ammoActionNames[]={"Native ammunition","Additional ammo 1","Additional ammo 2","Additional ammo 3","Cycle ammunition"};
static void saveAmmoKey(unsigned i,unsigned k){
    ammoKeys[i]=k;
    if(!WritePrivateProfileStringW(L"ammoKeys",ammoKeyNames[i],std::to_wstring(k).c_str(),pref))
        strcpy(message,"Binding changed for this session; preference could not be saved.");
    else strcpy(message,k?"Ammunition binding saved.":"Ammunition binding cleared.");
}
static int screenId;
static LONG observedEdge, sentRequest;
static unsigned requestedKey;
static constexpr const char* padNames[]={"D-pad up","D-pad down","D-pad left","D-pad right","Start","Back","Left stick","Right stick","Left shoulder","Right shoulder","A","B","X","Y","Left trigger","Right trigger"};
static unsigned padButtons(){
    using Reader=DWORD (WINAPI*)(DWORD,XINPUT_STATE*);
    static Reader read=[]()->Reader{
        for(auto name:{L"xinput1_4.dll",L"xinput9_1_0.dll"}){
            auto lib=LoadLibraryExW(name,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
            if(lib){auto fn=GetProcAddress(lib,"XInputGetState");if(fn)return reinterpret_cast<Reader>(fn);FreeLibrary(lib);}
        }
        return nullptr;
    }();
    if(!read)return 0;
    unsigned result=0;
    for(DWORD i=0;i<XUSER_MAX_COUNT;i++){
        XINPUT_STATE state{};if(read(i,&state)!=ERROR_SUCCESS)continue;
        auto &p=state.Gamepad;
        result|=(p.wButtons&0x3ff)|((p.wButtons&0xf000)>>2);
        if(p.bLeftTrigger>XINPUT_GAMEPAD_TRIGGER_THRESHOLD)result|=1u<<14;
        if(p.bRightTrigger>XINPUT_GAMEPAD_TRIGGER_THRESHOLD)result|=1u<<15;
    }
    return result;
}
static std::string keyName(unsigned k){
    if(k>=256&&k<272)return std::string("Controller ")+padNames[k-256];
    if(k>=VK_F1&&k<=VK_F24)return "F"+std::to_string(k-VK_F1+1);
    if((k>='0'&&k<='9')||(k>='A'&&k<='Z'))return std::string(1,(char)k);
    if(k==VK_LBUTTON)return "Mouse left";if(k==VK_RBUTTON)return "Mouse right";if(k==VK_MBUTTON)return "Mouse middle";
    if(k==VK_XBUTTON1||k==VK_XBUTTON2)return k==VK_XBUTTON1?"Mouse 4":"Mouse 5";
    char name[96]={};LONG scan=MapVirtualKeyA(k,MAPVK_VK_TO_VSC)<<16;
    if(k>=VK_PRIOR&&k<=VK_DOWN)scan|=1<<24;
    return GetKeyNameTextA(scan,name,sizeof name)?name:"Key "+std::to_string(k);
}
static void rememberKey(unsigned k){
    openKey=k;wchar_t buf[16];swprintf(buf,16,L"%u",k);
    if(!pref[0]||!WritePrivateProfileStringW(L"screen",L"key",buf,pref))
        strcpy(message,"Key changed for this session. Could not save the preference.");
}
static std::atomic<ULONGLONG> fpChangedAt{};
static void setFpv(bool on){
    fpChangedAt=GetTickCount64();
    fpRequested.store(on);preference(L"fpEnabled",on);
    api->log(owner,"Expansion first-person preference %s",on?"enabled":"disabled");
}
static void setOpenKey(unsigned k){
    if(presetBindings.count(k)){strcpy(message,"This key is assigned to a preset.");return;}
    if(ammoKeyUsed(k)||displayKeyUsed(k)){strcpy(message,"This key is assigned to ammunition.");return;}
    if(k && k==fpKey){strcpy(message,"This key is assigned to first person.");return;}
    if(k==VK_F8){strcpy(message,"F8 is reserved for HellForge Editor.");return;}
    if(k==VK_ESCAPE||!k||k==255||k>=272)return;
    if(bindingWire && bindingWire[0]){
        requestedKey=k;bindingWire[3]=(LONG)k;sentRequest=InterlockedIncrement(bindingWire+2);
        strcpy(message,"Waiting for Mod Bindings Menu to save the key.");
    }else{rememberKey(k);snprintf(message,sizeof message,"Open key: %s",keyName(k).c_str());}
}
static void bindingInit(){
    char name[100];snprintf(name,sizeof name,"Local\\HFE.FieldEditor.Binding.v1.%lu",GetCurrentProcessId());
    HANDLE h=CreateFileMappingA(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,32,name);
    if(h){bindingWire=(volatile LONG*)MapViewOfFile(h,FILE_MAP_WRITE|FILE_MAP_READ,0,0,32);CloseHandle(h);}
}
static std::set<unsigned> reportedPresetKeys;
static void scanPresetKeys(){
    reportedPresetKeys.clear();
    auto scan=[&](std::string line){
        for(char& c:line)c=(char)tolower((unsigned char)c);
        for(size_t i=0;i+1<line.size();++i){
            if(line[i]!='f'||(i && isalnum((unsigned char)line[i-1]))||!isdigit((unsigned char)line[i+1]))continue;
            char* end=nullptr;long n=strtol(line.c_str()+i+1,&end,10);
            if(n<1||n>24||isalnum((unsigned char)*end))continue;
            long last=n;
            if(end[0]=='-'&&end[1]=='f'&&isdigit((unsigned char)end[2])){long v=strtol(end+2,nullptr,10);if(v>=n&&v<=24)last=v;}
            for(long j=n;j<=last;j++)reportedPresetKeys.insert(VK_F1+(unsigned)j-1);
        }
    };
    wchar_t cloud[MAX_PATH]{};DWORD len=GetEnvironmentVariableW(L"HELLFORGE_CLOUD_DIR",cloud,MAX_PATH);
    if(len&&len<MAX_PATH){std::string controls;if(hfjson::ReadFile((fs::path(cloud)/L"input_settings.config").wstring(),&controls))scan(controls);}
    auto root=api->logs_folder(owner);std::error_code ec;if(!root)return;
    for(auto& entry:fs::directory_iterator(hfjson::Wide(root),ec)){
        auto n=entry.path().filename().u8string();
        if(n.rfind("mod-",0)!=0||entry.path().extension()!=".log"||n=="mod-hfe.field-console.log")continue;
        std::ifstream file(entry.path(),std::ios::binary);std::string line;
        for(int i=0;i<800 && std::getline(file,line);i++){
            std::string lower=line;for(char& c:lower)c=(char)tolower((unsigned char)c);
            if(lower.find("hotkey")!=std::string::npos||lower.find("bind")!=std::string::npos||lower.find("keys ")!=std::string::npos||lower.find("opens")!=std::string::npos)scan(line);
        }
    }
}
static int presetKeyConflict(unsigned key){
    return key==fpKey.load()||key==openKey.load()||key==VK_F8||key==VK_F9||reportedPresetKeys.count(key)||ammoKeyUsed(key)||displayKeyUsed(key);
}
static void beginPresetCapture(){
    scanPresetKeys();
    waitingForRelease=true;assigningKey=true;capturing=true;
}
static void capturePreset(const HfInput* in){
    const unsigned pad=padButtons();
    const bool side1=(GetAsyncKeyState(VK_XBUTTON1)&0x8000)!=0;
    const bool side2=(GetAsyncKeyState(VK_XBUTTON2)&0x8000)!=0;
    unsigned key=in->key_count?in->keys[0]:0;
    if(key==VK_ESCAPE){assigningKey=false;capturing=false;return;}
    if(waitingForRelease){
        if(in->down||pad||side1||side2)return;
        waitingForRelease=false;
    }
    if(!key){
        if(in->pressed&HF_MOUSE_LEFT)key=VK_LBUTTON;
        else if(in->pressed&HF_MOUSE_RIGHT)key=VK_RBUTTON;
        else if(in->pressed&HF_MOUSE_MIDDLE)key=VK_MBUTTON;
        else if(side1)key=VK_XBUTTON1;
        else if(side2)key=VK_XBUTTON2;
        else for(unsigned i=0;i<16;++i)if(pad&(1u<<i)){key=256+i;break;}
    }
    if(!key)return;
    assigningKey=false;capturing=false;
    if(!preset_library::usableKey(key)||presetKeyConflict(key)){
        snprintf(message,sizeof message,"%s is reserved or already in use.",keyName(key).c_str());return;
    }
    if(selectedFile.empty()){strcpy(message,"Select a saved preset first.");return;}
    auto token=presetToken(selectedFile);
    auto group=presetBindings.count(key)?presetBindings.at(key):PresetGroup{};
    if(std::find(group.begin(),group.end(),token)==group.end())group.push_back(token);
    if(bindPreset(key,group)&&forgetBinding(token,"",key))
        snprintf(message,sizeof message,"%s now has %zu preset(s).",keyName(key).c_str(),group.size());
}

static int presetNoticeScreen=0;
static std::string presetNotice;
static ULONGLONG presetNoticeUntil=0;
static void notifyPreset(const std::string& label){
    presetNotice=label;presetNoticeUntil=GetTickCount64()+2500;
}
static int drawPresetNotice(void*,const HfDraw* d,const HfInput* in,float){
    if(in->closing)return 0;
    std::lock_guard<std::recursive_mutex> lock(editorMutex);
    if(visible.load()||capturing.load()||GetTickCount64()>=presetNoticeUntil||d->width<120||d->height<80)return 1;
    const float mid=d->width*.5f,top=std::max(12.f,d->height*.04f);
    auto text=fitExternalText(d,presetNotice,std::min(680.f,d->width-64));
    const float half=d->text_width(text.c_str(),18,0)*.5f+16;
    d->rect(mid-half,top,mid+half,top+40,HF_RGBA(10,10,14,240),0,0);
    d->rect(mid-half,top,mid-half+4,top+40,ACCENT,0,0);
    d->text(mid,top+20,text.c_str(),18,0,1,PAPER);
    return 1;
}
static void pollPresets(HfMod* mod,bool foreground,unsigned pad){
    static preset_library::ShortcutEdges edges;
    static bool shown=false;
    bool show=false;
    {
        std::lock_guard<std::recursive_mutex> lock(editorMutex);
        const bool enabled=foreground&&!visible.load()&&!capturing.load();
        if(!enabled)presetNoticeUntil=0;
        const unsigned key=edges.sample(presetBindings,enabled,[&](unsigned k){
            return k>=256?(pad&(1u<<(k-256)))!=0:(GetAsyncKeyState(k)&0x8000)!=0;
        });
        if(key&&!presetKeyConflict(key)){
            if(!pending.empty()){
                strcpy(message,"Finish pending edits before applying a preset shortcut.");
                notifyPreset(message);
            }else{
                prepareBrowser();scanFiles();
                notifyPreset("No readable preset on "+keyName(key));
                if(!presetScanFailed){
                    std::string active;
                    const auto filenameOnDisk=hfjson::Wide(activeName)+L".hd2rpreset.json";
                    for(const auto& file:presetFiles)if(!_wcsicmp(file.filename().c_str(),filenameOnDisk.c_str())){
                        active=presetToken(file);break;
                    }
                    for(const auto& token:preset_library::cycle(presetBindings.at(key),active)){
                        auto found=std::find_if(presetFiles.begin(),presetFiles.end(),[&](const auto& file){return presetToken(file)==token;});
                        if(found==presetFiles.end())continue;
                        selectPreset(*found);
                        if(!loadNamed(*found))continue;
                        if(!pending.empty())applyPending();
                        if(!pending.empty()||activeName!=presetName)notifyPreset("Switch incomplete. Review pending changes.");
                        else notifyPreset(keyName(key)+"  |  Preset: "+activeName);
                        break;
                    }
                }
            }
        }
        show=enabled&&GetTickCount64()<presetNoticeUntil;
    }
    if(presetNoticeScreen&&shown!=show){shown=show;api->screen_show(mod,presetNoticeScreen,show?1:0);}
}
static void watchBinding(HfMod* mod,float,void*){
    bool linked=bindingWire&&bindingWire[0];LONG edge=bindingWire?bindingWire[1]:0;
    static bool held=true;static unsigned previousKey=0;
    unsigned k=openKey.load();bool down=k>=256?(padButtons()&(1u<<(k-256)))!=0:(GetAsyncKeyState(k)&0x8000)!=0;
    DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
    if(pid==GetCurrentProcessId()&&!capturing.load() &&
       (linked?edge!=observedEdge:(down&&!held&&previousKey==k)))api->screen_show(mod,screenId,!visible.load());
    static unsigned lastFpvKey=0;
    static bool fpHeld=false;
    unsigned shortcut=fpKey.load();
    bool fpDown=shortcut && (GetAsyncKeyState(shortcut)&0x8000);
    static ULONGLONG releasedAt=0;
    auto now=GetTickCount64();
    if(!fpDown && fpHeld)releasedAt=now;
    if(fpDown && !fpHeld && now-releasedAt>=100 && now-fpChangedAt.load()>=350 && shortcut==lastFpvKey && shortcut!=k && pid==GetCurrentProcessId() &&
       !visible.load() && !capturing.load()){
        api->log(mod,"First-person shortcut pressed: %u",shortcut);
        setFpv(!fpRequested.load());
    }
    fpHeld=fpDown;lastFpvKey=shortcut;
    bool showAmmoDisplay=false;
    const unsigned pad=padButtons();
    {
        std::lock_guard<std::recursive_mutex> lock(editorMutex);
        static ammo_wheel::ShortcutEdges edges;
        static ammo_wheel::DisplayHold holdDisplay;
        static unsigned previousDisplayKeys[2]={0,0};
        auto effective=ammoKeys;
        std::array<bool,ammo_wheel::shortcutCount> levels{};
        for(unsigned i=0;i<effective.size();++i){
            const unsigned key=effective[i];
            if(!ammo_wheel::validShortcut(key)||key==openKey||key==fpKey||
               presetBindings.count(key)||reportedPresetKeys.count(key)||displayKeyUsed(key)){effective[i]=0;continue;}
            levels[i]=key>=256?(pad&(1u<<(key-256)))!=0:(GetAsyncKeyState(key)&0x8000)!=0;
        }
        const bool foreground=pid==GetCurrentProcessId()&&!visible.load()&&!capturing.load();
        const auto view=ammo_equipped_preview();
        const bool mission=api->game_state(mod)==HF_STATE_MISSION;
        const auto choices=view.choices();
        static uint64_t observedResource=0;
        static uint32_t observedEntity=0;
        static size_t observedChoices=0;
        if(mission&&(observedResource!=view.resource||observedEntity!=view.entity||observedChoices!=choices.size())){
            observedResource=view.resource;observedEntity=view.entity;observedChoices=choices.size();
            api->log(mod,"HFE ammo input context: weapon=%s entity=%u choices=%u available=%d",view.weapon.c_str(),view.entity,(unsigned)choices.size(),int(view.available()));
        }
        bool holdDown=false;
        for(unsigned key:ammoDisplayKeys)if(ammo_wheel::validShortcut(key)&&key!=openKey&&key!=fpKey&&!ammoKeyUsed(key)&&!presetBindings.count(key))
            holdDown|=key>=256?(pad&(1u<<(key-256)))!=0:(GetAsyncKeyState(key)&0x8000)!=0;
        const bool sameKeys=previousDisplayKeys[0]==ammoDisplayKeys[0]&&previousDisplayKeys[1]==ammoDisplayKeys[1];
        previousDisplayKeys[0]=ammoDisplayKeys[0];previousDisplayKeys[1]=ammoDisplayKeys[1];
        showAmmoDisplay=holdDisplay.update(holdDown,foreground&&sameKeys&&ammoDisplayScreen&&view.available()&&choices.size()>1&&mission,now,view.context(),ammoDisplayDelay);
        auto action=edges.update(effective,levels,foreground&&view.available()&&view.session&&mission);
        if(action){
            auto req=ammo_wheel::shortcutRequest(ammo_equipped_preview(),*action);
            const bool queued=req&&ammo_request_extra(*req);
            api->log(mod,"HFE ammo shortcut: action=%u weapon=%s queued=%d",*action,view.weapon.c_str(),int(queued));
        }
    }
    if(ammoDisplayScreen&&ammoDisplayVisible.exchange(showAmmoDisplay)!=showAmmoDisplay){
        api->screen_show(mod,ammoDisplayScreen,showAmmoDisplay?1:0);
        api->log(mod,"HFE ammo column %s (screen %d)",showAmmoDisplay?"shown":"hidden",ammoDisplayScreen);
    }
    pollPresets(mod,pid==GetCurrentProcessId(),pad);
    held=down;previousKey=k;observedEdge=edge;
}
static void captureBinding(const HfInput* in){
    if(waitingForRelease){if(!in->down&&!padButtons())waitingForRelease=false;return;}
    unsigned k=in->key_count?in->keys[0]:0;
    if(capturingFpv && capturingAmmo<0){
        if(!k)return;
        if(k!=VK_ESCAPE){
            if(k<8 || k>=255 || k==openKey || k==VK_F8 || k==VK_F9 || presetBindings.count(k) || ammoKeyUsed(k) || displayKeyUsed(k)){
                strcpy(message,"That key is reserved or already assigned.");capturing=false;return;
            }
            fpKey=k;preference(L"fpKey",k);
        }
        capturing=false;return;
    }
    if(!k){if(in->pressed&HF_MOUSE_LEFT)k=VK_LBUTTON;else if(in->pressed&HF_MOUSE_RIGHT)k=VK_RBUTTON;
        else if(in->pressed&HF_MOUSE_MIDDLE)k=VK_MBUTTON;
        else if(GetAsyncKeyState(VK_XBUTTON1)&0x8000)k=VK_XBUTTON1;else if(GetAsyncKeyState(VK_XBUTTON2)&0x8000)k=VK_XBUTTON2;}
    if(!k){unsigned mask=padButtons();for(unsigned i=0;i<16;i++)if(mask&(1u<<i)){k=256+i;break;}}
    if(k){
        if(capturingAmmo>=0){
            const unsigned i=static_cast<unsigned>(capturingAmmo);
            if(k!=VK_ESCAPE){
                if(i>=ammo_wheel::shortcutCount){
                    const unsigned device=i-ammo_wheel::shortcutCount;
                    if(device>1||!ammo_wheel::validShortcut(k)||((k>=256)!=(device==1))||
                       k==openKey||k==fpKey||ammoKeyUsed(k)||presetBindings.count(k))
                        strcpy(message,"Choose the existing weapon-menu binding for this device.");
                    else {saveDisplayKey(device,k);strcpy(message,"Display-only menu hold binding saved.");}
                }else if(!ammo_wheel::validShortcut(k)||k==openKey||k==fpKey||presetBindings.count(k)||
                   reportedPresetKeys.count(k)||displayKeyUsed(k)||(ammoKeyUsed(k)&&ammoKeys[i]!=k))
                    strcpy(message,"That key is reserved or already assigned.");
                else saveAmmoKey(i,k);
            }
            capturingAmmo=-1;
        }else setOpenKey(k);
        capturing=false;
    }
}

// The stock editor toggles in its window message handler. Limit this filter to
// the game window's own message queue and the one stock shortcut while modal.
static HHOOK f8Filter;
static HWND gameWindow;
static LRESULT CALLBACK modalShortcut(int code,WPARAM remove,LPARAM ptr){
    if(code==HC_ACTION && remove==PM_REMOVE && visible.load()){
        auto m=reinterpret_cast<MSG*>(ptr);
        if(m->hwnd==gameWindow && m->wParam==VK_F8 &&
           (m->message==WM_KEYDOWN||m->message==WM_KEYUP||m->message==WM_SYSKEYDOWN||m->message==WM_SYSKEYUP))
            m->message=WM_NULL;
    }
    return CallNextHookEx(nullptr,code,remove,ptr);
}
static void openedScreen(void*,int shown){
    hfecapture::editorOpen=shown!=0;
    bool wasVisible=visible.exchange(shown!=0);if(wasVisible!=(shown!=0))sessionCapture.record("editor","","",shown?"opened":"closed");if(hoverEnabled&&(shown||wasVisible))playPending=shown?3:6;
    if(!shown){runnerAudioPage=false;capturing=false;capturingAmmo=-1;if(f8Filter){UnhookWindowsHookEx(f8Filter);f8Filter=nullptr;}return;}
    if(tab==1)scanFiles(); // Reopening the overlay on Presets must refresh the library too.
    HWND window=GetForegroundWindow();DWORD pid=0;DWORD thread=GetWindowThreadProcessId(window,&pid);
    if(pid==GetCurrentProcessId()&&thread&&!f8Filter){
        gameWindow=window;f8Filter=SetWindowsHookExW(WH_GETMESSAGE,modalShortcut,nullptr,thread);
        if(!f8Filter)api->log(owner,"F8 modal shortcut filter unavailable.");
    }
}
