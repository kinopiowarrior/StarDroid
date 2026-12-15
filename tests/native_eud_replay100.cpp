// Exact local replay callbacks, packet admission and unchanged world playback.
#define EUD_CAMERA95_NO_MAIN
#include "native_eud_camera95.cpp"
#undef EUD_CAMERA95_NO_MAIN

static void controls100(){
 using R=replay_controls100;
 auto require=[](bool v,const char* why){require95(v,why);};
 for(bool active:{false,true})for(bool controller:{false,true})for(bool paused:{false,true})
 for(unsigned speed=0;speed<7;speed++)for(unsigned multiple:{1u,2u,4u,8u,16u}){
  R state;state.active=active;state.controller=controller;state.paused=paused;state.speed=speed;state.multiplier=multiple;
  require(state.requirement(0x4deac0)==(active&&controller?1:0),"Play/pause ownership requirement");
  require(state.requirement(0x4deaf0)==(!active||!controller?0:paused||(speed==6&&multiple>=16)?-1:1),"Speed-up requirement");
  require(state.requirement(0x4deb40)==(!active||!controller?0:paused||(speed==0&&multiple>=1)?-1:1),"Slow-down requirement");
  for(auto action:{R::toggle,R::faster,R::slower}){
   auto candidate=state;R::packet emitted{};bool ran=candidate.action(action,&emitted);
   require(ran==(active&&controller&&(action==R::toggle||!paused)),"Callback replay/pause gating");
   if(!ran){require(candidate.paused==paused&&candidate.speed==speed&&candidate.multiplier==multiple,"Rejected callback changed playback");continue;}
   unsigned index=speed,mult=multiple;bool pause=action==R::toggle?!paused:false;
   if(action==R::faster){if(speed==0&&multiple>1)mult=multiple/2;else if(speed<6)index=speed+1;else if(multiple<16)mult=multiple*2;}
   if(action==R::slower){if(speed==6&&multiple>1)mult=multiple/2;else if(speed>0)index=speed-1;}
   require(candidate.speed==index&&candidate.multiplier==mult&&candidate.paused==pause,"Reference callback transition differs");
   require(emitted==R::encode(pause,index,mult),"Replay callback did not encode exact ten-byte packet86");
  }
 }
 R control;control.active=control.controller=true;
 for(unsigned i=0;i<4;i++)control.action(R::faster);
 require(control.speed==6&&control.multiplier==16&&control.requirement(0x4deaf0)==-1,"Fastest replay limit");
 for(unsigned i=0;i<10;i++)control.action(R::slower);
 require(control.speed==0&&control.multiplier==1&&control.requirement(0x4deb40)==-1,"Slowest replay limit");
 for(auto bad:{R::encode(false,7,1),R::encode(false,6,0),R::encode(false,6,3),R::encode(false,6,32)}){
  const auto before=control;bool threw=false;try{control.apply(bad);}catch(const std::exception&){threw=true;}
  require(threw&&control.speed==before.speed&&control.multiplier==before.multiplier&&control.paused==before.paused&&control.revision==before.revision,"Malformed local replay packet was not atomic");
 }
}

