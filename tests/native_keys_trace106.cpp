// Diagnostic only: a passing reproduction does not admit the original map.
// Unchanged user EUD archives: admission, simulation, save, replay, viewpoints.
// The executable never rewrites the original map or strips its compiled payload.
#define main ums_integration89_unused_main
#include "native_ums_integration89.cpp"
#undef main
#include <tuple>

static int checks96=0,local96=-1;
static unsigned timing_profile99=1,provider_rate99=24;
static int input_owner97(const std::string& map){return map.find("dDzjhH8B-")!=std::string::npos||map.find("97RxyDYs-")!=std::string::npos?1:0;}
static std::vector<int> humans96;
static void need96(bool value,const char* why){++checks96;need89(value,why);}
static void verify_timing99(){
 need96(g_ui->st.eud95.timing_profile99==timing_profile99,"Actual world timing profile differs from requested profile");
 need96(g_ui->st.eud95.provider_rate99==provider_rate99,"Actual world provider rate differs from requested rate");
}
static void load96(const std::string& map,int viewpoint=-1,bool solo=false){
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");
 auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");
 int races[8]{},controllers[8]{};local96=-1;humans96.clear();
 for(int p=0;p<8;p++){
  races[p]=side[p]<3?side[p]:1;
  if(owners[p]==6||owners[p]==2){controllers[p]=1;humans96.push_back(p);if(local96<0)local96=p;}
  else if(owners[p]==5||owners[p]==1)controllers[p]=2;
 }
 if(viewpoint<0&&input_owner97(map)!=0)viewpoint=input_owner97(map);
 if(viewpoint>=0){need96(viewpoint<8&&controllers[viewpoint]==1,"Viewpoint is not an authored human slot");local96=viewpoint;}
 need96(local96>=0,"Map has no authored human slot");
 if(solo)for(int p:humans96)if(p!=local96)controllers[p]=0;
 std::array<std::string,8> names98;
 for(int p=0;p<8;++p)names98[p]="Corpus player "+std::to_string(p+1);
 const int host98=solo?local96:humans96.front();
 configured_init(640,480,local96,races,controllers,2,true,false,!solo&&humans96.size()>1,nullptr,false,false,true,nullptr,&names98,host98,timing_profile99,provider_rate99);
 verify_timing99();
 const auto& expectedHost98=names98[host98];
 need96(std::equal(expectedHost98.begin(),expectedHost98.end(),g_ui->rep.host_name98.begin())&&g_ui->rep.host_name98[expectedHost98.size()]==0,"Shared host identity differs from authored host slot");
 need96(g_campaign&&!g_campaign->melee_ai,"Map did not enter its authored scenario");
 need96(g_ui->game_st.eud_enabled95,"Map's EUD program was not recognized");
 std::cout<<"PHASE loaded viewpoint="<<local96<<" humans="<<humans96.size()<<" solo="<<solo<<" units="<<all89()<<"\n";
}
static void tick96(){
 if(!net_active){native_step();return;}
 if(g_ui->st.current_frame%4==0){
  collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;
  batch[local96].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);
 }
 net_step();
}

