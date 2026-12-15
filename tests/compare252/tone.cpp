// Emit only the left output of the production stereo mixer for the report.
// The generated 10 ms test loop contains four complete cycles of a sine.
#include "audio.h"
#include <iostream>
int main(){
    using namespace naudio;
    clear();effects=music=configured_music224=1;master_muted223=paused=false;
    auto clip=std::make_shared<Clip>();
    clip->rate=48000;clip->channels=1;
    for(int j=0;j<480;++j)clip->pcm.push_back(float(.125*std::sin(2*std::acos(-1.)*(j%120)/120.)));
    play_clip(clip,63,true,true);
    std::vector<int16_t> pcm(2*28800);
    mix(pcm.data(),28800,48000);
    for(size_t j=0;j<pcm.size();j+=2){
        if(pcm[j]!=pcm[j+1])return 1;
        const auto val=uint16_t(pcm[j]);
        std::cout.put(char(val&255)).put(char(val>>8));
    }
    return std::cout?0:2;
}
