// Game thread owns the streaming device. UI exchanges only commands and status.
static std::atomic<int> arcadeRequest{-1},arcadeCurrent{-1},arcadeMode{arcade_music::Shuffle};
static std::atomic<bool> arcadeFallback{false};
static bool streamArcade(int gain,bool shutdown){
    using namespace arcade_music;
    static Queue queue(static_cast<uint32_t>(GetTickCount64()));
    static bool opened=false;
    static int volume=-1,failures=0;
    static ULONGLONG pollAt=0;
    const auto now=GetTickCount64();
    int request=arcadeRequest.exchange(-1);
    if(request>=0){
        if(request<count)queue.select(request);
        else queue.advance(static_cast<Mode>(arcadeMode.load()),true);
        arcadeCurrent=queue.current;
        failures=0;arcadeFallback=false;
    }
    if(!gain&&!opened){failures=0;return false;}
    if(!waveModule)waveModule=LoadLibraryExW(L"winmm.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!waveModule){arcadeFallback=true;return false;}
    static auto send=reinterpret_cast<decltype(&mciSendStringW)>(GetProcAddress(waveModule,"mciSendStringW"));
    if(!send){arcadeFallback=true;return false;}
    auto closeStream=[](){
        if(opened)send(L"close hfe_arcade",nullptr,0,nullptr);
        opened=false;volume=-1;
    };
    if(!gain||shutdown||request>=0)closeStream();
    if(!gain||shutdown){failures=0;return false;}
    if(failures>=count)return false;
    if(opened&&now>=pollAt){
        wchar_t state[32]={};
        pollAt=now+250;
        bool error=send(L"status hfe_arcade mode",state,32,nullptr)!=0;
        if(error||wcscmp(state,L"stopped")==0){
            closeStream();
            queue.advance(static_cast<Mode>(arcadeMode.load()),error);
        }
    }
    bool start=!opened;
    if(start){
        if(queue.current<0)queue.advance(Shuffle);
        auto path=arcadeFolder/tracks[queue.current].file;
        auto cmd=L"open \""+path.wstring()+L"\" type mpegvideo alias hfe_arcade";
        opened=send(cmd.c_str(),nullptr,0,nullptr)==0;
        pollAt=now+250;
    }
    if(opened&&gain!=volume){
        auto cmd=L"setaudio hfe_arcade volume to "+std::to_wstring(gain*10);
        if(send(cmd.c_str(),nullptr,0,nullptr))closeStream();
        else volume=gain;
    }
    if(!opened||(start&&send(L"play hfe_arcade",nullptr,0,nullptr))){
        closeStream();
        queue.advance(static_cast<Mode>(arcadeMode.load()),true);
        arcadeFallback=++failures>=count;
        return !arcadeFallback.load();
    }
    failures=0;arcadeFallback=false;arcadeCurrent=queue.current;
    return true;
}