static xy center105(size_t n) {const auto& a=g_campaign->st.locations.at(n).area;return (a.from+a.to)/2;}
static void print105(xy p){std::cout<<'['<<p.x<<','<<p.y<<']';}
static xy branch105(int index) {
 auto& c=*g_campaign;const auto t=c.game_st.triggers.at(index);state_functions::execute_trigger_struct ets;running_trigger rt{};
 std::cout<<"BRANCH {\"triggerIndex\":"<<index<<",\"origin\":";print105(find89(UnitTypes::Terran_Civilian,0)->position);
 for(size_t n=0;n<t.actions.size();++n){const auto&a=t.actions[n];if(!a.type)break;
  need96(c.execute_trigger_action(ets,0,rt,rt.actions[n],a),"Original action unexpectedly waited");
  if(a.type==44){int count=0;std::cout<<",\"spatialOrder\":[";for(auto*u:c.find_units(c.st.locations[6].area))if(c.unit_is(u,UnitTypes::Zerg_Devourer)&&!c.unit_dying(u)){if(count++)std::cout<<',';print105(u->position);}std::cout<<']';need96(count==9,"Original mobile grid did not create nine Devourers");}
  if(a.type==48){int given=0;for(auto*u:ptr(c.st.player_units[11]))if(c.unit_is(u,UnitTypes::Zerg_Devourer)&&!c.unit_dying(u))++given;need96(given==a.num_n,"Give Units count changed");std::cout<<",\"given\":"<<given;}
  if(a.type==38&&a.group2_n==1){std::cout<<",\"selectedTarget\":";print105(center105(0));}
 }
 std::cout<<"}\n";need96(count89(UnitTypes::Zerg_Devourer,7)==0&&count89(UnitTypes::Zerg_Devourer,11)==0,"Grid cleanup left Devourers alive");return center105(0);
}

static int clean105(const std::string& map,bool solo){
 load96(map,-1,solo);const std::array<char,4> keys=solo?std::array<char,4>{{'D','W','A','S'}}:std::array<char,4>{{'A','W','D','S'}};
 std::array<bool,4> moved{},targeted{},held{},released{};std::array<xy,4> starts{},finishes{},targets{};uint32_t civilianId=0;
 for(int f=0;f<920;++f){auto*u=find89(UnitTypes::Terran_Civilian,0);need96(u!=nullptr,"Clean input lost civilian");
  if(!civilianId)civilianId=g_ui->get_unit_id(u).raw_value;need96(g_ui->get_unit_id(u).raw_value==civilianId,"Clean input replaced civilian");
  for(int n=0;n<4;++n){const int press=120+n*200,release=press+32;if(f==press){starts[n]=u->position;g_ui->cmds.eud_key95(keys[n],true);}if(f==release)g_ui->cmds.eud_key95(keys[n],false);}
  tick96();u=find89(UnitTypes::Terran_Civilian,0);
  for(int n=0;n<4;++n){const int press=120+n*200,release=press+32;
   if(f>=press&&f<release){held[n]|=bool(g_ui->st.eud_keys95[0][unsigned(keys[n])]);const auto d=u->order_target.pos-starts[n],m=u->position-starts[n];const bool x=keys[n]=='A'||keys[n]=='D';const int sign=keys[n]=='A'||keys[n]=='W'?-1:1;
    const bool directed=u->order_type->id==Orders::Move&&(x?d.x:d.y)*sign>0&&std::abs(x?d.y:d.x)<=8;if(directed){targeted[n]=true;targets[n]=u->order_target.pos;}
    if(directed&&(x?m.x:m.y)*sign>0)moved[n]=true;
   }
   if(f>=release&&f<release+8)released[n]|=!g_ui->st.eud_keys95[0][unsigned(keys[n])];if(f==release+8)finishes[n]=u->position;
  }
 }
 bool passed=true;std::cout<<"RESULT {\"diagnosticPassed\":true,\"scenario\":"<<json89(solo?"solo-original-DWAS":"multiplayer-unobstructed-AWDS")<<",\"timingProfile\":"<<timing_profile99<<",\"engineVersion\":"<<native_replay::ENGINE<<",\"allFourDirections\":";
 for(int n=0;n<4;++n)passed=passed&&moved[n]&&targeted[n]&&held[n]&&released[n];std::cout<<(passed?"true":"false")<<",\"keyEvents\":8,\"phases\":[";
 for(int n=0;n<4;++n){if(n)std::cout<<',';std::cout<<"{\"key\":\""<<keys[n]<<"\",\"start\":";print105(starts[n]);std::cout<<",\"finish\":";print105(finishes[n]);std::cout<<",\"authoredTarget\":";print105(targets[n]);std::cout<<",\"targetObserved\":"<<(targeted[n]?"true":"false")<<",\"moved\":"<<(moved[n]?"true":"false")<<",\"heldObserved\":"<<(held[n]?"true":"false")<<",\"releaseObserved\":"<<(released[n]?"true":"false")<<'}';}
 std::cout<<"],\"checks\":"<<checks96<<"}\n";close_game();return passed?0:1;
}

