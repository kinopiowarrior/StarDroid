// Original-map input companions. These never replace the historical ordinary
// profile and never write map variables, native unit fields or queued actions.
// Only normal framed keyboard/pointer input is supplied to the original code.
static bool bounce_controls105(const std::string& map){return map.find("yzq5jHGx-")!=std::string::npos;}
static bool random_controls105(const std::string& map){return map.find("Random Hero Defense")!=std::string::npos;}
static constexpr std::array<int,3> bounce_press105{{512,704,896}};
static constexpr std::array<int,3> bounce_release105{{576,768,928}};
static constexpr std::array<uint8_t,3> bounce_keys105{{'D','A','W'}};
static const std::array<xy,3> bounce_direction105{{xy(1,0),xy(-1,0),xy(0,-1)}};
struct control_phase105 {
 uint32_t id=0;xy start{},finish{},without{};uint64_t beforeHash=0;
 bool held=false,released=false,decoded=false,moved=false,causal=false;unsigned firstMovementFrame=0;
};
struct original_controls105 {
 bool random=false;std::array<control_phase105,3> phases{};
 bool solo=false,oneHumanLan=false,banBefore=false,banAfter=false;unsigned banFrame=0;uint32_t banSession=0,banVotes=0;
 bool pointerHeld=false,pointerReleased=false,queued=false,selected=false,targeted=false,moved=false;
 bool decodedHeld=false,decodedReleased=false,decodedCausal=false;unsigned decodedFrame=0;std::vector<uint32_t> decodedTimeline;
 uint32_t unit=0;uint16_t classic=0;xy start{},target{};unsigned queuedFrame=0,selectedFrame=0,movementFrame=0;
 std::array<uint8_t,15> queue{};
};
static unit_t* bounce_ball105(){
 unit_t* found=nullptr;uint32_t best=0;
 // Original TRIG1473 creates type215 for the player; movement/round routines
 // move that native gameplay marker. Type58 is named ForNQC and is a proxy.
 for(auto* u:ptr(g_ui->st.player_units[0]))if(g_ui->unit_is(u,UnitTypes::Powerup_Flag)&&!g_ui->unit_dying(u)){
  const auto id=g_ui->get_unit_id(u).raw_value;if(!found||id<best){found=u;best=id;}
 }
 return found;
}
static void controls_command105(const std::string& map,int frame,int omitted=-1){
 std::array<std::vector<uint8_t>,8> batches;
 if(frame==0)for(int p:humans96)if(net_active||p==0){a_vector<uint8_t> bytes;bw_cmd command(bytes);command.eud_camera95({0,0});batches[p].assign(bytes.begin(),bytes.end());}
 a_vector<uint8_t> bytes;bw_cmd command(bytes);
 if(random_controls105(map)){
  if(omitted!=0&&frame==64)command.eud_pointer105(3,{320,200});
  if(omitted!=0&&frame==112)command.eud_pointer105(4,{320,200});
 }else{
  for(size_t p=0;p<3;++p)if(int(p)!=omitted){
   if(frame==bounce_press105[p])command.eud_key95(bounce_keys105[p],true);
   if(frame==bounce_release105[p])command.eud_key95(bounce_keys105[p],false);
  }
 }
 batches[0].insert(batches[0].end(),bytes.begin(),bytes.end());
 if(net_active)net_apply_all(batches);else g_ui->outgoing.insert(g_ui->outgoing.end(),batches[0].begin(),batches[0].end());
}
static void controls_tick105(){if(net_active)net_step();else native_step();}
static void controls_before105(original_controls105& input,int frame){
 if(input.random)return;
 if(input.solo&&frame==423){
  unsigned markers=0;for(auto* u:ptr(g_ui->st.player_units[0]))markers+=unsigned(u->unit_type->id)==195&&!g_ui->unit_dying(u);
  uint32_t session=0;g_campaign->eud100_readonly_session100(0x57f1e0u,session);
  input.banSession=session;input.banVotes=g_campaign->deaths[0][175];
  input.banBefore=input.banVotes<=1&&session>=0x10101u&&g_ui->st.current_gas[0]>0;
 }
 for(size_t p=0;p<3;++p)if(frame==bounce_press105[p]){
  auto* ball=bounce_ball105();need96(ball!=nullptr,"Original Bounce has no live player-one ball at its control phase");
  auto& phase=input.phases[p];phase.id=g_ui->get_unit_id(ball).raw_value;phase.start=phase.finish=ball->position;phase.beforeHash=sync89();
  std::cout<<"CONTROL_START key="<<char(bounce_keys105[p])<<" frame="<<frame<<" unit="<<phase.id<<" pos="<<phase.start.x<<','<<phase.start.y<<"\n";
 }
}
static void controls_observe105(original_controls105& input,int frame){
 if(input.solo&&(frame==424||frame==425)&&!input.banAfter){
  unsigned markers=0;for(auto* u:ptr(g_ui->st.player_units[0]))markers+=unsigned(u->unit_type->id)==195&&!g_ui->unit_dying(u);
  input.banAfter=input.banBefore&&!markers&&!g_ui->st.current_gas[0]&&g_campaign->deaths[0][168]==1;
  if(input.banAfter)input.banFrame=frame;
  std::cout<<"CONTROL_SOLO_BAN frame="<<frame<<" before="<<input.banBefore<<" after="<<input.banAfter<<" session="<<input.banSession<<" votes="<<input.banVotes<<" markers="<<markers<<"\n";
 }
 if(input.random){
  const auto* decoded=g_campaign->eud95_blob(0x19b7c484u,4);need96(decoded!=nullptr||frame<=64,"Original Random Hero decoded player input array is absent after startup");
  const uint32_t value=decoded?g_campaign->eud95_le(decoded):0;input.decodedTimeline.push_back(value);
  if(frame>64&&frame<=112&&value==1){if(!input.decodedHeld)input.decodedFrame=frame;input.decodedHeld=true;}
  if(input.decodedHeld&&frame>=116&&value==0)input.decodedReleased=true;
  const auto& pointer=g_ui->st.eud_pointer105[0];
  if(frame>64&&frame<=112)input.pointerHeld|=(pointer.flags&8u)!=0;
  if(frame>=116)input.pointerReleased|=(pointer.flags&8u)==0;
  const auto& q=g_ui->st.eud_command_buffers105[0];
  if(!input.queued&&q.used==15){
   const auto& b=q.bytes;
   if(b[0]==9&&b[1]==1&&b[4]==0x15&&b[5]==64&&b[6]==0&&b[7]==80&&b[8]==0&&
      b[9]==0&&b[10]==0&&b[11]==228&&b[12]==0&&b[13]==6&&b[14]==0){
    input.classic=uint16_t(b[2])|(uint16_t(b[3])<<8);
    auto* u=g_ui->get_unit(classic_unit_id(input.classic));need96(u&&u->owner==0,"Original Random Hero queue selected no real player-one unit");
    input.unit=g_ui->get_unit_id(u).raw_value;input.start=u->position;input.target={64,80};input.queued=true;input.queuedFrame=frame;
    std::copy_n(b.begin(),15,input.queue.begin());
    std::cout<<"CONTROL_QUEUE frame="<<frame<<" classic="<<input.classic<<" unit="<<input.unit<<" type="<<unsigned(u->unit_type->id)
             <<" from="<<input.start.x<<','<<input.start.y<<" target=64,80\n";
   }
  }
  if(input.queued){
   auto* u=g_ui->get_unit(unit_id(input.unit));
   if(frame>=65&&frame<=72){
    const auto& selection=g_campaign->current_action_state.selection[0];
    std::cout<<"CONTROL_NATIVE frame="<<frame<<" queueUsed="<<q.used<<" selected="<<selection.size()<<" exists="<<(u!=nullptr);
    if(u)std::cout<<" owner="<<u->owner<<" dying="<<g_ui->unit_dying(u)<<" status="<<uint32_t(u->status_flags)<<" order="<<unsigned(u->order_type->id)
                  <<" state="<<u->order_state<<" target="<<u->order_target.pos.x<<','<<u->order_target.pos.y<<" pos="<<u->position.x<<','<<u->position.y;
    std::cout<<"\n";
   }
   if(u&&!g_ui->unit_dying(u)){
    const auto& selection=g_campaign->current_action_state.selection[0];
    if(std::find(selection.begin(),selection.end(),u)!=selection.end()){
     if(!input.selected)input.selectedFrame=frame;input.selected=true;
    }
    if(input.selected&&u->order_type->id==Orders::Move&&u->order_target.pos==input.target)input.targeted=true;
    const xy delta=u->position-input.start,toward=input.target-input.start;
    if(input.targeted&&(int64_t(delta.x)*toward.x+int64_t(delta.y)*toward.y)>0){
     if(!input.moved){input.movementFrame=frame;std::cout<<"CONTROL_MOVE frame="<<frame<<" pos="<<u->position.x<<','<<u->position.y<<"\n";}input.moved=true;
    }
   }
  }
 }else for(size_t p=0;p<3;++p){
  auto& phase=input.phases[p];if(!phase.id||frame>bounce_release105[p]+8)continue;
  if(frame>=512&&frame<=528){std::cout<<"CONTROL_GAME frame="<<frame;for(unsigned id:{179u,180u,186u,187u,207u,213u})std::cout<<" death"<<id<<"="<<g_campaign->deaths[0][id];for(auto* u:ptr(g_ui->st.player_units[0]))if(unsigned(u->unit_type->id)==195&&!g_ui->unit_dying(u))std::cout<<" marker195="<<u->position.x<<","<<u->position.y;std::cout<<"\n";}
  if(frame>bounce_press105[p]&&frame<=bounce_release105[p]){phase.held|=g_ui->st.eud_keys95[0][bounce_keys105[p]]!=0;
   const std::array<uint32_t,3> codes{{2,1,8}};phase.decoded|=phase.held&&g_campaign->deaths[0][180]==codes[p];
  }
  if(auto* ball=g_ui->get_unit(unit_id(phase.id));ball&&!g_ui->unit_dying(ball)){
   phase.finish=ball->position;const xy delta=phase.finish-phase.start,d=bounce_direction105[p];
   if(phase.held&&delta.x*d.x+delta.y*d.y>0){if(!phase.moved)phase.firstMovementFrame=frame;phase.moved=true;}
  }
  if(frame==bounce_release105[p]+8){
   phase.released=!g_ui->st.eud_keys95[0][bounce_keys105[p]];
   std::cout<<"CONTROL_PHASE key="<<char(bounce_keys105[p])<<" held="<<phase.held<<" released="<<phase.released<<" moved="<<phase.moved
            <<" first="<<phase.firstMovementFrame<<" start="<<phase.start.x<<','<<phase.start.y<<" finish="<<phase.finish.x<<','<<phase.finish.y<<"\n";
  }
 }
}
static void controls_identity105(const std::string& map){
 need96(bounce_controls105(map)||random_controls105(map),"Authored control companion has no original-map input profile");
 if(random_controls105(map))need96(timing_profile99==2,"Random Hero input companion requires its admitted Modern timing profile");
 if(bounce_controls105(map)){
  // The ordinary parsed trigger view can normalize extended unit/group IDs.
  // Verify these EUD definitions in the unchanged original CHK bytes instead.
  const auto chk=read_asset(3,"staredit/scenario.chk");const uint8_t* triggers=nullptr;size_t triggerBytes=0;
  for(size_t at=0;at+8<=chk.size();){const size_t n=native_replay::u32(chk.data()+at+4);if(n>chk.size()-at-8)break;
   if(!std::memcmp(chk.data()+at,"TRIG",4)){triggers=chk.data()+at+8;triggerBytes=n;}at+=8+n;
  }
  need96(triggers&&triggerBytes>=1392u*2400u,"Original Bounce control/round-ban trigger table is absent");
  const auto* ban=triggers+1391u*2400u;
  need96(native_replay::u32(ban+4)==4294955935u&&native_replay::u32(ban+8)==0x10101u&&ban[14]==0&&ban[15]==15
      &&native_replay::u32(ban+24)==13&&native_replay::u32(ban+28)==1&&ban[32]==175&&ban[34]==1&&ban[35]==15
      &&ban[346]==22&&ban[344]==195&&native_replay::u32(ban+336)==13&&ban[378]==26&&ban[376]==1&&native_replay::u32(ban+372)==0,
      "Original Bounce solo round-ban rule changed");
  const std::array<unsigned,3> indices{{415,414,421}};
  const std::array<uint32_t,3> addresses{{0x596a5cu,0x596a58u,0x596a6cu}};
  const std::array<uint32_t,3> values{{1u,0x100u,0x1000000u}};
  for(size_t k=0;k<3;++k){const auto* c=triggers+indices[k]*2400u;const uint32_t group=native_replay::u32(c+4),unit=uint32_t(c[12])|(uint32_t(c[13])<<8);
   need96(c[15]==15&&c[14]==10&&uint32_t(0x58a364u+group*4u+unit*48u)==addresses[k]&&native_replay::u32(c+8)==values[k]&&c[2372+7],
          "Original Bounce D/A/W condition bytes changed");
  }
 }
}
static bool controls_success105(const original_controls105& input){
 if(input.random)return input.pointerHeld&&input.pointerReleased&&input.queued&&input.selected&&input.targeted&&input.decodedHeld&&input.decodedReleased&&input.decodedCausal;
 return std::all_of(input.phases.begin(),input.phases.end(),[](const auto& p){return p.held&&p.released&&p.decoded&&p.moved&&p.causal;});
}
static void authored_controls105(const std::string& map,bool solo=false,bool oneHumanLan=false){
 constexpr int requested=1600,checkpoint=1000,comparison=1480,viewpointFrames=1200;
 load96(map,0,solo,oneHumanLan);controls_identity105(map);need96(net_active!=solo,"Authored controls have the wrong network/solo mode");
 const auto humans=solo?std::vector<int>{0}:humans96;original_controls105 input;input.random=random_controls105(map);input.solo=solo;input.oneHumanLan=oneHumanLan;
 need96(!(solo||oneHumanLan)||!input.random,"Random Hero companion retains its occupied multiplayer roster");
 if(oneHumanLan){need96(humans96.size()==1&&humans96[0]==0&&g_campaign->network_scenario,"Bounce LAN companion needs exactly one original human and real network mode");uint32_t session=0;g_campaign->eud100_readonly_session100(0x57f1e0u,session);need96(!(session&0xff000000u),"One-human LAN incorrectly exposes custom single-player flag");}
 std::vector<uint64_t> hashes;std::vector<uint8_t> save,checkpointWorld,continued;
 for(int frame=0;frame<requested&&!g_ui->outcome;++frame){
  controls_before105(input,frame);if(frame%4==0)controls_command105(map,frame);
  controls_tick105();controls_observe105(input,g_ui->st.current_frame);hashes.push_back(sync89());
  if(g_ui->st.current_frame==checkpoint){save=solo?save_game():net_save();checkpointWorld=world_bytes89();}
  if(g_ui->st.current_frame==comparison)continued=world_bytes89();
  if(g_ui->st.current_frame%240==0){
   render89();
   if(g_ui->st.current_frame==240)capture89();
   std::cout<<"CONTROL_HEARTBEAT frame="<<g_ui->st.current_frame<<"\n";
  }
 }
 const int frames=g_ui->st.current_frame,outcome=g_ui->outcome;
 need96(frames==requested&&!outcome,"Original authored-input run ended before its bounded control/save profile");
 need96(g_ui->eud96_graphics_fallbacks96==0,"Authored input required a wireframe raster fallback");
 const auto replay=native_replay::save();need96(!save.empty()&&!continued.empty()&&!replay.empty(),"Authored control profile lacks continuity artifacts");
 if(solo)restore_game(save);else net_restore(save);verify_timing99();need96(g_ui->st.current_frame==checkpoint,"Authored control checkpoint differs");
 compare_world89(checkpointWorld,"Authored control checkpoint differs immediately after restore");
 while(g_ui->st.current_frame<comparison){if(g_ui->st.current_frame%4==0)controls_command105(map,g_ui->st.current_frame);controls_tick105();}
 if(continued!=world_bytes89()){
  auto write=[](const char* name,const std::vector<uint8_t>& bytes){std::ofstream out(name,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());};
  write("control-expected-world.bin",continued);write("control-restored-world.bin",world_bytes89());
  std::cout<<"CONTROL_SAVE_COUNTERS reads="<<g_ui->st.eud95.reads<<" writes="<<g_ui->st.eud95.writes<<" executed="<<g_ui->st.eud95.executed<<"\n";
 }
 compare_world89(continued,"Authored control saved continuation changed world");
 native_replay::open(replay.data(),replay.size());verify_timing99();
 for(int frame=0;frame<requested;++frame){native_step();need96(sync89()==hashes[frame],"Authored control replay differs at a simulation frame");}
 // The original NQC proxy deliberately cannot move physically. Its native
 // move target carries an encoded bit that the original program decodes into
 // this per-player shared input array; observe the array without any writes.
 if(input.random){
  load96(map,0,false);controls_identity105(map);
  for(int frame=0;frame<160;++frame){
   if(frame%4==0)controls_command105(map,frame,0);controls_tick105();
   if(frame<64)need96(sync89()==hashes[frame],"Random Hero omitted-pointer witness differs before input");
   const auto* decoded=g_campaign->eud95_blob(0x19b7c484u,4);need96(decoded!=nullptr||frame<64,"Random Hero neutral decoded array is absent after startup");
   const uint32_t value=decoded?g_campaign->eud95_le(decoded):0;
   if(frame>=64&&frame<112&&input.decodedTimeline[frame]==1&&value==0)input.decodedCausal=true;
  }
 }
 // Counterfactuals remove one input pulse from an otherwise identical stream.
 // This rejects natural vertical bouncing as evidence that W caused a jump.
 if(!input.random)for(size_t omitted=0;omitted<3;++omitted){
  load96(map,0,solo,oneHumanLan);controls_identity105(map);auto& phase=input.phases[omitted];
  const int stop=bounce_release105[omitted]+8;
  for(int frame=0;frame<stop&&!g_ui->outcome;++frame){
   if(frame==bounce_press105[omitted])need96(sync89()==phase.beforeHash,"Bounce omitted-key witness did not share its exact pre-input world");
   if(frame%4==0)controls_command105(map,frame,int(omitted));controls_tick105();
  }
  need96(g_ui->st.current_frame==stop,"Bounce omitted-key witness ended early");
  if(auto* ball=g_ui->get_unit(unit_id(phase.id));ball&&!g_ui->unit_dying(ball)){
   phase.without=ball->position;const xy difference=phase.finish-phase.without,d=bounce_direction105[omitted];
   phase.causal=difference.x*d.x+difference.y*d.y>0;
  }
  std::cout<<"CONTROL_CAUSAL key="<<char(bounce_keys105[omitted])<<" input="<<phase.finish.x<<','<<phase.finish.y
           <<" omitted="<<phase.without.x<<','<<phase.without.y<<" directionalDifference="<<phase.causal<<"\n";
 }
 // Every authored human viewpoint receives exactly the same P0 input stream.
 // The local device never supplies or rewrites canonical simulation state.
 for(int viewer:humans){
  load96(map,viewer,solo,oneHumanLan);controls_identity105(map);
  for(int frame=0;frame<viewpointFrames&&!g_ui->outcome;++frame){
   if(frame%4==0)controls_command105(map,frame);controls_tick105();
   need96(sync89()==hashes[frame],"Authored controls depend on local human viewpoint");
  }
  need96(g_ui->st.current_frame==viewpointFrames,"Authored control viewpoint ended early");
 }
 const bool passed=controls_success105(input);
 std::cout<<"RESULT {\"testedBuild\":105,\"timingProfile\":"<<timing_profile99<<",\"providerTurnsPerSecond\":"<<provider_rate99
  <<",\"authoredControlValidation\":true,\"authoredControlsPassed\":"<<(passed?"true":"false")<<",\"solo\":"<<(solo?"true":"false")<<",\"oneHumanLan\":"<<(oneHumanLan?"true":"false")<<",\"inputProfile\":\""<<(input.random?"original right-button queue":"original D/A/W keys")
  <<"\",\"frames\":"<<frames<<",\"outcome\":"<<outcome<<",\"saveFrame\":"<<checkpoint<<",\"saveContinuationFrame\":"<<comparison
  <<",\"saveContinuationVerified\":true,\"replayVerified\":true,\"replayFrames\":"<<requested<<",\"viewpointIndependent\":"<<(humans.size()>1?"true":"false")<<",\"sameInputRepeatVerified\":true,\"humanViewpoints\":"<<humans.size()<<",\"viewpointFrames\":"<<viewpointFrames
  <<",\"authoredSoloRoundBanVerified\":"<<(input.banAfter?"true":"false")<<",\"authoredSoloBanFrame\":"<<input.banFrame<<",\"authoredSoloBanExecutionFrame\":"<<(input.banFrame?input.banFrame-1:0)<<",\"authoredSoloBanSessionWord\":"<<input.banSession<<",\"authoredSoloBanVotes\":"<<input.banVotes
  <<",\"randomPointerHeld\":"<<(input.pointerHeld?"true":"false")<<",\"randomPointerReleased\":"<<(input.pointerReleased?"true":"false")
  <<",\"randomAuthoredQueueObserved\":"<<(input.queued?"true":"false")<<",\"randomNativeSelectionObserved\":"<<(input.selected?"true":"false")
  <<",\"randomNativeMoveTargetObserved\":"<<(input.targeted?"true":"false")<<",\"randomNativeDisplacementObserved\":"<<(input.moved?"true":"false")
  <<",\"randomAuthoredInputDecodedObserved\":"<<(input.decodedHeld?"true":"false")<<",\"randomAuthoredInputReleasedObserved\":"<<(input.decodedReleased?"true":"false")<<",\"randomAuthoredCausalDifference\":"<<(input.decodedCausal?"true":"false")<<",\"randomDecodedInputAddress\":431473796,\"randomDecodedInputFrame\":"<<input.decodedFrame
  <<",\"randomQueueFrame\":"<<input.queuedFrame<<",\"randomSelectionFrame\":"<<input.selectedFrame<<",\"randomMovementFrame\":"<<input.movementFrame<<",\"bouncePhases\":[";
 for(size_t p=0;p<3;++p){const auto& phase=input.phases[p];if(p)std::cout<<',';
  std::cout<<"{\"key\":\""<<char(bounce_keys105[p])<<"\",\"held\":"<<(phase.held?"true":"false")<<",\"released\":"<<(phase.released?"true":"false")
   <<",\"authoredInputDecoded\":"<<(phase.decoded?"true":"false")<<",\"moved\":"<<(phase.moved?"true":"false")<<",\"causalDirectionalDifference\":"<<(phase.causal?"true":"false")<<",\"firstMovementFrame\":"<<phase.firstMovementFrame
   <<",\"start\":["<<phase.start.x<<','<<phase.start.y<<"],\"finish\":["<<phase.finish.x<<','<<phase.finish.y<<"],\"withoutKey\":["<<phase.without.x<<','<<phase.without.y<<"]}";
 }
 std::cout<<"],\"includedInHistoricalGameplayModes\":false,\"fullPlaythrough\":false,\"checks\":"<<checks96<<"}\n";
 need96(passed,input.random?"Original right-button input did not produce its queued selection, native target and causally decoded shared input":"Original D/A/W input did not cause all required ball movements against omitted-key witnesses");
}
