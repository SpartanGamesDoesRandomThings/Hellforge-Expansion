#include "../../src/ship_action_trace.h"
#include <cassert>
int main(){
    shiptrace::Trace trace;
    shiptrace::Sample ship{3,42,0,1,2};
    assert(trace.observe(ship));
    assert(!trace.observe(ship));
    auto action=ship; action.action=9;
    assert(trace.observe(action));
    auto flags=action; flags.flags1=3;
    assert(trace.observe(flags));
    auto mission=flags; mission.phase=4;
    assert(trace.observe(mission));
    auto next=mission; next.entity=43;
    assert(trace.observe(next));
    trace.gap();
    assert(trace.observe(next));
    auto invalid=next; invalid.entity=0;
    assert(!trace.observe(invalid));
    while(trace.emitted<shiptrace::Trace::limit){++next.action;assert(trace.observe(next));}
    ++next.action;
    assert(!trace.observe(next));
    trace.gap();
    assert(!trace.observe(next));
    trace.stop();
    assert(trace.emitted==0 && !trace.valid);
    assert(trace.observe(next));

    shiptrace::Archive archive;
    assert(archive.csv().empty());
    archive.begin(shiptrace::Trial::Sprint,1000);
    archive.append(ship,1025);
    archive.append(invalid,1030);
    assert(archive.samples()==1);
    auto csv=archive.csv();
    assert(csv=="capture,trial,elapsed_ms,phase_code,action,flags0_hex,flags1_hex\n1,sprint,25,3,0,0000000000000001,0000000000000002\n");
    archive.begin(shiptrace::Trial::Dive,2000);
    archive.begin(shiptrace::Trial::Dive,2010);
    assert(archive.runs.size()==2 && archive.samples()==1);
    archive.append(mission,2020);
    assert(archive.csv().find("2,dive,10,4,9,")!=std::string::npos);
    for(unsigned i=0;i<300;++i)archive.append(mission,2030+i);
    assert(archive.runs.back().entries.size()==shiptrace::Trace::limit);
    for(unsigned i=0;i<10;++i){
        archive.begin(shiptrace::Trial::Baseline,3000+i);
        archive.append(ship,3000+i);
    }
    assert(archive.runs.size()==shiptrace::Archive::maxRuns && archive.samples()==8);
}
