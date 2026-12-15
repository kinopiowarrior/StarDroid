// Pass the three original archives directory and a UMS fixture containing a valid Transmission WAV.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
int main(int argc,char**argv) {
 try {
  core89(argv[1]);map89(argv[2],0,true,true);
  for(int i=0;i<180;++i){if(!net_remaining)net_apply_all({});net_step();}
  const auto recorded=native_replay::save();
  need89(!recorded.empty(),"No saved replay");
  open_archive(3,"");native_replay::open(recorded.data(),recorded.size());native_replay::set_view(0);
  bool heard=false,ran=false;
  for(int i=0;i<180;++i){
   native_replay::step();
   std::istringstream events(std::string(g_campaign->events.begin(),g_campaign->events.end()));g_campaign->events.clear();std::string line;
   while(std::getline(events,line)){
    std::istringstream row(line);int type=0,text=0,sound=0;row>>type>>text>>sound;
    if(type!=7)continue;ran=true;
    const int ms=optional_audio102::voice(sound);
    auto& voice=naudio::voices[62];
    bool nonzero=voice.clip&&std::any_of(voice.clip->pcm.begin(),voice.clip->pcm.end(),[](float x){return x!=0;});
    std::cout<<"replay frame="<<i+1<<" sound="<<sound<<" duration="<<ms<<"ms nonzeroPCM="<<nonzero<<"\n";
    heard|=ms>0&&nonzero;
   }
  }
  need89(ran && !heard,"Replay transmission leaked game audio");return 0;
 }catch(std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
