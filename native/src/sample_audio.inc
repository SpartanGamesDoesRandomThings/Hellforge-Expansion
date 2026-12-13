#include "arcade_playlist.h"
static std::filesystem::path arcadeFolder;
#include <mmsystem.h>
#include "runner_music.h"
struct CueSample {std::string name;WAVEFORMATEX format{};std::vector<short> pcm;};
static std::vector<CueSample> samples;
static std::atomic<int> cueGain[8];
static CueSample runnerMusic;
static std::atomic<int> runnerGain[3]={{runner_music::defaultGain[0]},{runner_music::defaultGain[1]},{runner_music::defaultGain[2]}};
static bool readSample(const std::filesystem::path& path,CueSample& sample){
    std::ifstream f(path,std::ios::binary);
    char header[12],id[4];uint32_t size;
    if(!f.read(header,sizeof header)||memcmp(header,"RIFF",4)||memcmp(header+8,"WAVE",4))return false;
    while(f.read(id,4)&&f.read(reinterpret_cast<char*>(&size),4)){
        if(size>4000000)return false;
        if(!memcmp(id,"fmt ",4)&&size>=16){
            if(!f.read(reinterpret_cast<char*>(&sample.format),16))return false;
            f.seekg(size-16,std::ios::cur);
        }else if(!memcmp(id,"data",4)&&size%2==0){
            sample.pcm.resize(size/2);
            if(!f.read(reinterpret_cast<char*>(sample.pcm.data()),size))return false;
        }else f.seekg(size,std::ios::cur);
        if(size&1)f.seekg(1,std::ios::cur);
    }
    const auto& fmt=sample.format;
    return fmt.wFormatTag==WAVE_FORMAT_PCM && (fmt.nChannels==1||fmt.nChannels==2) &&
        fmt.wBitsPerSample==16 && fmt.nBlockAlign==fmt.nChannels*2 &&
        fmt.nSamplesPerSec && !sample.pcm.empty() && sample.pcm.size()%fmt.nChannels==0;
}
// Keep the original custom WAV and synthesized loop as offline fallback.
static void loadRunnerMusic(const std::filesystem::path& folder){
    arcadeFolder=folder/L"arcade";
    CueSample custom;
    if(readSample(folder/L"runner-custom.wav",custom)){runnerMusic=std::move(custom);return;}
    runnerMusic={};
    auto& fmt=runnerMusic.format;
    fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=1;fmt.nSamplesPerSec=runner_music::sampleRate;
    fmt.wBitsPerSample=16;fmt.nBlockAlign=2;fmt.nAvgBytesPerSec=fmt.nSamplesPerSec*2;
    runnerMusic.pcm=runner_music::compose();
}
static void loadSamples(const std::filesystem::path& folder){
    std::error_code ec;
    for(const auto& file:std::filesystem::directory_iterator(folder,ec)){
        if(file.path().extension()!=L".wav" || file.file_size(ec)>4000000 || ec)continue;
        CueSample sample;sample.name=file.path().stem().u8string();
        if(readSample(file.path(),sample))samples.push_back(std::move(sample));
    }
    std::sort(samples.begin(),samples.end(),[](const auto& a,const auto& b){return a.name<b.name;});
}
struct Voice{HWAVEOUT device{};WAVEHDR header{};std::vector<short> pcm;};
static Voice voices[4];
static HMODULE waveModule;
#define WAVE_PROC(name) static auto name##Fn=(decltype(&name))GetProcAddress(waveModule,#name)
static void cleanSamples(bool stop=false){
    if(!waveModule)return;WAVE_PROC(waveOutUnprepareHeader);WAVE_PROC(waveOutClose);WAVE_PROC(waveOutReset);
    for(auto& v:voices)if(v.device){
        if(stop)waveOutResetFn(v.device);
        if(v.header.dwFlags&WHDR_DONE){waveOutUnprepareHeaderFn(v.device,&v.header,sizeof v.header);waveOutCloseFn(v.device);v.device=nullptr;}
    }
}
static bool playVoice(Voice& v,const CueSample& s,int gain,bool loop){
    if(v.device || gain<=0 || s.pcm.empty())return false;
    if(!waveModule)waveModule=LoadLibraryExW(L"winmm.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!waveModule)return false;
    WAVE_PROC(waveOutOpen);WAVE_PROC(waveOutPrepareHeader);WAVE_PROC(waveOutWrite);WAVE_PROC(waveOutUnprepareHeader);WAVE_PROC(waveOutClose);
    if(waveOutOpenFn(&v.device,WAVE_MAPPER,&s.format,0,0,CALLBACK_NULL))return false;
    v.pcm=s.pcm;for(auto& value:v.pcm)value=short(value*gain/100);
    v.header={};v.header.lpData=reinterpret_cast<char*>(v.pcm.data());v.header.dwBufferLength=DWORD(v.pcm.size()*2);
    if(loop){v.header.dwFlags=WHDR_BEGINLOOP|WHDR_ENDLOOP;v.header.dwLoops=UINT32_MAX;}
    if(!waveOutPrepareHeaderFn(v.device,&v.header,sizeof v.header)){
        if(!waveOutWriteFn(v.device,&v.header,sizeof v.header))return true;
        waveOutUnprepareHeaderFn(v.device,&v.header,sizeof v.header);
    }
    waveOutCloseFn(v.device);v.device=nullptr;return false;
}
static void playSample(unsigned index,int gain){
    if(index>=samples.size())return;
    for(auto& v:voices)if(!v.device){playVoice(v,samples[index],gain,false);return;}
}
#undef WAVE_PROC

static std::atomic<bool> runnerAudioPage{};
static std::atomic<int> runnerEffect{};
#include "arcade_audio.inc"
static void runnerAudioTick(bool stop=false){
    static Voice music;
    static int lastGain=-1;
    static ULONGLONG retryAt=0;
    bool want=!stop && runnerAudioPage.load() && hoverEnabled.load();
    int requested=want?runnerGain[0].load():0;
    int gain=streamArcade(requested,stop)?0:runner_music::playbackGain(requested);
    if(gain!=lastGain && (!gain || GetTickCount64()>=retryAt)){
        if(music.device){
            auto reset=reinterpret_cast<decltype(&waveOutReset)>(GetProcAddress(waveModule,"waveOutReset"));
            auto unprepare=reinterpret_cast<decltype(&waveOutUnprepareHeader)>(GetProcAddress(waveModule,"waveOutUnprepareHeader"));
            auto close=reinterpret_cast<decltype(&waveOutClose)>(GetProcAddress(waveModule,"waveOutClose"));
            reset(music.device);unprepare(music.device,&music.header,sizeof music.header);close(music.device);music.device=nullptr;
        }
        if(!gain || playVoice(music,runnerMusic,gain,true))lastGain=gain;
        else {lastGain=-1;retryAt=GetTickCount64()+1000;}
        if(!gain)retryAt=0;
    }
    int effect=runnerEffect.exchange(0);
    if(want && effect){
        const char* key=effect==1?"Pixel jump":"Drop impact";
        for(unsigned i=0;i<samples.size();++i)if(samples[i].name==key){playSample(i,runnerGain[effect].load());break;}
    }
}
