#define main retained_integration97_main
#include "native_ums_integration89.cpp"
#undef main
#include <functional>
static unsigned checks97=0;
static void check97(bool value,const char* why){++checks97;need89(value,why);}
static void load97(const std::string& map){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,false,nullptr,false,false,true);
 for(int i=0;i<8;++i)native_step();check97(g_campaign&&g_campaign->towns[1].active,"Original AI97 script did not start its town");
 check97(g_campaign->ai_error.empty(),"Original AI97 script failed");g_campaign->towns[1].supply=false;
}
static unit_t* add97(UnitTypes type,int owner,xy pos){auto* u=g_campaign->trigger_create_unit(g_ui->get_unit_type(type),pos,owner);if(!u)std::cerr<<"Placement failed type="<<int(type)<<" at="<<pos.x<<","<<pos.y<<"\n";check97(u,"Cannot place defense fixture unit");return u;}
static std::vector<uint8_t> defence_world97(){auto b=world_bytes89();native_save::Codec c(false,b,g_ui->st);c.fields(g_campaign->defence_scripted97,g_campaign->defence_regions97);return b;}
static void reject97(const std::function<void()>& fn,const char* why){bool rejected=false;try{fn();}catch(const std::runtime_error&){rejected=true;}check97(rejected,why);}
static void arm97(unit_t* victim,unit_t* source){auto& a=*g_campaign;a.on_scenario_attack(victim,source);a.ai_clock+=48;a.ai_defend(1);}
static void logic97(const std::string& map){
 load97(map);auto& a=*g_campaign;check97(a.defence_scripted97[1],"Composition script did not enable regional defense");
 for(int type=0;type<228;++type)check97(a.towns[1].defence[type]==a.towns[1].defence_floor96[type],"Composition became unconditional production target");
 a.ai_manage(1);check97(!find89(UnitTypes::Terran_Marine,1)&&a.towns[1].trained==0,"Idle defenseuse/build trained units without a threat");
 a.ai_defence_clear96(1,0);a.ai_defence_add96(1,4,1,0);a.ai_defence_add96(1,0,2,2);
 auto* victim=find89(UnitTypes::Terran_Supply_Depot,1);auto* enemy=add97(UnitTypes::Zerg_Zergling,0,{1480,1024});
 auto* marine=add97(UnitTypes::Terran_Marine,1,{1160,1400});add97(UnitTypes::Terran_Marine,1,{1100,1400});auto* unlisted=add97(UnitTypes::Terran_Firebat,1,{1190,1400});
 const auto marine_id=a.get_unit_id(marine);arm97(victim,enemy);
 check97(a.defence_regions97[1].size()==1,"Attack did not create its native region incident");
 auto& region=a.defence_regions97[1].front();
 check97(std::find(region.defenders.begin(),region.defenders.end(),marine_id)!=region.defenders.end(),"Authored defenseuse did not recruit existing Marine");
 check97(region.defenders.size()==2,"Use batch did not repeat to cover measured enemy strength");
 check97(marine->order_type->id==Orders::AttackMove,"Defender did not receive a real attack order");
 check97(unlisted->order_type->id!=Orders::AttackMove,"Defense recruited an unlisted unit");
 check97(region.training.empty()&&region.requests.empty(),"Build ran before sufficient existing use defenders");
 check97(a.ai_count(1,0,true,true)==0&&a.ai_count(1,0,true,false)==2,"Wave readiness counted reserved defenders as available");
 a.ai_attack(1,true);check97(!a.ai_attacking(a.towns[1],marine),"Attack wave stole a reserved defender");
 auto saved=save_game();const auto before=defence_world97();const auto h=sync89();
 a.defence_regions97[1].front().wake+=1;check97(sync89()!=h,"Region wake missing from network hash");restore_game(saved);check97(defence_world97()==before&&sync89()==h,"Regional defense did not restore exactly");
 a.ai_validate_defence97();a.defence_regions97[1].push_back(a.defence_regions97[1].front());reject97([&]{a.ai_validate_defence97();},"Duplicate region accepted");restore_game(saved);
 a.defence_regions97[1].front().defenders.push_back(marine_id);reject97([&]{a.ai_validate_defence97();},"Duplicate defender accepted");restore_game(saved);
 a.defence_scripted97[1]=false;reject97([&]{a.ai_validate_defence97();},"Scripted composition flag mismatch accepted");restore_game(saved);
 a.st.alliances[1][0]=1;a.ai_clock+=256;a.ai_defend(1);check97(a.defence_regions97[1].empty(),"Ceasefire retained a regional reservation");
 std::cout<<"PASS defenseuse before build, idle behavior, authored recruitment, reservations, save/hash validation, ceasefire\n";
}
static void categories97(const std::string& map){
 load97(map);auto& a=*g_campaign;auto* victim=find89(UnitTypes::Terran_Supply_Depot,1);
 auto* enemy=add97(UnitTypes::Zerg_Guardian,0,{1500,1024});
 a.ai_defence_clear96(1,0);a.ai_defence_add96(1,0,1,2);a.ai_defence_add96(1,1,1,0);
 a.st.current_minerals[1]=a.st.current_gas[1]=0;arm97(victim,enemy);
 auto& region=a.defence_regions97[1].front();check97(region.requests.size()==1&&region.requests[0].type==0&&region.requests[0].category==1,"Air threat selected ground-only defense composition");
 check97(a.ai_defence_category97(victim,enemy,true)==1,"Walkable air threat category incorrect");
 auto* path=const_cast<regions_t::region*>(a.get_region_at(enemy->position));const auto old=path->flags;
 // A narrow synthetic mutation isolates the retail unwalkable-region branch.
 path->flags=0x1ffd;check97(a.ai_defence_category97(victim,enemy,false)==2&&a.ai_defence_category97(victim,enemy,true)==3,"Unwalkable GA/AA categories incorrectly depend on victim flight");path->flags=old;
 a.ai_defence_clear96(1,1);check97(region.requests.empty(),"Clear left unsubmitted requests from cleared category");
 std::cout<<"PASS threat air/ground and native pathable/unpathable categories; clear queued batch\n";
}
static void production97(const std::string& map){
 load97(map);auto& a=*g_campaign;auto* victim=find89(UnitTypes::Terran_Supply_Depot,1);auto* enemy=add97(UnitTypes::Zerg_Ultralisk,0,{1500,1024});
 a.ai_defence_clear96(1,0);a.ai_defence_add96(1,0,1,0);a.ai_defence_add96(1,0,2,2);
 a.st.current_minerals[1]=a.st.current_gas[1]=0;arm97(victim,enemy);
 auto& region=a.defence_regions97[1].front();check97(region.requests.size()==3,"Build composition did not retain complete authored batch");
 check97(region.requests[0].type==0&&region.requests[1].type==2&&region.requests[2].type==2,"Build batch lost authored order and weights");
 auto save=save_game();a.st.current_minerals[1]=5000;a.st.current_gas[1]=5000;a.ai_clock+=48;a.ai_defend(1);
 check97(region.training.size()==2&&region.requests.size()==1&&region.requests[0].type==2,"Native training did not preserve pending composition across busy producers");
 check97(a.st.current_minerals[1]<5000,"Defenders bypassed actual production cost");
 auto current=save_game();for(int i=0;i<96;++i)native_step();auto expected=defence_world97();auto hash=sync89();restore_game(current);for(int i=0;i<96;++i)native_step();check97(defence_world97()==expected&&sync89()==hash,"Queued defensive production diverged after save");
 check97(!g_campaign->defence_regions97[1].empty()&&!g_campaign->defence_regions97[1].front().defenders.empty(),"Completed native defender was not assigned to its requesting region");
 restore_game(save);g_campaign->melee_ai=true;g_campaign->base_defence_enabled=false;g_campaign->ai_defend(1);check97(g_campaign->defence_regions97[1].empty(),"Disabled defense kept regional work");
 std::cout<<"PASS real production costs, ordered1:2 batch, native completion assignment and saved queued continuation\n";
}
static void lifecycle97(const std::string& map){
 load97(map);auto& a=*g_campaign;auto* victim=find89(UnitTypes::Terran_Supply_Depot,1);auto* enemy=add97(UnitTypes::Zerg_Ultralisk,0,{1500,1024});
 a.ai_defence_clear96(1,0);a.ai_defence_add96(1,0,1,0);arm97(victim,enemy);
 auto& region=a.defence_regions97[1].front();check97(region.training.size()==1,"Cancellation fixture did not start native production");
 auto* producer=a.get_unit(region.training.front().producer);action_functions actions(a.st,a.ai_actions);actions.action_select(1,producer);
 check97(actions.action_cancel_build_queue(1,0),"Native cancellation command failed");a.st.current_minerals[1]=a.st.current_gas[1]=0;
 a.ai_clock+=48;a.ai_defend(1);check97(region.training.empty(),"Cancelled queue kept strength/producer reserved");
 a.st.current_minerals[1]=a.st.current_gas[1]=5000;a.ai_clock+=48;a.ai_defend(1);check97(region.training.size()==1,"Cancelled defender could not be requested again");
 producer=a.get_unit(region.training.front().producer);check97(a.trigger_give_unit_to(producer,0),"Cannot transfer production building");a.ai_clock+=48;a.ai_defend(1);
 check97(region.training.empty(),"Transferred producer kept defense reservation");
 load97(map);auto& raw=*g_campaign;victim=find89(UnitTypes::Terran_Supply_Depot,1);enemy=add97(UnitTypes::Zerg_Ultralisk,0,{1500,1024});
 raw.ai_defence_clear96(1,0);raw.ai_defence_add96(1,0,1,0);const_cast<unit_type_t*>(raw.get_unit_type(UnitTypes::Terran_Marine))->build_time=64;arm97(victim,enemy);
 auto& raw_region=raw.defence_regions97[1].front();check97(!raw_region.training.empty(),"Raw defense capture did not start production");raw_region.wake=raw.ai_clock+1000;
 for(int i=0;i<8&&!raw_region.training.front().unit.raw_value;++i)native_step();
 auto* child=raw.get_unit(raw_region.training.front().unit);producer=raw.get_unit(raw_region.training.front().producer);
 check97(child&&producer&&!raw.u_completed(child),"Raw defense capture requires real incomplete child");
 raw.eud95_write(raw.eud95_unit_pointer(producer)+0x4c,0,0xff);raw.ai_defence_training97(1,raw_region,enemy->position);
 check97(producer->owner==0&&child->owner==1&&raw_region.training.empty(),"EUD-captured producer retained incomplete defense child");
 load97(map);auto& fast=*g_campaign;victim=find89(UnitTypes::Terran_Supply_Depot,1);enemy=add97(UnitTypes::Zerg_Ultralisk,0,{1500,1024});
 fast.ai_defence_clear96(1,0);fast.ai_defence_add96(1,0,1,0);
 // Isolated UMS-like one-frame training override; real native creation and
 // completion still run. This case makes no replay/save claim for the edit.
 const_cast<unit_type_t*>(fast.get_unit_type(UnitTypes::Terran_Marine))->build_time=1;arm97(victim,enemy);
 auto& quick=fast.defence_regions97[1].front();quick.wake=fast.ai_clock+1000;
 for(int i=0;i<12;++i)native_step();check97(quick.training.size()==1&&quick.training.front().unit.raw_value,"Fast completed child was missed between AI ticks");
 auto* marine=fast.get_unit(quick.training.front().unit);check97(marine&&fast.u_completed(marine),"One-frame training did not finish before next AI tick");
 const auto id=fast.get_unit_id(marine);fast.ai_defence_training97(1,quick,enemy->position);
 check97(quick.training.empty()&&std::find(quick.defenders.begin(),quick.defenders.end(),id)!=quick.defenders.end(),"Fast child was not assigned to its exact requesting region");
 check97(fast.trigger_give_unit_to(marine,0),"Cannot transfer defender");fast.ai_defend(1);check97(!fast.ai_defence_reserved97(1,marine),"Transferred defender retained original owner's reservation");
 load97(map);auto& z=*g_campaign;victim=find89(UnitTypes::Terran_Supply_Depot,1);enemy=add97(UnitTypes::Zerg_Ultralisk,0,{1500,1024});
 add97(UnitTypes::Zerg_Hatchery,1,{700,700});add97(UnitTypes::Zerg_Spawning_Pool,1,{550,850});add97(UnitTypes::Zerg_Overlord,1,{650,650});
 for(int i=0;i<96&&!find89(UnitTypes::Zerg_Larva,1);++i)native_step();check97(find89(UnitTypes::Zerg_Larva,1),"Native hatchery did not spawn larva");
 const_cast<unit_type_t*>(z.get_unit_type(UnitTypes::Zerg_Zergling))->build_time=1;z.ai_defence_clear96(1,0);z.ai_defence_add96(1,0,1,37);arm97(victim,enemy);
 auto& egg=z.defence_regions97[1].front();check97(egg.training.size()==1,"Native Zerg defense morph did not start");egg.wake=z.ai_clock+1000;
 for(int i=0;i<240&&count89(UnitTypes::Zerg_Zergling,1)<2;++i)native_step();check97(count89(UnitTypes::Zerg_Zergling,1)==2,"Native egg did not produce both Zerglings");
 z.ai_defence_training97(1,egg,enemy->position);check97(egg.defenders.size()==2,"Second native egg child lost defense reservation");
 for(auto* u:ptr(z.st.player_units[1]))if(z.unit_is(u,UnitTypes::Zerg_Zergling))check97(z.ai_defence_reserved97(1,u),"Native Zergling pair not both reserved");
 std::cout<<"PASS native cancellation, producer/defender transfers, one-frame child creation and two-unit Zerg egg\n";
}
static void fallback97(const std::string& map){
 load97(map);auto& a=*g_campaign;a.defence_lists96[1]={};a.defence_scripted97[1]=false;a.base_defence_enabled=true;
 auto* victim=find89(UnitTypes::Terran_Supply_Depot,1);auto* enemy=add97(UnitTypes::Zerg_Zergling,0,{1450,1024});auto* marine=add97(UnitTypes::Terran_Marine,1,{1180,1400});
 arm97(victim,enemy);check97(marine->order_type->id==Orders::AttackMove&&a.defence_regions97[1].empty(),"Unscripted nearby defense changed");
 a.set_unit_order(marine,a.get_order_type(Orders::Nothing));a.base_defence_enabled=false;a.on_scenario_attack(victim,enemy);a.ai_clock+=48;a.ai_defend(1);
 check97(marine->order_type->id==Orders::Nothing&&!a.defence_alerts[1].until,"Unscripted disabled preference stopped working");
 std::cout<<"PASS retained unscripted nearby-defense behavior and disabled preference\n";
}
static void replay97(const std::string& map){
 load97(map); // Reload below to record from frame zero without test-side edits.
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,false,nullptr,false,false,true);
 std::vector<uint64_t> hashes;std::vector<uint8_t> saved,at_save;bool response=false,trained=false;
 for(int frame=0;frame<720;++frame){native_step();hashes.push_back(sync89());response=response||!g_campaign->defence_regions97[1].empty();trained=trained||g_campaign->towns[1].trained>0;
  if(frame==239){saved=save_game();at_save=defence_world97();}}
 check97(response&&trained,"Original combat fixture did not trigger real defensive recruitment/production");check97(g_campaign->ai_error.empty(),"Combat AI script error");
 const auto expected=defence_world97(),recording=native_replay::save();restore_game(saved);check97(defence_world97()==at_save,"Combat checkpoint differs");
 while(g_ui->st.current_frame<720)native_step();check97(defence_world97()==expected,"Combat save continuation differs");
 native_replay::open(recording.data(),recording.size());for(int frame=0;frame<720;++frame){native_step();check97(sync89()==hashes[frame],"Regional defense replay hash differs");}
 check97(defence_world97()==expected,"Regional defense replay world differs");std::cout<<"PASS original combat720 frames real damage/defense, saved continuation and exact replay\n";
}
#include "native_ai_groundmap97.h"
#include "native_ai_panic97.h"
#include "native_ai_resources97.h"
int main(int argc,char** argv){try{std::cout.setf(std::ios::unitbuf);check97(argc==3,"Usage native-ai-defence97 CORE FIXTURES");core89(argv[1]);const std::string root=argv[2];groundmap97(root+"/ai97-logic.scx");ai_branches97(root+"/ai97-logic.scx");panic97(root+"/ai97-logic.scx");guards97(root+"/ai97-logic.scx");logic97(root+"/ai97-logic.scx");categories97(root+"/ai97-logic.scx");production97(root+"/ai97-logic.scx");lifecycle97(root+"/ai97-logic.scx");fallback97(root+"/ai97-logic.scx");replay97(root+"/ai97-combat.scx");close_game();std::cout<<"RESULT {\"checks\":"<<checks97<<",\"replayFrames\":720,\"groundmapJump\":true,\"nativeProduction\":true,\"saveContinuation\":true}\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