static void replay100(const std::string& map){
 map89(map);
 std::vector<uint64_t> hashes{sync89()};
 for(int frame=0;frame<240;frame++){native_step();require95(g_ui->st.current_frame==frame+1,"Recording fixture did not advance");hashes.push_back(sync89());}
 auto* marine=find89(UnitTypes::Terran_Marine,0);require95(marine,"Authored Marine missing");
 g_ui->current_selection_clear();g_ui->current_selection_add(marine);g_ui->refresh_card();
 if(g_ui->card.size()!=3)std::cerr<<"Replay card diagnostic: size="<<g_ui->card.size()<<" id="<<g_campaign->eud95_native_buttonset95(marine)<<" owner="<<marine->owner<<" me="<<g_ui->my_player<<" count="<<g_campaign->eud95_read(0x5187e8)<<" pointer="<<std::hex<<g_campaign->eud95_read(0x5187ec)<<std::dec<<" initialized="<<g_ui->st.eud95.initialized<<" text="<<g_ui->card_text<<"\n";
 require95(g_ui->card.size()==3,"Authored replay card did not decode in live game");
 for(auto& button:g_ui->card)require95(!button.enabled&&button.act==play_ui::C_EUD_REPLAY100,"Live replay requirement did not disable control");
 const auto before=sync89();auto outgoing=g_ui->outgoing;
 for(int i=0;i<3;i++)g_ui->run_command(0,i);
 require95(sync89()==before&&g_ui->outgoing==outgoing&&!g_ui->playback100.active,"Live replay card mutated match");
 // Playback state is deliberately outside game snapshots and lockstep state.
 native_save::HostState host;auto save=native_save::save(*g_ui,g_campaign,host);
 g_ui->playback100.active=g_ui->playback100.controller=true;g_ui->playback100.action(replay_controls100::toggle);
 require95(native_save::save(*g_ui,g_campaign,host)==save&&sync89()==before,"Playback control leaked into simulation save/hash");
 g_ui->playback100={};auto recording=native_replay::save();
 for(int view:{-1,0}){
  native_replay::open(recording.data(),recording.size());native_replay::set_view(view);
  require95(value_query(46,0)==0&&value_query(47,0)==6&&value_query(48,0)==1,"Replay open did not reset local controls");
  for(int frame=1;frame<=240;frame++){
   if(frame==30){
    auto* unit=find89(UnitTypes::Terran_Marine,0);require95(unit,"Playback Marine missing");
    auto& c=*g_campaign;c.current_selection_clear();c.current_selection_add(unit);c.card.clear();
    require95(c.custom_card95(unit)&&c.card.size()==3,"Authored replay callbacks failed to decode during playback");
    auto initialHash=sync89();c.run_command(0,0);require95(value_query(46,0)==1,"Authored Play/Pause action did not pause playback");
    native_step();require95(g_ui->st.current_frame==frame-1&&sync89()==initialHash,"Replay advanced during native callback pause");
    c.card.clear();c.custom_card95(unit);require95(c.card.size()==1,"Speed rows did not hide while paused");
    c.run_command(0,0);require95(value_query(46,0)==0,"Authored replay action did not resume");
    command(41,3,0,0,0);require95(value_query(48,0)==2,"Android replay rate bridge did not reach native state");
    command(41,2,0,0,0);require95(value_query(48,0)==1,"Stock slow-down did not halve multiplier");
    command(41,2,0,0,0);require95(value_query(47,0)==5,"Stock slow-down did not lower speed index");
    command(41,1,0,0,0);require95(value_query(47,0)==6,"Stock speed-up did not restore index");
    require95(sync89()==initialHash&&c.outgoing.empty(),"Replay control emitted gameplay input");
   }
   native_step();require95(g_ui->st.current_frame==frame&&sync89()==hashes[frame],"Replay controls changed recorded simulation");
  }
  command(41,4,0,0,0);command(41,3,0,0,0);auto local=g_ui->playback100;
  auto corrupted=recording;corrupted[0]^=255;auto* same=g_ui;bool rejected=false;
  try{native_replay::open(corrupted.data(),corrupted.size());}catch(const std::exception&){rejected=true;}
  require95(rejected&&g_ui==same&&g_ui->playback100.paused==local.paused&&g_ui->playback100.multiplier==local.multiplier&&g_ui->playback100.revision==local.revision,"Rejected replay changed local controls");
  for(bool fallback:{false,true}){
   if(fallback){native_replay::checkpoints.clear();native_replay::checkpoint_disabled=true;}
   native_replay::seek(fallback?40:80);int guard=0;
   while(native_replay::seeking){native_replay::pump_seek();require95(++guard<1000,"Local-paused seek failed to converge");}
   require95(g_ui->playback100.paused==local.paused&&g_ui->playback100.speed==local.speed&&g_ui->playback100.multiplier==local.multiplier&&g_ui->playback100.revision==local.revision,"Seek reset local playback control");
   require95(sync89()==hashes[g_ui->st.current_frame],"Seek after local replay controls changed world");
  }
  command(41,0,0,0,0);
  for(int frame=41;frame<=120;frame++){native_step();require95(sync89()==hashes[frame],"Continuation after paused fallback seek diverged");}
 }
 close_game();map89(map);require95(!g_ui->playback100.active&&!g_ui->playback100.paused,"Playback state leaked into new match");
}

int main(int argc,char** argv){try{
 require95(argc==3,"Usage: native-eud-replay100 CORE MAP");controls100();core89(argv[1]);replay100(argv[2]);close_game();
 std::cout<<"PASS "<<checks95<<" replay100 checks: six callbacks, exact packet86, local ownership, 640 replay frames, authored disabled/live cards, checkpoint and reload seeks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
