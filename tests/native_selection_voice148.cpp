// Real native selection routes, original sound tables, decoder and mixer.
// Tests supply caller-owned archives; no game data is distributed here.
#ifndef STARDROID_RUNTIME148
#define STARDROID_RUNTIME148 "../native/runtime.cpp"
#endif
#include STARDROID_RUNTIME148
#include <iostream>
#include <set>
using namespace bwgame;
using U=UnitTypes;
static int checks=0,clicks=0,mixed=0;
static bool baseline=false;
static unit_t *ultra=nullptr,*other=nullptr,*marine=nullptr,*building=nullptr;
static void need(bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);}
static int active_sound(){
 const ui_functions::sound_channel* best=nullptr;
 for(auto& c:g_ui->sound_channels)if(c.playing&&native_sound::is_playing(&c-g_ui->sound_channels.data())&&(!best||c.serial>best->serial))best=&c;
 return best?int(best->sound_type->id):-1;
}
static bool normal(int id,const unit_t* u){
 const int first=u->unit_type->first_what_sound,last=u->unit_type->last_what_sound;
 return id>=first && id<=(first>last?first+1:last);
}
static void silence(){
 for(size_t i=0;i<g_ui->sound_channels.size();++i){native_sound::stop(i);g_ui->sound_channels[i].playing=false;}
 std::fill(g_ui->last_played_sound.begin(),g_ui->last_played_sound.end(),decltype(g_ui->last_played_sound)::value_type{});
}
static void begin(){silence();g_ui->ack_count=0;g_ui->ack_unit={};g_ui->last_selection_ack={};g_ui->current_selection_clear();}
static int select(unit_t* u,int route,int gap=750,bool stop=true){
 if(stop)silence();
 g_ui->last_selection_ack=std::chrono::steady_clock::now()-std::chrono::milliseconds(gap);
 int x=u->sprite->position.x-g_ui->screen_pos.x,y=u->sprite->position.y-g_ui->screen_pos.y;
 auto serial=g_ui->sound_play_serial;
 if(route==0){command(4,x,y,0,1);g_ui->update();} // Actual Android tap-selection entrypoint and queued exact-hit events.
 else if(route==1||route==2){
  command(0,x,y,0,0);
  if(route==1){command(1,1,1,x,y);command(1,0,1,x,y);}
  else {command(33,1,1,1,0);command(33,0,1,1,0);}
  g_ui->update();
 }else {g_ui->current_selection_clear();g_ui->current_selection_add(u);g_ui->on_selection(false);}
 if(g_ui->current_selection.size()!=1||!(g_ui->current_selection[0]==g_ui->get_unit_id(u)))throw std::runtime_error("Selection route "+std::to_string(route)+" picked the wrong unit on click "+std::to_string(clicks));
 ++checks;
 need(g_ui->sound_play_serial<=serial+1,"One pointer action advanced multiple audible selections");
 ++clicks;return active_sound();
}
static void mix_selected(int id){
 int channel=-1;
 for(size_t i=0;i<g_ui->sound_channels.size();++i)if(g_ui->sound_channels[i].playing&&int(g_ui->sound_channels[i].sound_type->id)==id)channel=int(i);
 need(channel>=0,"Selected sound never reached a native channel");
 a_vector<uint8_t> bytes;g_ui->load_data_file(bytes,"sound/"+g_ui->sound_filenames[id]);
 auto original=naudio::wav(bytes.data(),bytes.size());auto playing=naudio::voices[channel].clip;
 need(playing&&playing->pcm==original->pcm&&playing->rate==original->rate&&playing->channels==original->channels,"Selected voice differs from authored WAV PCM");
 std::vector<int16_t> output(4096);naudio::voices[channel].position=original->pcm.size()/original->channels/3;
 naudio::mix(output.data(),2048,48000);
 need(std::any_of(output.begin(),output.end(),[](int16_t v){return v!=0;}),"Selected voice is silent in the native mixer");++mixed;
}
static void ordinary(){
 need(ultra->unit_type->first_what_sound==886&&ultra->unit_type->last_what_sound==883,"Fixture is not the original descending Ultralisk voice range");
 need(ultra->unit_type->first_pissed_sound==879&&ultra->unit_type->last_pissed_sound==881,"Original annoyed range changed");
 for(int route=0;route<3;++route){
  begin();int previous=-1;
  for(int i=0;i<8;++i){
   int id=select(ultra,route);
   need((i<4||i==7)?normal(id,ultra):id==879+i-4,"Fresh ordinary/ordered annoyed/ordinary cycle changed");
   if(i<4){need(id!=previous,"Normal voice repeated immediately");previous=id;}
   if(route==0)mix_selected(id);
  }
 }
 std::cout<<"PASS fresh four normal voices and ordered annoyance through three input routes\n";
}
static void idle(){
 for(int route=0;route<3;++route){
  begin();for(int i=0;i<3;++i)need(normal(select(ultra,route),ultra),"Priming normal voice failed");
  need(g_ui->ack_count==3,"Priming count differs");
  int first=select(ultra,route,60000),second=select(ultra,route);
  need(normal(first,ultra),"First idle-gap click should be normal");
  need(second==879 && g_ui->ack_count==5,"Waiting erased the same unit's selection sequence");
 }
 std::cout<<"PASS waiting preserves the original same-unit voice sequence\n";
}
static void interruptions(){
 begin();select(ultra,0);int count=g_ui->ack_count;auto serial=g_ui->sound_play_serial;
 for(int i=0;i<20;++i)select(ultra,0,0,false);
 need(g_ui->ack_count==count&&g_ui->sound_play_serial==serial,"Debounced clicks advanced annoyance");
 select(ultra,0,750,false);
 need(g_ui->ack_count==count&&g_ui->sound_play_serial==serial,"Still-playing voice advanced annoyance");
 int volume=g_ui->global_volume;g_ui->global_volume=0;select(ultra,0);need(g_ui->ack_count==count,"Muted voice advanced annoyance");g_ui->global_volume=volume;
 g_ui->campaign_speech_muted=true;select(ultra,0);need(g_ui->ack_count==count,"Campaign-muted voice advanced annoyance");g_ui->campaign_speech_muted=false;
 for(int i=0;i<2;++i)select(ultra,0);need(g_ui->ack_count==3,"Pre-switch count differs");
 select(other,0);need(g_ui->ack_count==1,"Different Ultralisk retained annoyance");
 select(ultra,0);need(g_ui->ack_count==1,"Returning to earlier unit retained annoyance");
 select(building,3);need(g_ui->ack_count==0,"Building inherited click annoyance");
 select(ultra,0);need(g_ui->ack_count==1,"Building selection poisoned unit click state");
 silence();g_ui->current_selection_clear();g_ui->current_selection_add(ultra);g_ui->current_selection_add(other);g_ui->last_selection_ack={};g_ui->on_selection(false);
 need(g_ui->ack_count==(!baseline && g_ui->primary_selected()==ultra ? 2 : 1),"Group selection did not follow its primary speaker");
 g_ui->current_selection_clear();g_ui->on_selection(false);need(g_ui->ack_count==0,"Empty selection did not reset annoyance");
 std::cout<<"PASS debounce, active/muted audio, another unit, group, building and empty selection\n";
}
static void authored_ranges(){
 const auto* t=ultra->unit_type;int oldFirst=t->first_what_sound,oldLast=t->last_what_sound;
 auto put=[&](uint32_t address,int value){unsigned shift=(address&3u)*8;need(g_ui->eud95_write_dword(address&~3u,uint32_t(value)<<shift,0xffffu<<shift),"Authored DAT sound write rejected");};
 int first=marine->unit_type->first_what_sound,last=marine->unit_type->last_what_sound;
 put(0x65ffb0u+39*2,last);put(0x662bf0u+39*2,first);
 need(t->first_what_sound==last&&t->last_what_sound==first,"DAT voice override not applied");
 begin();for(int i=0;i<3;++i)need(normal(select(ultra,0),ultra),"Authored voice range ignored");
 int a=select(ultra,0,60000),b=select(ultra,0);
 need(normal(a,ultra)&&(b==879),"Idle behavior ignored authored normal range");
 put(0x65ffb0u+39*2,oldFirst);put(0x662bf0u+39*2,oldLast);
 std::cout<<"PASS EUD DAT custom descending voice ranges remain authoritative\n";
}
int main(int argc,char**argv){try{
 need(argc==6,"Usage: selection-voice148 STAR BROOD PATCH MAP baseline|fixed");baseline=std::string(argv[5])=="baseline";
 open_archive(0,argv[1]);open_archive(1,argv[2]);open_archive(2,argv[3]);open_archive(3,argv[4]);
 int races[8]={0,1,1,1,1,1,1,1},slots[8]={1,2,0,0,0,0,0,0};
 configured_init(640,480,0,races,slots,0,true,false,false,nullptr,false,false,true);
 g_ui->competitive=false;g_ui->fog_player=-1;g_ui->host_controls_edge_scroll=true;g_ui->screen_pos=xy(480,560);g_ui->hud_bottom_inset=0;
 for(auto* u:ptr(g_ui->st.player_units[0])){if(g_ui->unit_is(u,U::Zerg_Ultralisk)){if(!ultra)ultra=u;else other=u;}else if(g_ui->unit_is(u,U::Terran_Marine))marine=u;else if(g_ui->ut_building(u))building=u;}
 need(ultra&&other&&marine&&building,"Voice fixture units missing");
 auto checksum=sim_checksum(g_ui->st);ordinary();idle();interruptions();authored_ranges();need(sim_checksum(g_ui->st)==checksum,"Local selection/audio changed simulation");
 close_game();std::cout<<"RESULT {\"passed\":true,\"baseline\":"<<(baseline?"true":"false")<<",\"checks\":"<<checks<<",\"clicks\":"<<clicks<<",\"mixedVoices\":"<<mixed<<",\"routes\":3}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
