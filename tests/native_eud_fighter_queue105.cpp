#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN
static void open105(const std::string& map,unsigned timing){
 close_game();open_archive(3,map);int races[8]={2,2,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
 check96(g_campaign&&g_ui->game_st.eud_enabled95,"Fighter scene failed EUD admission");
}
static void run105(const std::string& map,UnitTypes parentType,UnitTypes fighterType,unsigned timing){
 open105(map,timing);auto* parent=find89(parentType,0);check96(parent&&parent->index==0,"Initial producer index changed");
 auto supply=g_ui->st.supply_used[0];const int cost=g_ui->get_unit_type(fighterType)->mineral_cost;
 std::vector<uint64_t> hashes;std::vector<uint8_t> save,world;unsigned cleared=0;
 for(unsigned frame=0;frame<200;++frame){
  if(frame==4){uint32_t id=g_ui->get_unit_id(parent).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.train_fighter();}
  tick96();hashes.push_back(sync89());
  if(g_campaign->deaths[0][127]){++cleared;check96(parent->build_queue.empty(),"Authored active queue clear lost");}
  if(frame==35){
   check96(parent->secondary_order_state==2&&parent->current_build_unit&&g_ui->unit_is(parent->current_build_unit,fighterType)&&parent->build_queue.empty(),"State2 hidden build was not retained after authored clear");
   check96(g_ui->st.current_minerals[0]==1000-cost&&g_ui->st.supply_used[0]==supply,"Raw queue clear refunded resources or changed supply");
   save=net_save();world=world_bytes89();
  }
 }
 check96(cleared>100,"Authored state2 queue clear did not execute");
 auto count=[&](){return g_ui->unit_is_carrier(parent)?parent->carrier.inside_count:parent->reaver.inside_count;};
 check96(count()==1&&parent->current_build_unit==nullptr&&parent->build_queue.empty(),"Cleared-queue fighter did not finish into hangar");
 check96(g_ui->st.current_minerals[0]==1000-cost&&g_ui->st.supply_used[0]==supply,"Fighter completion changed cost or supply");
 unsigned fighters=0;for(auto* u:ptr(g_ui->st.player_units[0]))if(g_ui->unit_is(u,fighterType)){++fighters;check96(u->fighter.parent==parent&&!u->fighter.is_outside&&g_ui->u_completed(u),"Completed fighter ownership/hangar state differs");}check96(fighters==1,"Queue clear duplicated/lost fighter");
 const auto final=world_bytes89(),replay=native_replay::save();net_restore(save);parent=find89(parentType,0);compare_world89(world,"State2 queue-clear snapshot changed");
 for(unsigned frame=36;frame<200;++frame){tick96();check96(sync89()==hashes[frame],"State2 queue-clear saved continuation diverged");}compare_world89(final,"Completed fighter save result differs");
 for(int viewer:{-1,0}){open105(map,timing);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);for(unsigned frame=0;frame<200;++frame){native_step();check96(sync89()==hashes[frame],"Authored queue-clear replay diverged");}}
}
int main(int argc,char** argv){try{std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-fighter-queue105 CORE FIXTURES");core89(argv[1]);
 for(unsigned timing:{1u,2u}){run105(std::string(argv[2])+"/eud-fighter-queue105-interceptor.scx",UnitTypes::Protoss_Carrier,UnitTypes::Protoss_Interceptor,timing);run105(std::string(argv[2])+"/eud-fighter-queue105-scarab.scx",UnitTypes::Protoss_Reaver,UnitTypes::Protoss_Scarab,timing);}
 close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"engineVersion\":"<<native_replay::ENGINE<<",\"interceptorAndScarab\":true,\"rawClearNoRefund\":true,\"state2BuildCompletes\":true,\"savedContinuationFrames\":656,\"replayFrames\":1600}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL after "<<checks96<<" checks: "<<e.what()<<'\n';return 1;}}
