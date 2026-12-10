#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// Original HFE chiptune: "Hellpod Overdrive". No external music or samples.
// 150 BPM, 16 bars, four synth voices; exact integer sixteenth-note duration.
namespace runner_music {
constexpr int sampleRate=22050, stepFrames=2205, bars=16, frames=bars*16*stepFrames;
constexpr int defaultGain[3]={35,50,45};
inline int playbackGain(int percent){return std::clamp(percent,0,100)*55/100;}
inline double hz(int note){return 440.0*std::pow(2.0,(note-69)/12.0);}
inline double pulse(double phase,double duty){return phase-std::floor(phase)<duty?1.0:-1.0;}
inline double triangle(double phase){return 1.0-4.0*std::abs(phase-std::floor(phase)-0.5);}
inline std::vector<short> compose(){
    // Original syncopated minor-key progression and two contrasting lead phrases.
    constexpr int roots[bars]={38,38,41,36,38,43,34,36,41,36,38,38,34,36,43,38};
    constexpr int riff[16]={0,0,7,-1,0,12,0,3,0,-1,5,0,7,3,0,-1};
    constexpr int lead[4][16]={
        {-1,-1,12,-1,15,-1,19,17,-1,15,-1,12,10,-1,7,-1},
        {12,-1,7,10,-1,14,-1,12,7,-1,3,5,-1,10,-1,-1},
        {19,-1,17,-1,15,12,-1,10,12,-1,15,17,-1,19,-1,-1},
        {7,10,-1,12,-1,15,14,-1,12,-1,10,7,5,-1,3,-1}
    };
    std::vector<short> pcm(frames);
    uint32_t noise=0xa19e47b3u;
    for(int bar=0;bar<bars;++bar)for(int step=0;step<16;++step){
        const int root=roots[bar], bassNote=riff[step], melody=lead[(bar/2)%4][step];
        const double bassHz=hz(root+(bassNote<0?0:bassNote));
        const double leadHz=hz(root+24+(melody<0?0:melody));
        const double harmonyHz=hz(root+12+((step/4)%2?7:3));
        for(int i=0;i<stepFrames;++i){
            const double t=double(i)/sampleRate;
            const double envelope=std::min(1.0,i/90.0)*std::min(1.0,(stepFrames-1-i)/200.0);
            noise^=noise<<13;noise^=noise>>17;noise^=noise<<5;
            const double n=double(noise&65535u)/32767.5-1.0;
            double v=0;
            if(bassNote>=0)v+=.27*pulse(bassHz*t,.25)*envelope*(1-.45*i/stepFrames);
            if(melody>=0)v+=.13*pulse(leadHz*t,.375)*envelope;
            if(step%4==2||step%4==3)v+=.075*triangle(harmonyHz*t)*envelope;
            // Short pitched kick and noise percussion with decaying envelopes.
            if(step%4==0||step==7||step==11)
                v+=.16*triangle(55*t+3*(1-std::exp(-35*t)))*std::exp(-45*t)*std::min(1.0,i/35.0);
            if(step%8==4)v+=.12*n*std::exp(-55*t)*std::min(1.0,i/25.0);
            if(step%2==0)v+=.045*n*std::exp(-125*t)*std::min(1.0,i/18.0);
            const int at=(bar*16+step)*stepFrames+i;
            // Silence at both loop boundaries prevents a hard discontinuity.
            v*=std::min({1.0,at/120.0,(frames-1-at)/120.0});
            pcm[at]=static_cast<short>(std::clamp(v,-.75,.75)*32767);
        }
    }
    return pcm;
}
}
