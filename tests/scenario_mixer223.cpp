#include "../native/audio.h"
#include <cstdlib>
#include <iostream>
static void check(bool value,const char* message){if(!value){std::cerr<<message<<'\n';std::exit(1);}}
int main(){
 using namespace naudio;
 auto clip=std::make_shared<Clip>();clip->rate=1000;clip->pcm.assign(3000,.02f);
 int16_t pcm[400]{};
 clear();effects=1;paused=false;
 for(int i=0;i<12;i++)play_effect(clip,17);
 mix(pcm,100,1000);
 check(scenario_streams223.size()==12 && pcm[0]>7500,"Authored duplicate WAVs no longer mixed independently");
 int16_t previous=pcm[0];effects=.25f;mix(pcm,100,1000);check(pcm[0]==previous,"Existing map WAV gain drifted");
 master_muted223=true;mix(pcm,10,1000);check(pcm[0]==0,"Master mute leaked active WAV");
 master_muted223=false;
 clear();effects=1;
 check(start_scenario223(clip,1,true) && start_scenario223(clip,2,true),"Briefing overlap");
 check(!start_scenario223(nullptr,3,true) && !playing(62) && scenario_streams223.size()==2,"Missing recording interrupted older streams");
 mix(pcm,10,1000);check(pcm[0]>1200,"Old voices lost after failed briefing sound");
 stop(62);mix(pcm,10,1000);check(pcm[0]==0,"Skipped voices survived");
 effects=0;check(!start_scenario223(clip,1,true),"Muted transmission started");effects=1;mix(pcm,10,1000);check(pcm[0]==0,"Muted transmission became audible");
 clear();music=game_effect_gain(99,1.f);
 check(std::abs(music-.9772372f)<.00001,"Original music maximum");
 play_clip(clip,63,false,true);mix(pcm,20,1000);check(pcm[0]==0,"Music fade started at full gain");
 mix(pcm,100,1000);check(pcm[0]>1 && pcm[0]<50 && pcm[190]>pcm[0],"20ms music fade did not progress");
 music_volume223(0);check(!playing(63),"Muted music retained a playing handle");
 music_volume223(.5f);check(playing(63) && position_ms(63)==0,"Unmuted music did not restart");
 std::cout<<"PASS 12 overlapping WAVs, independent map gain, overlapping voices, failed and muted recordings, skip, fade and music restart\n";
}
