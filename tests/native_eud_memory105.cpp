#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN

static void open_chat101(const std::string& map,unsigned profile,bool network,bool expect_eud=true){
    close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,0,0,0,0,0,0,0};
    if(network)controllers[1]=controllers[2]=1;
    configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,profile,24);
    check96(g_campaign&&g_ui->game_st.eud_enabled95==expect_eud,"Chat fixture EUD admission differs");
}
static uint32_t word_chat101(int owner){
    uint32_t result=0;check96(g_campaign->eud101_readonly_chat101(0x68c144u,result,owner),"Chat state view unavailable");return result;
}
static void apply_chat101(int owner,const bwgame::a_vector<uint8_t>& input){
    net_validate(input.data(),input.size());g_ui->apply_commands(owner,input.data(),input.size());
}
static void timeline_chat101(int frame,bool network){
    if(frame==0){g_ui->cmds.eud_key95(0x2d,true);g_ui->cmds.eud_key95(0x2e,true);}
    if(frame==32||frame==128||frame==192)command(42,1,0,0,0);
    if(frame==64)command(42,0,0,0,0); // cancel/X/Back/Escape close event
    if(frame==96){command(42,1,0,0,0);command(40,0,0,0,0);} // queued open then focus reset
    if(frame==100){g_ui->cmds.eud_key95(0x2d,true);g_ui->cmds.eud_key95(0x2e,true);}
    if(frame==160)g_ui->cmds.eud_chat96(reinterpret_cast<const uint8_t*>("sent"),4);
    if(frame==208)command(40,0,0,0,0); // pause/menu/input reset
    if(frame==212){g_ui->cmds.eud_key95(0x2d,true);g_ui->cmds.eud_key95(0x2e,true);}
}
static void advance_chat101(bool record){
    const int frame=g_ui->st.current_frame;
    if(!record||!net_active){native_step();return;}
    if(frame%4==0){
        collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;batch[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();
        bwgame::a_vector<uint8_t> input;bwgame::bw_cmd cmd(input);
        if(frame==0){cmd.eud_key95(0x2d,true);cmd.eud_key95(0x2e,true);}
        if(frame==32)cmd.eud_chat_mode101(2);if(frame==128)cmd.eud_chat_mode101(0);
        batch[1].assign(input.begin(),input.end());input.clear();
        if(frame==192)cmd.eud_chat_mode101(2);if(frame==224)cmd.player_leave(1);batch[2].assign(input.begin(),input.end());
        net_apply_all(batch);
    }
    net_step();
}
static void recorded_chat101(const std::string& map,unsigned profile,bool network){
    open_chat101(map,profile,network);std::vector<uint64_t> hashes;std::vector<std::array<uint32_t,3>> words;std::vector<uint8_t> saved,at_save;
    std::array<int,2> before{};unsigned open_frames=0,closed_pulses=0;
    for(int frame=0;frame<360;++frame){
        before={g_campaign->deaths[0][125],g_campaign->deaths[0][126]};timeline_chat101(frame,network);advance_chat101(true);
        const unsigned expected=((frame>=32&&frame<64)||(frame>=128&&frame<160)||(frame>=192&&frame<208))?(network?2:1):0;
        check96(word_chat101(0)==expected,"Recorded editor lifecycle differs");
        if(expected){++open_frames;check96(g_campaign->deaths[0][125]==before[0]&&g_campaign->deaths[0][126]==before[1],"Authored hotkeys fired while editor open");}
        else if(g_campaign->deaths[0][125]>before[0])++closed_pulses;
        std::array<uint32_t,3> word{};for(int p=0;p<3;++p)word[p]=word_chat101(p);words.push_back(word);hashes.push_back(sync89());
        if(network){check96(word[1]==unsigned(frame>=32&&frame<128?2:0),"Remote owner's chat state leaked across players");check96(word[2]==unsigned(frame>=192&&frame<224?2:0),"Remote departure did not close chat state");}
        if(frame==143){saved=network?net_save():save_game();at_save=world_bytes89();}
    }
    check96(open_frames==80&&closed_pulses>2,"Authored open/closed gate coverage missing");
    check96(g_ui->st.current_minerals[0]>=g_campaign->deaths[0][125]*7&&g_ui->st.current_gas[0]>=g_campaign->deaths[0][126]*9,"Fixture resource effects missing");
    const auto final=world_bytes89(),replay=native_replay::save();if(network)net_restore(saved);else restore_game(saved);compare_world89(at_save,"Chat saved state differs");
    while(g_ui->st.current_frame<360){int frame=g_ui->st.current_frame;timeline_chat101(frame,network);advance_chat101(true);check96(sync89()==hashes[frame],"Chat save continuation differs");}compare_world89(final,"Chat saved final world differs");
    for(int viewer:{-1,0,1}){
        if(!network&&viewer==1)continue;open_chat101(map,profile,network);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);
        for(int frame=0;frame<360;++frame){advance_chat101(false);for(int p=0;p<3;++p)check96(word_chat101(p)==words[frame][p],"Chat replay state differs by viewpoint");check96(sync89()==hashes[frame],"Chat replay synchronization differs");}
    }
}
static void controls100(){
 using R=replay_controls100;
 auto require=[](bool v,const char* why){check96(v,why);};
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
 for(int frame=0;frame<240;frame++){native_step();check96(g_ui->st.current_frame==frame+1,"Recording fixture did not advance");hashes.push_back(sync89());}
 auto* marine=find89(UnitTypes::Terran_Marine,0);check96(marine,"Authored Marine missing");
 g_ui->current_selection_clear();g_ui->current_selection_add(marine);g_ui->refresh_card();
 if(g_ui->card.size()!=3)std::cerr<<"Replay card diagnostic: size="<<g_ui->card.size()<<" id="<<g_campaign->eud95_native_buttonset95(marine)<<" owner="<<marine->owner<<" me="<<g_ui->my_player<<" count="<<g_campaign->eud95_read(0x5187e8)<<" pointer="<<std::hex<<g_campaign->eud95_read(0x5187ec)<<std::dec<<" initialized="<<g_ui->st.eud95.initialized<<" text="<<g_ui->card_text<<"\n";
 check96(g_ui->card.size()==3,"Authored replay card did not decode in live game");
 for(auto& button:g_ui->card)check96(!button.enabled&&button.act==play_ui::C_EUD_REPLAY100,"Live replay requirement did not disable control");
 const auto before=sync89();auto outgoing=g_ui->outgoing;
 for(int i=0;i<3;i++)g_ui->run_command(0,i);
 check96(sync89()==before&&g_ui->outgoing==outgoing&&!g_ui->playback100.active,"Live replay card mutated match");
 // Playback state is deliberately outside game snapshots and lockstep state.
 native_save::HostState host;auto save=native_save::save(*g_ui,g_campaign,host);
 g_ui->playback100.active=g_ui->playback100.controller=true;g_ui->playback100.action(replay_controls100::toggle);
 check96(native_save::save(*g_ui,g_campaign,host)==save&&sync89()==before,"Playback control leaked into simulation save/hash");
 g_ui->playback100={};auto recording=native_replay::save();
 for(int view:{-1,0}){
  native_replay::open(recording.data(),recording.size());native_replay::set_view(view);
  check96(value_query(46,0)==0&&value_query(47,0)==6&&value_query(48,0)==1,"Replay open did not reset local controls");
  for(int frame=1;frame<=240;frame++){
   if(frame==30){
    auto* unit=find89(UnitTypes::Terran_Marine,0);check96(unit,"Playback Marine missing");
    auto& c=*g_campaign;c.current_selection_clear();c.current_selection_add(unit);c.card.clear();
    check96(c.custom_card95(unit)&&c.card.size()==3,"Authored replay callbacks failed to decode during playback");
    auto initialHash=sync89();c.run_command(0,0);check96(value_query(46,0)==1,"Authored Play/Pause action did not pause playback");
    native_step();check96(g_ui->st.current_frame==frame-1&&sync89()==initialHash,"Replay advanced during native callback pause");
    c.card.clear();c.custom_card95(unit);check96(c.card.size()==1,"Speed rows did not hide while paused");
    c.run_command(0,0);check96(value_query(46,0)==0,"Authored replay action did not resume");
    command(41,3,0,0,0);check96(value_query(48,0)==2,"Android replay rate bridge did not reach native state");
    command(41,2,0,0,0);check96(value_query(48,0)==1,"Stock slow-down did not halve multiplier");
    command(41,2,0,0,0);check96(value_query(47,0)==5,"Stock slow-down did not lower speed index");
    command(41,1,0,0,0);check96(value_query(47,0)==6,"Stock speed-up did not restore index");
    check96(sync89()==initialHash&&c.outgoing.empty(),"Replay control emitted gameplay input");
   }
   native_step();check96(g_ui->st.current_frame==frame&&sync89()==hashes[frame],"Replay controls changed recorded simulation");
  }
  command(41,4,0,0,0);command(41,3,0,0,0);auto local=g_ui->playback100;
  auto corrupted=recording;corrupted[0]^=255;auto* same=g_ui;bool rejected=false;
  try{native_replay::open(corrupted.data(),corrupted.size());}catch(const std::exception&){rejected=true;}
  check96(rejected&&g_ui==same&&g_ui->playback100.paused==local.paused&&g_ui->playback100.multiplier==local.multiplier&&g_ui->playback100.revision==local.revision,"Rejected replay changed local controls");
  for(bool fallback:{false,true}){
   if(fallback){native_replay::checkpoints.clear();native_replay::checkpoint_disabled=true;}
   native_replay::seek(fallback?40:80);int guard=0;
   while(native_replay::seeking){native_replay::pump_seek();check96(++guard<1000,"Local-paused seek failed to converge");}
   check96(g_ui->playback100.paused==local.paused&&g_ui->playback100.speed==local.speed&&g_ui->playback100.multiplier==local.multiplier&&g_ui->playback100.revision==local.revision,"Seek reset local playback control");
   check96(sync89()==hashes[g_ui->st.current_frame],"Seek after local replay controls changed world");
  }
  command(41,0,0,0,0);
  for(int frame=41;frame<=120;frame++){native_step();check96(sync89()==hashes[frame],"Continuation after paused fallback seek diverged");}
 }
 close_game();map89(map);check96(!g_ui->playback100.active&&!g_ui->playback100.paused,"Playback state leaked into new match");
}

