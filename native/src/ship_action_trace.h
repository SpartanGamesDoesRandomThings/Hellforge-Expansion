#pragma once
#include <stdint.h>
#include <deque>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <locale>

// Read-only observation state. No action IDs or flag bits are interpreted.
namespace shiptrace {
struct Sample {
    uint32_t phase=0, entity=0, action=0;
    uint64_t flags0=0, flags1=0;
    bool operator==(const Sample& b) const {
        return phase==b.phase && entity==b.entity && action==b.action &&
            flags0==b.flags0 && flags1==b.flags1;
    }
};
struct Trace {
    static constexpr unsigned limit=256;
    unsigned emitted=0;
    bool valid=false;
    Sample last{};
    void stop(){ emitted=0; valid=false; }
    void gap(){ valid=false; }
    bool observe(const Sample& s){
        if(!s.entity || emitted>=limit) return false;
        if(valid && s==last) return false;
        last=s; valid=true; ++emitted;
        return true;
    }
};
// Capture labels describe the player's test intention, not detected game actions.
enum class Trial : unsigned { Baseline=0, Sprint=1, Dive=2 };
inline const char* trialName(Trial trial){
    switch(trial){case Trial::Sprint:return "sprint";case Trial::Dive:return "dive";default:return "baseline";}
}
struct Entry {
    uint64_t elapsedMs;
    uint32_t phase, action;
    uint64_t flags0, flags1;
};
struct Run {
    Trial trial;
    uint64_t startMs;
    std::vector<Entry> entries;
};
struct Archive {
    static constexpr size_t maxRuns=8;
    std::deque<Run> runs;
    void begin(Trial trial,uint64_t now){
        // Repeated rearming without a sample must not evict completed evidence.
        if(!runs.empty() && runs.back().entries.empty())runs.pop_back();
        if(runs.size()==maxRuns)runs.pop_front();
        runs.push_back({trial,now,{}});
    }
    void append(const Sample& s,uint64_t now){
        if(runs.empty() || !s.entity)return;
        auto& run=runs.back();
        if(run.entries.size()>=Trace::limit)return;
        run.entries.push_back({now>=run.startMs?now-run.startMs:0,s.phase,s.action,s.flags0,s.flags1});
    }
    size_t samples() const{
        size_t total=0;for(const auto& run:runs)total+=run.entries.size();return total;
    }
    std::string csv() const{
        if(!samples())return {};
        std::ostringstream out;out.imbue(std::locale::classic());
        out<<"capture,trial,elapsed_ms,phase_code,action,flags0_hex,flags1_hex\n";
        unsigned index=0;
        for(const auto& run:runs){
            ++index;
            for(const auto& e:run.entries){
                out<<std::dec<<index<<','<<trialName(run.trial)<<','<<e.elapsedMs<<','<<e.phase<<','<<e.action<<','
                   <<std::hex<<std::setfill('0')<<std::setw(16)<<e.flags0<<','<<std::setw(16)<<e.flags1<<'\n';
            }
        }
        return out.str();
    }
};
}
