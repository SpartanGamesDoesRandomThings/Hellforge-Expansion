#include "../../src/arcade_playlist.h"
#include <cassert>
#include <cstdlib>
#include "../../src/runner_music.h"
int main(){
    using namespace runner_music;
    const auto pcm=compose();
    assert(pcm.size()==frames&&frames==564480);
    assert(pcm.front()==0&&pcm.back()==0);
    assert(pcm==compose());
    int peak=0;long long energy=0;
    for(auto s:pcm){peak=std::max(peak,std::abs(int(s)));energy+=int(s)*int(s);}
    assert(peak>5000&&peak<25000&&energy>0);
    assert(defaultGain[0]==50&&playbackGain(100)==55&&playbackGain(0)==0);
    assert(playbackGain(35)==19&&playbackGain(-50)==0&&playbackGain(150)==55);
    using namespace arcade_music;
    Queue q(123);
    for(int pass=0;pass<100;++pass){
        bool seen[count]={};
        for(int i=0;i<count;++i){
            int before=q.current;
            int index=q.advance(Shuffle);
            assert(index!=before&&!seen[index]);seen[index]=true;
        }
    }
    q.select(4);assert(q.advance(Repeat)==4&&q.advance(Repeat,true)==5);
    q.select(8);assert(q.advance(Ordered)==0);
    for(int i=1;i<count;++i)assert(q.advance(Shuffle)!=0);
}