static void direct_memory105(const std::string& map){
 open_chat101(map,1,false);native_step();native_step();auto& c=*g_campaign;
 auto* unit=find89(UnitTypes::Terran_Wraith,0);check96(unit&&unit->index==0,"Fixture first classic CUnit index changed");
 const auto address=c.eud95_unit_pointer(unit),word=address+0x8c,repulse=address+0x14c;
 check96(c.eud95_read(word)==0x06051234u&&c.st.current_minerals[0]==1234,"Authored CUnit data did not drive trigger resources");
 for(unsigned value=0;value<65536;++value){c.eud95_write(word,value,65535);check96(c.eud95_read(word)==(0x06050000u|value),"Reserved WORD changed rank/kill neighbors");}
 const auto hash=sync89();c.eud95_write(word,0xabcd,65535);check96(sync89()!=hash,"CUnit map data missing from hash");
 auto saved=save_game();const auto bytes=world_bytes89();c.eud95_write(word,0,65535);restore_game(saved);compare_world89(bytes,"CUnit map data did not survive save");
 unit=find89(UnitTypes::Terran_Wraith,0);check96(unit->unused_0x08c105==0xabcd,"Restored CUnit word lost");
 const auto index=unit->repulse_index;const auto original=c.eud95_read(repulse);const auto grid=c.st.repulse_field;
 for(unsigned byte=0;byte<2;++byte)for(unsigned value=0;value<256;++value){
  auto old=c.eud95_read(repulse);const uint32_t mask=255u<<(byte*8);
  c.eud95_write(repulse,value<<(byte*8),mask);check96(c.eud95_read(repulse)==((old&~mask)|(value<<(byte*8))),"Repulsion byte write changed neighbors");
 }
 for(unsigned y=0;y<c.game_st.repulse_field_height;++y)for(unsigned x=0;x<c.game_st.repulse_field_width;++x){
  const uint32_t value=0x3771u|(x<<16)|(y<<24);c.eud95_write(repulse,value);
  check96(c.eud95_read(repulse)==value&&unit->repulse_index==y*c.game_st.repulse_field_width+x,"Repulsion cell projection differs");
 }
 check96(c.st.repulse_field==grid,"Raw repulsion metadata store rebalanced grid counts");
 c.eud95_write(repulse,original);
 for(unsigned bit=0;bit<32;++bit){c.eud95_write(repulse,original-(1u<<bit));c.eud95_write(repulse,original);check96(c.eud95_read(repulse)==original&&c.eud95_read_shadow.empty(),"Repulsion destructive read did not restore");}
 check96(!c.eud95_write_unit_dword(repulse,0xffff0000,0xffffffffu),"Out-of-map repulsion coordinate accepted by typed writer");
 c.eud95_write(repulse,0x0037u);check96(unit->repulse_index==0,"Repulsion clear did not reach native cell");
 c.st.repulse_field[0]=0;state_functions::execute_movement_struct a{};a.exact_position=unit->exact_position;a.position=unit->position;
 check96(!c.apply_repulse_field(unit,a),"Zero chosen cell applied pressure");
 c.st.repulse_field[0]=16;state_functions::execute_movement_struct b{};b.exact_position=unit->exact_position;b.position=unit->position;
 check96(c.apply_repulse_field(unit,b)&&b.exact_position!=a.exact_position,"Chosen repulsion cell did not change native movement");
 const auto before=c.st.repulse_field[0];c.decrement_repulse_field(unit);check96(c.st.repulse_field[0]==before-1,"Native decrement ignored selected cell");
 c.eud95_write(repulse,original);auto state=save_game();const auto pressure=sync89();c.eud95_write(repulse,0);restore_game(state);check96(sync89()==pressure,"Saved repulsion metadata changed");
 auto* fresh=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_Marine),xy(1000,1000),0);check96(fresh&&fresh->unused_0x08c105==0,"New CUnit retained previous unused word");
 c.eud95_write(c.eud95_unit_pointer(fresh)+0x8c,65535,65535);
 const auto fresh_id=fresh->index;const auto dead_word=c.eud95_unit_pointer(fresh)+0x8c;c.kill_unit(fresh);
 check96(c.unit_dying(fresh)&&fresh->order_state==0,"Pending death fixture changed");
 c.eud95_write(dead_word,0x1234,65535);check96(c.eud95_read(dead_word)==0x1234,"Pending death lost reserved word write");
 for(int i=0;i<4&&fresh->order_state==0;++i)native_step();
 check96(fresh->order_state==1&&fresh->sprite,"Native death animation was not reached");
 c.eud95_write(dead_word,0x9876,65535);check96(c.eud95_read(dead_word)==0x9876,"Death animation lost reserved word write");
 check96(!c.eud95_write_unit_dword(dead_word,0x11229876u,0xffffffffu),"Death record rank/kills mutation accepted");
 auto dying_save=save_game();auto dying_hash=sync89();c.eud95_write(dead_word,0x8765,65535);check96(sync89()!=dying_hash,"Death record word missing from hash");restore_game(dying_save);check96(sync89()==dying_hash&&c.eud95_read(dead_word)==0x9876,"Death word not saved/restored");
 for(int i=0;i<120;++i)native_step();
 check96(!c.eud95_write_unit_dword(dead_word,1,65535),"Free reserved word unexpectedly writable");
 bool reused=false;for(int i=0;i<32;++i){auto* next=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_Marine),xy(1000,1000),0);check96(next,"Cannot allocate reuse CUnit");if(next->index==fresh_id){check96(next->unused_0x08c105==0,"Reused CUnit retained map data");reused=true;break;}}
 check96(reused,"Freed CUnit was not reused");
}
static void queues105(const std::string& map){
 open_chat101(map,1,false);native_step();native_step();auto& c=*g_campaign;c.st.current_minerals[0]=10000;c.st.current_gas[0]=10000;
 auto* nexus=c.create_initial_unit(c.get_unit_type(UnitTypes::Protoss_Nexus),xy(1000,1000),0);check96(nexus,"Queue Nexus fixture failed");
 const uint32_t address=c.eud95_unit_pointer(nexus);check96(c.train_unit(nexus,c.get_unit_type(UnitTypes::Protoss_Probe)),"Native train command failed");
 const auto minerals=c.st.current_minerals[0];c.eud95_write(address+0x98,228,65535);
 check96(nexus->build_queue.empty()&&c.st.current_minerals[0]==minerals&&nexus->secondary_order_type->id==Orders::Train,"Raw queue clear refunded or replaced order");
 c.secondary_order_Train(nexus);check96(nexus->secondary_order_type->id==Orders::Nothing,"Native Train consumer ignored cleared queue");
 check96(c.train_unit(nexus,c.get_unit_type(UnitTypes::Protoss_Probe)),"Second train failed");c.eud95_write(address+0x98,unsigned(UnitTypes::Protoss_Zealot),65535);
 c.secondary_order_Train(nexus);check96(nexus->current_build_unit&&c.unit_is(nexus->current_build_unit,UnitTypes::Protoss_Zealot)&&nexus->secondary_order_state==2,"Native Train did not consume substituted queue type");
 auto* building=nexus->current_build_unit;nexus->secondary_order_type=c.get_order_type(Orders::Nothing);const auto paid=c.st.current_minerals[0];
 c.eud95_write(address+0x98,228,65535);check96(nexus->current_build_unit==building&&building->sprite&&!c.unit_dying(building)&&nexus->secondary_order_state==2&&c.st.current_minerals[0]==paid,"Queue clear invented hidden-unit cleanup/refund");
 c.eud95_write(address+0x98,0x00010000u);c.eud95_write(address+0x9c,0x00030002u);c.eud95_write(address+0xa0,0x12340004u);
 check96(nexus->build_queue.size()==5&&c.eud95_read(address+0xa0)==0x12340004u,"Five-entry queue or adjacent energy lost");
 for(unsigned i=0;i<5;++i)check96(unsigned(nexus->build_queue[i]->id)==i,"Queue slot projection differs");
 const auto hash=sync89();check96(!c.eud95_write_unit_dword(address+0x98,229,65535)&&!c.eud95_write_unit_dword(address+0x98,228u<<16,0xffff0000u)&&sync89()==hash,"Invalid ID or hole changed queue");
 const auto old=c.eud95_read(address+0x98);c.eud95_write(address+0x98,old-0x80000000u);c.eud95_write(address+0x98,old);check96(c.eud95_read_shadow.empty()&&c.eud95_read(address+0x98)==old,"Queue destructive reader did not restore");
 auto saved=save_game();const auto world=world_bytes89();c.eud95_write(address+0xa0,228,65535);check96(sync89()!=hash,"Queue suffix edit missing from hash");restore_game(saved);compare_world89(world,"Queue save restore differs");
 auto* carrier=c.create_initial_unit(c.get_unit_type(UnitTypes::Protoss_Carrier),xy(1400,1400),0);check96(carrier,"Fighter fixture failed");carrier->build_queue.push_back(c.get_unit_type(UnitTypes::Protoss_Interceptor));c.set_secondary_order(carrier,c.get_order_type(Orders::TrainFighter));c.eud95_write(c.eud95_unit_pointer(carrier)+0x98,228,65535);c.secondary_order_TrainFighter(carrier);check96(carrier->secondary_order_state==3,"Fighter consumer ignored empty queue");
 auto* drone=c.create_initial_unit(c.get_unit_type(UnitTypes::Zerg_Drone),xy(1700,1600),0);check96(drone,"Drone reservation fixture failed");drone->build_queue.push_back(c.get_unit_type(UnitTypes::Zerg_Hatchery));c.set_unit_order(drone,c.get_order_type(Orders::DroneStartBuild),xy(1700,1600));
 const auto drone_queue=c.eud95_unit_pointer(drone)+0x98;check96(!c.eud95_write_unit_dword(drone_queue,228,65535)&&drone->build_queue.size()==1,"DroneStartBuild reservation clear accepted");
 c.order_DroneStartBuild(drone);check96(drone->order_type->id==Orders::DroneLand,"DroneStartBuild consumer did not transition");c.order_DroneLand(drone);check96(!drone->build_queue.empty(),"Rejected clear did not preserve DroneLand consumer reservation");
 for(auto order:{Orders::DroneLand,Orders::DroneBuild,Orders::ZergUnitMorph,Orders::ZergBuildingMorph,Orders::PlaceProtossBuilding}){c.set_unit_order(drone,c.get_order_type(order));check96(!c.eud95_write_unit_dword(drone_queue,228,65535)&&drone->build_queue.size()==1,"Construction/morph reservation edit accepted");}
 auto* scv=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_SCV),xy(1900,1600),0);check96(scv,"Terran reservation fixture failed");scv->build_queue.push_back(c.get_unit_type(UnitTypes::Terran_Supply_Depot));c.set_unit_order(scv,c.get_order_type(Orders::PlaceBuilding),xy(1900,1600));
 const auto scv_queue=c.eud95_unit_pointer(scv)+0x98;check96(!c.eud95_write_unit_dword(scv_queue,228,65535)&&scv->build_queue.size()==1,"Terran placement reservation edit accepted");c.order_PlaceBuilding(scv);check96(!scv->build_queue.empty(),"Rejected clear did not preserve Terran placement reservation");
 c.set_unit_order(scv,c.get_order_type(Orders::ConstructingBuilding));check96(!c.eud95_write_unit_dword(scv_queue,228,65535),"Active construction queue mutation accepted");
}
static void player105(const std::string& map){
 open_chat101(map,1,true);auto& c=*g_campaign;const auto initial=c.rep.player_names;
 advance_chat101(true);advance_chat101(true);
 check96(c.st.players[0].force==4&&c.st.current_gas[0]==4321&&c.deaths[0][126]==1,"Authored force byte did not drive Force4 resource action");
 check96(c.deaths[0][125]>0,"Initial Force1 owner copy was re-expanded after force edit");
 check96(c.st.eud95.player_names96[0][0]=='N'&&c.rep.player_names==initial,"Authored live name overwrote initial replay roster");
 for(unsigned p=0;p<12;++p){
  const uint32_t row=0x57eee0u+p*36;const auto prefix=c.eud95_read(row+8)&65535u;
  for(unsigned force=0;force<=4;++force){c.eud95_write(row+8,force<<16,0xff0000);check96(c.st.players[p].force==int(force)&&(c.eud95_read(row+8)&65535u)==prefix,"Force write changed controller/race");}
  c.eud95_write(row+8,1u<<16,0xff0000);const auto h=sync89();c.eud95_write(row+8,2u<<16,0xff0000);check96(sync89()!=h,"Live force missing from hash");
  for(unsigned i=0;i<24;++i){const uint32_t at=row+11+i,word=at&~3u,shift=(at&3)*8;c.eud95_write(word,uint32_t('A'+i%26)<<shift,255u<<shift);}
  check96(c.st.eud95.player_names96[p][0]=='A'&&c.st.eud95.player_names96[p][23]=='X'&&!c.st.eud95.player_names96[p][24],"Name boundary write differs");
  const auto old=c.eud95_read(row+8);check96(!c.eud105_write_player105(row+8,old^1u),"Player controller mutation accepted");check96(!c.eud105_write_player105(row+8,(old&~0xff0000u)|(5u<<16)),"Invalid force accepted");
  check96(!c.eud105_write_player105(row+32,0x01000000u),"Unterminated name accepted");
  for(unsigned offset=0;offset<36;offset+=4){const auto old=c.eud95_read(row+offset);c.eud95_write(row+offset,old-0x80000000u);c.eud95_write(row+offset,old);check96(c.eud95_read(row+offset)==old&&c.eud95_read_shadow.empty(),"Restored player DWORD retained shadow");}
 }
 uint32_t roster=0;c.eud97_readonly_replay_roster97(0x6d0fdcu,roster);const auto& original=initial[0];for(unsigned i=0;i<4;++i)check96(uint8_t(roster>>(8*i))==(i<original.size()?uint8_t(original[i]):0),"Replay roster name changed with live name");
 c.st.eud_chat_mode101[0]=2;const auto line=c.st.eud95.text_index96[1];c.on_eud_chat96(0,"body");const auto& text=c.st.eud95.text_bytes96[1];check96(std::equal(c.st.eud95.player_names96[0].begin(),c.st.eud95.player_names96[0].begin()+24,text.begin()+line*218),"Chat did not consume authored name");
 c.eud95_write(0x57eee8u,0xb5000000u,0xff000000u);c.eud95_write(0x57eeecu,0x20cdb8bfu);c.eud95_write(0x57eef0u,0xe2b9203au);c.eud95_write(0x57eef4u,0x0000e2b1u);
 check96(c.eud105_player_names_view105().find("\n1b5bfb8cd203a20b9e2b1e2\n")!=std::string::npos,"Live name presentation lost CP949 bytes");
 c.on_eud_chat96(0,"legacy");const std::string wire=c.eud96_text_view96();check96(wire.find("b5bfb8cd203a20b9e2b1e23a07")!=std::string::npos&&std::all_of(wire.begin(),wire.end(),[](unsigned char b){return b<128;}),"Authored CP949 chat name was not hex-protected for JNI");
 while(net_remaining>0)net_step();auto save=net_save();const auto world=world_bytes89();c.eud95_write(0x57eee8u,0,0xffff0000u);net_restore(save);compare_world89(world,"Player name/force save changed");
}
static void recipients105(const std::string& map){
 for(unsigned timing:{1u,2u}){
  open_chat101(map,timing,true);auto& c=*g_campaign;c.eud95_initialize();
  c.st.alliances[0].fill(0);c.st.alliances[0][0]=1;c.st.alliances[0][1]=2;c.st.alliances[2][0]=1;
  for(unsigned mode:{2u,3u,4u})for(unsigned mask:{0u,1u,2u,5u,127u,255u}){
   bwgame::a_vector<uint8_t> data;bwgame::bw_cmd input(data);input.eud_chat_recipients105(mode,mask);apply_chat101(0,data);
   check96(word_chat101(0)==mode&&c.st.eud_chat_recipients105[0]==mask,"Ordered recipient selection differs");
   const auto indices=c.st.eud95.text_index96;const unsigned expected=mode==2?255u:mode==3?3u:mask;
   data.clear();input.eud_chat96(reinterpret_cast<const uint8_t*>("recipient105"),12);apply_chat101(0,data);
   check96(word_chat101(0)==0,"Filtered submission did not close editor");
   for(unsigned p=0;p<8;++p)check96(c.st.eud95.text_index96[p]==((expected&(1u<<p))?(indices[p]>=10?0:indices[p]+1):indices[p]),"Chat reached wrong recipient buffer");
  }
  bwgame::a_vector<uint8_t> data;bwgame::bw_cmd input(data);input.eud_chat_recipients105(4,5);apply_chat101(0,data);
  auto saved=net_save();const auto world=world_bytes89();const auto hash=sync89();c.st.eud_chat_recipients105[0]=255;check96(sync89()!=hash,"Recipient mask absent from hash");net_restore(saved);compare_world89(world,"Open filtered editor changed on restore");
  check96(word_chat101(0)==4&&c.st.eud_chat_recipients105[0]==5,"Save lost selected chat recipients");
  for(unsigned mode:{0u,1u,5u,255u}){data.clear();input.eud_chat_recipients105(mode,7);reject96([&]{net_validate(data.data(),data.size());},"Invalid recipient mode accepted");}
  data.clear();input.eud_chat_recipients105(3,255);apply_chat101(7,data);check96(word_chat101(7)==0,"Inactive player opened filtered chat");
  for(int viewer:{-1,0,1,7}){c.my_player=viewer;c.scenario_view_player=viewer;check96(word_chat101(0)==4&&c.eud105_chat_recipients105(0)==5,"Recipient state depends on viewer");}c.my_player=0;c.scenario_view_player=-1;
  open_chat101(map,timing,false);data.clear();input.eud_chat_recipients105(3,255);reject96([&]{net_validate(data.data(),data.size());},"Offline allied editor accepted");
 }
}
static void timeline105(unsigned frame){
 auto& cmd=g_ui->cmds;
 if(frame==8)cmd.eud_chat_recipients105(3,255);
 if(frame==60)cmd.eud_chat_recipients105(4,5);
 if(frame==108)cmd.eud_chat_recipients105(4,3);
 if(frame==52||frame==100||frame==148||frame==220)cmd.eud_chat96(reinterpret_cast<const uint8_t*>("recorded105"),11);
 if(frame==180)cmd.eud_chat_recipients105(2,255);
}
static void step105(bool recorded=true){
 if(native_replay::is_active()){native_step();return;}
 if(g_ui->st.current_frame%4==0){collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;batch[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);}
 net_step();
}
static void record105(const std::string& map,unsigned timing){
 open_chat101(map,timing,true);std::vector<uint64_t> hashes;std::vector<uint8_t> save,world;
 for(unsigned frame=0;frame<240;++frame){timeline105(frame);step105();hashes.push_back(sync89());if(frame==35){save=net_save();world=world_bytes89();}}
 check96(g_campaign->deaths[0][123]>0&&g_campaign->deaths[0][124]>0,"Authored mode3/4 conditions never ran");
 const auto final=world_bytes89(),replay=native_replay::save();net_restore(save);compare_world89(world,"Filtered chat snapshot differs");
 for(unsigned frame=36;frame<240;++frame){timeline105(frame);step105();check96(sync89()==hashes[frame],"Filtered chat saved continuation diverged");}compare_world89(final,"Saved filtered chat final world differs");
 for(int viewer:{-1,0,1,2}){open_chat101(map,timing,true);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);for(unsigned frame=0;frame<240;++frame){step105(false);check96(sync89()==hashes[frame],"Filtered chat replay differs by viewpoint");}}
}
static void replay_bridge105(const std::string& map){
 map89(map);for(int frame=0;frame<60;++frame)native_step();const auto replay=native_replay::save();
 for(int view:{-1,0,1}){
  native_replay::open(replay.data(),replay.size());native_replay::set_view(view);for(int frame=0;frame<10;++frame)native_step();
  auto* unit=find89(UnitTypes::Terran_Marine,0);check96(unit,"Replay card unit missing");g_ui->current_selection_clear();g_ui->current_selection_add(unit);g_ui->refresh_card();
  check96(g_ui->card.size()==3&&g_ui->card_text.find("Replay")!=std::string::npos&&g_ui->card_text.find('\0')==std::string::npos,"Selected authored replay card not exposed through normal HUD");
  const auto state=sync89();const auto outgoing=g_ui->outgoing;const int token=g_ui->command_token(g_ui->card[0]);
  command(35,0,token^1,0,0);check96(!g_ui->playback100.paused,"Stale replay-card token executed");
  command(35,0,token,0,0);check96(g_ui->playback100.paused&&g_ui->card.size()==1,"Actual host button bridge did not pause/rebuild authored card");
  native_step();check96(g_ui->st.current_frame==10&&sync89()==state&&g_ui->outgoing==outgoing,"Authored replay button altered simulation");
  command(35,0,g_ui->command_token(g_ui->card[0]),0,0);check96(!g_ui->playback100.paused,"Actual host button bridge did not resume");
  command(35,2,g_ui->command_token(g_ui->card[2]),0,0);check96(g_ui->playback100.multiplier==2,"Authored faster button did not change native playback");
 }
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-memory105 CORE FIXTURES");core89(argv[1]);const std::string dir=argv[2],map=dir+"/eud-common-memory105.scx";
 direct_memory105(map);queues105(map);player105(map);recipients105(map);for(unsigned timing:{1u,2u})record105(map,timing);
 for(unsigned timing:{1u,2u})for(bool network:{false,true})recorded_chat101(dir+"/chat101-eud.scx",timing,network);
 controls100();replay100(dir+"/eud-replay100.scx");replay_bridge105(dir+"/eud-replay100.scx");close_game();
 std::cout<<"RESULT {\"checks\":"<<checks96<<",\"engineVersion\":"<<native_replay::ENGINE<<",\"chatModes\":5,\"repulseNativeConsumer\":true,\"reservedUnitWord\":true,\"authoredReplayBridge\":true,\"saveContinuationFrames\":1272,\"replayFrames\":6160}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL after "<<checks96<<" checks: "<<e.what()<<'\n';return 1;}}