// An ordinary upward order is separately observed as accepted and then reset
// by the original Always Order trigger. It never substitutes for authored W.
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;need96(argc>=3&&argc<=5,"Usage DATA ORIGINAL_MAP [TIMING] [retained|solo|loop]");
 need96(native_replay::ENGINE==106,"Keys trace requires engine106 sources");core89(argv[1]);
 if(argc>3)timing_profile99=unsigned(std::stoi(argv[3]));need96(timing_profile99==1||timing_profile99==2,"Unknown timing profile");
 const std::string mode=argc>4?argv[4]:"retained";
 if(mode=="solo"||mode=="loop")return clean105(argv[2],mode=="solo");need96(mode=="retained","Unknown trace mode");
 // Keep every map-authored unit and action; queries below never mutate the VM.
 load96(argv[2]);
 const auto& reset=g_campaign->game_st.triggers.at(5);
 need96(reset.enabled[0]&&reset.conditions[0].type==22&&reset.conditions[1].type==0,"Original P1 Always condition changed");
 const auto& resetOrder=reset.actions[0];
 need96(resetOrder.type==46&&resetOrder.location==64&&resetOrder.group_n==13&&resetOrder.group2_n==1&&resetOrder.extra_n==15&&resetOrder.num_n==0&&reset.actions[1].type==3,"Original preserved civilian Move reset changed");
 std::cout<<"ORIGINAL_RESET {\"triggerIndex\":5,\"always\":true,\"currentPlayer\":true,\"unitType\":15,\"sourceLocation\":64,\"targetLocation\":1,\"preserved\":true}\n";
 std::cout<<"INITIAL frame="<<g_ui->st.current_frame<<'\n';
 std::vector<uint64_t> hashes;unsigned initialFrame=g_ui->st.current_frame;
 auto tick=[&](){tick96();hashes.push_back(sync89());};
 bool rightMoved=false,upMoved=false,pathShortened=false,fixCollision=false,wHeld=false,wReleased=false;
 unsigned shortenedFrame=0,reachedFrame=0,wTargetFrame=0;
 xy start{},upStart{};uint32_t civilianId=0;
 for(int f=0;f<360;++f){
  auto*u=find89(UnitTypes::Terran_Civilian,0);need96(u,"Civilian lost");
  if(!civilianId)civilianId=g_ui->get_unit_id(u).raw_value;
  need96(g_ui->get_unit_id(u).raw_value==civilianId,"Original civilian was replaced");
  if(f==120){start=u->position;g_ui->cmds.eud_key95('D',true);}
  if(f==152)g_ui->cmds.eud_key95('D',false);
  if(f==320){upStart=u->position;need96(upStart==xy(239,320),"Retained obstruction changed before W");g_ui->cmds.eud_key95('W',true);}
  if(f==352)g_ui->cmds.eud_key95('W',false);
  tick();u=find89(UnitTypes::Terran_Civilian,0);need96(u,"Civilian lost after simulation");
  if(f>=120&&f<152&&u->position.x>start.x)rightMoved=true;
  if(f>=320&&f<352){wHeld|=bool(g_ui->st.eud_keys95[0]['W']);upMoved|=u->position.y<upStart.y;
   if(!wTargetFrame&&u->order_target.pos==upStart)wTargetFrame=g_ui->st.current_frame;
  }
  if(f>=352)wReleased|=!g_ui->st.eud_keys95[0]['W'];
  if(f>=120)fixCollision|=u->movement_state==movement_states::UM_FixCollision;
  if(!pathShortened&&u->move_target.pos==xy(239,320)&&u->order_target.pos==xy(272,320)){
   pathShortened=true;shortenedFrame=g_ui->st.current_frame;
   need96(u->position==xy(224,320),"Target shortening no longer precedes movement toward blocker");
   std::cout<<"PATH_SHORTENED {\"frame\":"<<shortenedFrame<<",\"position\":[224,320],\"orderTarget\":[272,320],\"moveTarget\":[239,320]}\n";
  }
  if(!reachedFrame&&u->position==xy(239,320))reachedFrame=g_ui->st.current_frame;
  if(f==319){
   const auto snapshot=world_bytes89();state_functions::pathfinder pf{};pf.u=u;pf.source=u->position;pf.destination=xy(272,320);
   need96(g_ui->pathfinder_find(pf),"Original obstructed target has no native path result");
   need96(pf.target_unit&&pf.target_unit->owner==1&&pf.target_unit->position==xy(256,320),"Path selected another blocker");
   std::cout<<"BOUNDARY_ACTUAL "<<pf.target_unit_bb.from.x<<','<<pf.target_unit_bb.from.y<<','<<pf.target_unit_bb.to.x<<','<<pf.target_unit_bb.to.y<<" dims="<<u->unit_type->dimensions.from.x<<','<<u->unit_type->dimensions.from.y<<','<<u->unit_type->dimensions.to.x<<','<<u->unit_type->dimensions.to.y<<'\n';
   need96(pf.target_unit_bb.from==xy(239,300)&&pf.target_unit_bb.to==xy(273,340),"Path target expansion changed");
   need96(pf.destination==xy(239,320)&&pf.destination_reached&&!pf.is_stuck,"Expanded-edge source is no longer a completed path");
   need96(pf.short_path.size()==1&&pf.short_path.front()==u->position,"Expanded-edge path differs");
   std::cout<<"PATH_BOUNDARY {\"frame\":"<<g_ui->st.current_frame<<",\"blockerIndex\":"<<pf.target_unit->index<<",\"blockerOwner\":"<<pf.target_unit->owner<<",\"blockerPosition\":[256,320],\"expandedBounds\":[239,300,273,340],\"completedDestination\":[239,320]}\n";
   state_functions::execute_movement_struct ems{};unsigned n=0;
   for(auto delta:{xy{0,0},xy{1,0},xy{0,-1},xy{-1,0},xy{0,1}}){ems.position=u->position+delta;auto* blocker=g_ui->check_unit_movement_unit_collision(u,ems);
    need96(n==1?blocker==pf.target_unit:blocker==nullptr,"Directional movement collision query differs");++n;
    std::cout<<"COLLISION {\"delta\":["<<delta.x<<','<<delta.y<<"],\"blocker\":"<<(blocker?int(blocker->index):-1)<<"}\n";
   }
   state_functions::pathfinder up{};up.u=u;up.source=u->position;up.destination=xy(239,272);
   need96(g_ui->pathfinder_find(up)&&up.destination_reached&&!up.is_stuck&&!up.target_unit,"Upward path query unexpectedly blocked");
   need96(up.destination==xy(239,272)&&!up.short_path.empty()&&up.short_path.back()==xy(239,272),"Upward path query did not retain requested endpoint");
   std::cout<<"UP_PATH {\"source\":[239,320],\"destination\":[239,272],\"reached\":true,\"blocked\":false}\n";
   compare_world89(snapshot,"Read-only path/collision query changed serialized world");
  }
 }
 need96(rightMoved&&!upMoved&&wHeld&&wReleased&&wTargetFrame,"Original D/W branch no longer reproduces failure");
 need96(pathShortened&&reachedFrame&&!fixCollision,"Path-shortening observation changed");
 need96(!g_ui->st.eud_keys95[0]['D']&&!g_ui->st.eud_keys95[0]['W'],"Recorded key releases missing");
 while(g_ui->st.current_frame%4)tick();
 auto*u=find89(UnitTypes::Terran_Civilian,0);need96(u&&u->position==xy(239,320),"Obstructed position changed before ordinary control");
 const unsigned saveFrame=g_ui->st.current_frame;auto saved=net_save();const auto atSave=world_bytes89();
 const xy ordinaryTarget{239,272};
 auto issueUp=[&](){auto*v=find89(UnitTypes::Terran_Civilian,0);need96(v&&g_ui->get_unit_id(v).raw_value==civilianId,"Ordinary control lost civilian");uint32_t id=g_ui->get_unit_id(v).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,ordinaryTarget,0,false);};
 issueUp();bool ordinaryMoved=false,ordinaryAccepted=false,ordinaryOverridden=false;unsigned ordinaryAcceptedFrame=0,ordinaryOverrideFrame=0;
 for(int i=0;i<96;++i){tick();auto*v=find89(UnitTypes::Terran_Civilian,0);need96(v,"Ordinary control lost unit");
  if(i<16||i%8==0)std::cout<<"ORDINARY frame="<<g_ui->st.current_frame<<" p="<<v->position.x<<','<<v->position.y<<" order="<<int(v->order_type->id)<<" target="<<v->order_target.pos.x<<','<<v->order_target.pos.y<<" move="<<v->move_target.pos.x<<','<<v->move_target.pos.y<<" state="<<v->movement_state<<" flags="<<v->status_flags<<'\n';
  ordinaryMoved|=v->position.y<320;
  if(v->order_target.pos==ordinaryTarget){ordinaryAccepted=true;if(!ordinaryAcceptedFrame)ordinaryAcceptedFrame=g_ui->st.current_frame;}
  if(ordinaryAccepted&&v->order_target.pos==xy(239,320)){ordinaryOverridden=true;if(!ordinaryOverrideFrame)ordinaryOverrideFrame=g_ui->st.current_frame;}

 }
 need96(ordinaryAccepted&&ordinaryOverridden&&!ordinaryMoved,"Ordinary upward command no longer reproduces original Always Order override");
 const unsigned finalFrame=g_ui->st.current_frame;const auto exact=world_bytes89(),replay=native_replay::save();
 need96(!replay.empty(),"Diagnostic ordinary command failed to record replay");
 net_restore(saved);compare_world89(atSave,"Original obstructed save roundtrip differs");issueUp();
 unsigned saveFrames=0,replayFrames=0;
 while(g_ui->st.current_frame<finalFrame){tick96();++saveFrames;need96(sync89()==hashes.at(g_ui->st.current_frame-initialFrame-1),"Ordinary upward save continuation hash differs");}
 compare_world89(exact,"Ordinary upward save continuation world differs");
 native_replay::open(replay.data(),replay.size());
 while(g_ui->st.current_frame<finalFrame){native_step();++replayFrames;
  if(g_ui->st.current_frame>initialFrame)need96(sync89()==hashes.at(g_ui->st.current_frame-initialFrame-1),"Original input/ordinary-control replay hash differs");
 }
 compare_world89(exact,"Original input/ordinary-control replay final world differs");
 std::cout<<"RESULT {\"diagnosticPassed\":true,\"mapCompatibilityPassed\":false,\"timingProfile\":"<<timing_profile99<<",\"engineVersion\":"<<native_replay::ENGINE
 <<",\"rightMoved\":true,\"authoredUpMoved\":false,\"authoredWObserved\":true,\"authoredWSelectedCenter\":true,\"pathShortenedFrame\":"<<shortenedFrame<<",\"obstructedPositionReachedFrame\":"<<reachedFrame<<",\"wSelectedCenterFrame\":"<<wTargetFrame
 <<",\"fixCollisionObserved\":false,\"upwardPathExists\":true,\"ordinaryUpMoved\":false,\"ordinaryUpAccepted\":true,\"ordinaryUpOverridden\":true,\"ordinaryUpAcceptedFrame\":"<<ordinaryAcceptedFrame<<",\"ordinaryUpOverriddenFrame\":"<<ordinaryOverrideFrame<<",\"ordinaryUpTarget\":[239,272],\"saveFrame\":"<<saveFrame<<",\"saveFrames\":"<<saveFrames<<",\"replayFrames\":"<<replayFrames<<",\"checks\":"<<checks96<<"}\n";
 close_game();return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
