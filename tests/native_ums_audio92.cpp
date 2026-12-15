// Real uploaded-map trigger audio, using the same decoder/mixer as JNI effects.
#include "../native/runtime.cpp"
#include <iostream>
#include <sstream>
#include <set>
using namespace bwgame;
static int checks92=0;
static void need92(bool b,const char* why){++checks92;if(!b)throw std::runtime_error(why);}
static std::array<int,12> section(const a_vector<uint8_t>& chk,const char* name){std::array<int,12> out{};for(size_t at=0;at+8<=chk.size();){size_t n=native_replay::u32(chk.data()+at+4);if(n>chk.size()-at-8)break;if(n>=12&&!memcmp(chk.data()+at,name,4))for(int i=0;i<12;i++)out[i]=chk[at+8+i];at+=8+n;}return out;}
static uint64_t world_hash(){std::vector<uint8_t>b;native_save::Codec c(false,b,g_ui->st);c.world();return native_save::hash(b);}
int main(int argc,char**argv){try{
 need92(argc==3,"Usage: native_ums_audio92 CORE_DIR CALLER_MAP");std::string core=argv[1];
 open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");open_archive(3,argv[2]);
 auto chk=read_asset(3,"staredit/scenario.chk");auto owners=section(chk,"OWNR"),sides=section(chk,"SIDE");int races[8]{},controllers[8]{};int local=-1;
 for(int i=0;i<8;i++){races[i]=sides[i]<3?sides[i]:1;if(owners[i]==6||owners[i]==2){if(local<0){local=i;controllers[i]=1;}}else if(owners[i]==5||owners[i]==1)controllers[i]=2;}
 need92(local==0,"Uploaded regression map changed its first human slot");configured_init(640,480,local,races,controllers,2,true,false,false,nullptr,false,false,true);
 need92(g_campaign&&g_campaign->use_map_settings,"Map did not initialize UMS");
 const bool initial_pool_full=g_ui->st.units_container.top()==nullptr;
 int clips=0;uint64_t mixed_nonzero=0;std::vector<int16_t> mixed(8192*2);
 // Exercise each actual map string through mission_sound(), including briefing-only clips.
 for(size_t i=0;i<g_ui->game_st.map_strings.size();i++){
  const auto& name=g_ui->game_st.map_strings[i];if(name.size()<4||name.substr(name.size()-4)!=".ogg")continue;
  const auto& raw=mission_sound(i+1);need92(!raw.empty(),"Referenced map recording unavailable");auto clip=naudio::wav(raw.data(),raw.size());
  naudio::play_clip(clip,62);bool audible=false;
  for(size_t j=0;j<clip->pcm.size()/clip->channels+8192;j+=8192){naudio::mix(mixed.data(),8192,clip->rate);for(auto v:mixed)audible|=v!=0;}
  need92(audible&&!naudio::playing(62),"Map speech did not mix and end");clips++;
 }
 need92(clips==24,"Unexpected uploaded-map recording count");
 std::set<int> event_clips;std::set<int> types;int events=0,first=-1,last=-1;bool selected=false;
 std::vector<uint8_t> saved;uint64_t saved_hash=0;
 for(int f=0;f<6000&&!g_ui->outcome;f++){
  native_step();
  if(f==240){
   // Follow the authored Warbringer chooser through the ordinary command path.
   for(auto* u:ptr(g_ui->st.player_units[0]))if(int(u->unit_type->id)==81&&u->position.x>=3100&&u->position.x<=3300&&u->position.y>=5400&&u->position.y<=5650){uint32_t id=g_ui->get_unit_id(u).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,xy(3216,5456),0,false);selected=true;break;}
  }
  std::string text(g_campaign->events.begin(),g_campaign->events.end());g_campaign->events.clear();std::istringstream lines(text);std::string line;
  while(std::getline(lines,line)){
   std::istringstream row(line);int type=0,string_id=0,sound=0,duration=0,unit=0;row>>type>>string_id>>sound>>duration>>unit;
   if((type!=7&&type!=8)||sound<=0)continue;const auto& raw=mission_sound(sound);if(raw.empty())continue;
   auto clip=naudio::wav(raw.data(),raw.size());
   if(type==8)naudio::play_effect(clip,sound);else naudio::play_clip(clip,62);
   event_clips.insert(sound);types.insert(type);events++;if(first<0)first=f;last=f;
   std::cout<<"AUDIO frame="<<f<<" type="<<type<<" string="<<sound<<" rate="<<clip->rate<<" channels="<<clip->channels<<"\n";
  }
  naudio::mix(mixed.data(),2000,48000);for(size_t i=0;i<4000;i++)mixed_nonzero+=mixed[i]!=0;
  if(f%240==0)openbw_render(f*1000./24);
  if(f==1000){saved=save_game();saved_hash=world_hash();restore_game(saved);need92(world_hash()==saved_hash,"Audio map save/restore changed state");}
 }
 need92(!saved.empty(),"Map ended before save probe");need92(events>=1&&!event_clips.empty(),"Map did not execute its initial audio trigger");need92(mixed_nonzero>0,"Runtime mixer stayed silent");
 const bool exhausted=g_ui->st.units_container.top()==nullptr;
 if(!selected){need92(initial_pool_full&&exhausted,"Missing map chooser for an unexplained reason");std::cout<<"LIMIT uploaded map exceeds classic 1700-unit pool; initial and final pools are full, difficulty chooser is unavailable, later gameplay is not validated\n";}
 std::cout<<"PASS uploaded Lurker Defense audio: clips="<<clips<<" frames="<<g_ui->st.current_frame<<" audioEvents="<<events<<" distinct="<<event_clips.size()<<" first="<<first<<" last="<<last<<" nonzeroMixedSamples="<<mixed_nonzero<<" easyVoteCommand="<<selected<<" initialPoolFull="<<initial_pool_full<<" finalPoolFull="<<exhausted<<" outcome="<<g_ui->outcome<<"\n";
 close_game();std::cout<<"PASS "<<checks92<<" runtime audio92 checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
