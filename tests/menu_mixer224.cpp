// Uses the same voice admission, per-sample music transitions and mixer as JNI.
#include "../native/audio.h"
#include <cstdlib>
#include <iostream>
using namespace naudio;

static void check(bool condition, const char* message) {
    if (!condition) { std::cerr << message << '\n'; std::exit(1); }
}
static std::shared_ptr<Clip> tone(float level, size_t frames = 1500) {
    auto clip = std::make_shared<Clip>();
    clip->rate = 1000;
    clip->pcm.assign(frames, level);
    return clip;
}
int main() {
    int16_t pcm[4000]{};
    clear();
    effects = 1;
    auto click = tone(.1f), hover = tone(.05f);
    play_clip(hover, 56);
    mix(pcm, 50, 1000);
    play_clip(click, 61);
    mix(pcm, 20, 1000);
    check(std::abs(int(pcm[0])-int(4915*game_effect_gain(99,1))) <= 2 && position_ms(56)==70 && position_ms(61)==20,
          "Hover did not overlap the subsequent click");
    clear();
    check(play_clip(click,61,false,false,false,1000),"first menu click");
    mix(pcm,40,1000);
    int first=pcm[0];
    check(!play_clip(click,61,false,false,false,1040),"40ms repeat");
    effects=.25f;mix(pcm,40,1000);
    check(pcm[0]==first,"gain changed mid-clip");
    check(play_clip(click,61,false,false,false,1080),"80ms overlap");
    mix(pcm,5,1000);
    check(std::abs(int(pcm[0])-first-int(3276.7*std::pow(10.,-1204./2000)))<=2,"new clip attenuation");
    for(int ch=56;ch<=61;ch++)stop(ch);
    mix(pcm,10,1000);check(pcm[0]==0,"tally reset");
    clear();
    effects=0;
    for (int ch=56; ch<=61; ++ch)
        check(!play_clip(click, ch, ch==57) && !playing(ch), "Silent UI sound was admitted");
    effects=1;
    mix(pcm, 20, 1000);
    check(pcm[0]==0 && pcm[38]==0, "Muted start became audible after raising Effects");
    master_muted223=true;
    check(!play_clip(click,57,true), "Muted score fill started");
    master_muted223=false;
    configured_music_volume224(game_effect_gain(24,1));
    play_clip(tone(.8f,93),63,true);
    play_clip(tone(-.7f),63,true,true,true);
    mix(pcm, 640, 1000);
    check(pcm[0]>6000 && pcm[0]>pcm[40] && pcm[160]>pcm[1120] && pcm[1278]>0,
          "Outgoing looping stream did not fade for 32 descending 20ms steps");
    check(position_ms(63)==0, "Briefing started before outgoing music finished");
    mix(pcm, 121, 1000);
    check(!outgoing_music224.clip && position_ms(63)==121 && pcm[0]==0 && pcm[240]<-1000,
          "Incoming briefing did not start from its first sample and fade in");
    speech_mute224(true);
    configured_music_volume224(game_effect_gain(24,1));
    check(std::abs(music-.105439f)<.00001f,"Initial Mute Unit Speech did not duck music");
    play_clip(tone(.1f),63);
    speech_mute224(true);
    configured_music_volume224(game_effect_gain(24,1));
    check(std::abs(music-.250035f)<.00001f,"Long trigger re-ducked the next race track");
    speech_mute224(false);speech_mute224(true);
    configured_music_volume224(game_effect_gain(24,1));
    check(std::abs(music-.105439f)<.00001f,"A later independent trigger failed to duck the track");
    std::cout<<"PASS menu click/hover overlap, Effects and master mute admission, measured briefing fade, incoming music, trigger music reset\n";
}
