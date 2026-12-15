// Real finite resource depletion with stock Original scripts and paid production.
#define main retained159_main
#include "native_ums_integration89.cpp"
#undef main
#include <map>
#include <set>
#ifndef AI160_BASELINE
#include "native_retained160.h"
#include "native_ai_depletion_cases160.h"
#endif

static void depletion160(int race,bool expansion,int frames,bool attrition=true,bool raids=true){
 close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
 int races[8]={1,race},slots[8]={1,2};configured_init(640,480,0,races,slots,3,expansion,false,false);
 auto& a=*g_campaign;g_ui->competitive=false;
 // Keep a valid target alive; loss of outgoing armies creates ordinary paid
 // replacement demand, without injecting resources or advancing AI scripts.
 for(auto* u:ptr(a.st.player_units[0]))a.u_set_status_flag(u,unit_t::status_flag_invincible);
 xy home=a.game_st.start_locations[1];int depleted=-1,attacksBefore=0,incomeBefore=0,trainedBefore=0,idlePeak=0,deliveries=0,lost=0;
 uint64_t opening=0;std::set<uint32_t> original,reused;std::map<uint32_t,int> carried;std::set<uint32_t> combatBefore,departedNew;int mineralsBefore=0,lostBefore=0,gasBefore=0;
 auto trained=[&](){int n=a.towns[1].trained;for(auto& t:a.extra_towns[1])n+=t.trained;return n;};
 for(int f=0;f<frames;f++){
  int income=a.st.total_minerals_gathered[1];native_step();if(f==7999)opening=sync89();
  if(attrition&&f%240==0){a_vector<unit_t*> dead;for(auto* u:ptr(a.st.player_units[1]))if(!a.unit_dying(u)&&!a.ut_building(u)&&!a.ut_worker(u)&&!a.ut_turret(u)
    &&(u->unit_type->ground_weapon||u->unit_type->air_weapon||a.unit_is(u,UnitTypes::Zerg_Lurker))&&a.xy_length(u->position-home)>600)dead.push_back(u);
   for(auto* u:dead){if(depleted>=0&&!combatBefore.count(a.get_unit_id(u).raw_value))departedNew.insert(a.get_unit_id(u).raw_value);a.kill_unit(u);++lost;}
   if(raids&&f%2400==0&&a.towns[1].attacks>0){int n=0;for(auto* u:ptr(a.st.player_units[1]))if(!a.unit_dying(u)&&!a.ut_building(u)&&!a.ut_worker(u)&&!a.ut_turret(u)
     &&(u->unit_type->ground_weapon||u->unit_type->air_weapon)&&a.xy_length(u->position-home)<=600){a.kill_unit(u);++lost;if(++n==3)break;}}}
  int minerals=0;for(auto* u:ptr(a.st.player_units[11]))if(a.unit_is_mineral_field(u)&&!a.unit_dying(u)&&a.xy_length(u->position-home)<640)minerals+=u->building.resource.resource_count;
  if(depleted<0&&minerals==0){depleted=f;attacksBefore=a.towns[1].attacks;incomeBefore=a.st.total_minerals_gathered[1];trainedBefore=trained();mineralsBefore=a.st.current_minerals[1];lostBefore=lost;gasBefore=a.st.total_gas_gathered[1];
   for(auto* u:ptr(a.st.player_units[1]))if(!a.unit_dying(u)){
    if(!a.ut_worker(u)&&!a.ut_building(u)&&!a.ut_turret(u))combatBefore.insert(a.get_unit_id(u).raw_value);
    auto order=u->order_type->id;
    if(a.ut_worker(u)&&!a.ai_busy_worker(u)&&a.ai_unit_town(1,u)==0&&!(u->carrying_flags&1)
      &&!(order>=Orders::MoveToGas&&order<=Orders::ReturnGas)
      &&(a.ai_idle(u)||(order>=Orders::MoveToMinerals&&order<=Orders::ReturnMinerals)))original.insert(a.get_unit_id(u).raw_value);
   }
   std::cout<<"DEPLETED frame="<<f<<" workers="<<original.size()<<" depots="<<a.ai_depots(1).size()<<" attacks="<<attacksBefore<<"\n";}
  if(depleted>=0){int idle=0;for(auto* u:ptr(a.st.player_units[1])){
    uint32_t id=a.get_unit_id(u).raw_value;if(!original.count(id)||a.unit_dying(u)||!a.ut_worker(u)||!a.u_completed(u))continue;
    auto* r=u->worker.gather_target;if(r&&a.unit_is_mineral_field(r)&&r->building.resource.resource_count>0&&a.xy_length(r->position-home)>=640){
     bool near=false;for(auto* base:a.ai_depots(1))if(a.xy_length(base->position-r->position)<640)near=true;
     if(near)reused.insert(id);}
    if(reused.count(id)&&carried[id]>0&&u->worker.resources_carried==0&&a.st.total_minerals_gathered[1]>income)++deliveries;
    carried[id]=(u->carrying_flags&2)?u->worker.resources_carried:0;
    if(a.ai_idle(u)&&a.xy_length(u->position-home)<640)++idle;
   }idlePeak=std::max(idlePeak,idle);}
  if(f%10000==9999)std::cout<<"OBS frame="<<f+1<<" homeMinerals="<<minerals<<" attacks="<<a.towns[1].attacks<<" income="<<a.st.total_minerals_gathered[1]<<" depots="<<a.ai_depots(1).size()<<" reused="<<reused.size()<<" returns="<<deliveries<<" trained="<<trained()<<"\n";
 }
 std::cout<<"RESULT {\"race\":"<<race<<",\"expansion\":"<<expansion<<",\"frames\":"<<frames<<",\"attrition\":"<<attrition<<",\"raids\":"<<raids<<",\"depleted\":"<<depleted<<",\"workers\":"<<original.size()<<",\"reused\":"<<reused.size()<<",\"deliveries\":"<<deliveries<<",\"idlePeak\":"<<idlePeak<<",\"depots\":"<<a.ai_depots(1).size()<<",\"attacksAfter\":"<<a.towns[1].attacks-attacksBefore<<",\"incomeAfter\":"<<a.st.total_minerals_gathered[1]-incomeBefore<<",\"gasEarnedAfter\":"<<a.st.total_gas_gathered[1]-gasBefore<<",\"trainingOrdersAfter\":"<<trained()-trainedBefore<<",\"departedNew\":"<<departedNew.size()<<",\"lostAfter\":"<<lost-lostBefore<<",\"spentAfter\":"<<a.st.total_minerals_gathered[1]-incomeBefore-(a.st.current_minerals[1]-mineralsBefore)<<",\"lost\":"<<lost<<",\"openingHash\":\""<<opening<<"\"}\n";
 for(auto& t:a.threads)if(t.owner==1&&!t.done){std::cout<<"THREAD file="<<t.file<<" town="<<t.town_index<<" pc="<<t.pc<<" wake="<<t.wake<<" bytes=";for(int i=0;i<12&&size_t(t.pc+i)<a.scripts[t.file].size();i++)std::cout<<int(a.scripts[t.file][t.pc+i])<<",";std::cout<<"\n";}
 std::cout<<"ECON minerals="<<a.st.current_minerals[1]<<" gas="<<a.st.current_gas[1]<<" supply="<<a.st.supply_used[1][race].raw_value<<"/"<<a.st.supply_available[1][race].raw_value<<" wanted="<<a.request_policies112[1].wanted_unit<<" phase="<<a.region_policy112s[1].attack_phase<<" attackers="<<a.towns[1].attackers.size()<<" assaults="<<a.assaults158[1].size()<<"\n";
 for(auto* u:ptr(a.st.player_units[1]))if(!a.unit_dying(u)) {
  if(a.unit_is_refinery(u))std::cout<<"GAS id="<<a.get_unit_id(u).raw_value<<" pos="<<u->position.x<<","<<u->position.y<<" remaining="<<u->building.resource.resource_count<<" complete="<<a.u_completed(u)<<" town="<<a.ai_unit_town(1,u)<<"\n";
  if(a.ut_worker(u)){auto* old=u->worker.gather_target;auto* resource=u->worker.target_resource_unit;auto* target=u->order_target.unit;
   if((old&&a.unit_is_refinery(old))||(resource&&a.unit_is_refinery(resource))||(target&&a.unit_is_refinery(target))||(!u->build_queue.empty()&&a.unit_is_refinery(u->build_queue.front())))std::cout<<"GASWORKER id="<<a.get_unit_id(u).raw_value<<" pos="<<u->position.x<<","<<u->position.y<<" town="<<a.ai_unit_town(1,u)<<" order="<<int(u->order_type->id)<<" state="<<u->order_state<<" cargo="<<u->worker.resources_carried<<" busy="<<a.ai_busy_worker(u)<<" hidden="<<a.us_hidden(u)<<" old="<<(old?a.get_unit_id(old).raw_value:0)<<" resource="<<(resource?a.get_unit_id(resource).raw_value:0)<<" target="<<(target?a.get_unit_id(target).raw_value:0)<<" queue="<<(u->build_queue.empty()?-1:int(u->build_queue.front()->id))<<"\n";
  }
 }
 for(int type=0;type<228;type++)if(a.st.unit_counts[1][UnitTypes(type)]||a.towns[1].wave[type])std::cout<<"COUNT type="<<type<<" actual="<<a.ai_owned_count112(1,type)<<" complete="<<a.ai_owned_count112(1,type,true)<<" wave="<<a.towns[1].wave[type]<<" limit="<<a.towns[1].limits[type]<<" allowed="<<a.game_st.unit_type_allowed[1][UnitTypes(type)]<<"\n";
 for(auto* u:ptr(a.st.player_units[1]))if(a.ut_building(u)&&!a.unit_dying(u)&&a.u_completed(u)&&a.unit_can_build(u,a.get_unit_type(UnitTypes(race==0?43:race==1?12:72)))){std::cout<<"PRODUCER type="<<int(u->unit_type->id)<<" id="<<a.get_unit_id(u).raw_value<<" local="<<a.ai_local(1,u)<<" disabled="<<a.unit_is_disabled(u)<<" queue=";for(auto* t:u->build_queue)std::cout<<int(t->id)<<",";std::cout<<" child="<<(u->current_build_unit?int(u->current_build_unit->unit_type->id):-1)<<" timer="<<(u->current_build_unit?u->current_build_unit->remaining_build_time:-1)<<"\n";}
 if(race==2)for(int type:{165,170}){std::cout<<"TECHBUILD type="<<type<<" complete="<<a.ai_owned_count112(1,type,true)<<" actual="<<a.ai_owned_count112(1,type)<<" pending="<<a.ai_build_count(1,type)<<"\n";for(auto* u:ptr(a.st.player_units[1]))if(a.ut_worker(u)&&!a.unit_dying(u)&&!u->build_queue.empty()&&int(u->build_queue.front()->id)==type)std::cout<<"BUILDER type="<<type<<" id="<<a.get_unit_id(u).raw_value<<" pos="<<u->position.x<<","<<u->position.y<<" order="<<int(u->order_type->id)<<" state="<<u->order_state<<" target="<<u->order_target.pos.x<<","<<u->order_target.pos.y<<" local="<<a.ai_unit_town(1,u)<<" targetTown="<<a.ai_unit_town(1,u)<<" current="<<(u->current_build_unit?int(u->current_build_unit->unit_type->id):-1)<<" reach="<<a.is_reachable(u,u->order_target.pos)<<" place="<<a.can_place_building(u,1,a.get_unit_type(UnitTypes(type)),u->order_target.pos,false,false)<<"\n";}
 need89(a.ai_error.empty(),"Stock Original interpreter failed");need89(depleted>=0&&frames-depleted>=15000,"Home mineral line did not naturally exhaust early enough");
 need89(original.size()>=3,"Too few original home workers for depletion test");need89(reused.size()*4>=original.size()*3&&deliveries>=int(original.size())*5,"Spent-town workers did not resume actual mining at completed expansions");
 if(attrition){need89(departedNew.size()>=10,"New paid combat units did not physically leave home after depletion");need89(a.towns[1].attacks-attacksBefore>=2,"Original attacks did not continue after depletion");}
 need89(a.st.total_minerals_gathered[1]-incomeBefore>=2000,"Original paid economy did not recover after depletion");
 auto saved=save_game();std::vector<uint64_t> hashes;for(int i=0;i<720;i++){native_step();hashes.push_back(sync89());}
 restore_game(saved);for(int i=0;i<720;i++){native_step();need89(sync89()==hashes[i],"Post-depletion save continuation changed deterministic state");}
 std::cout<<"PASS depletion save continuation 720 frames\n";
}
int main(int argc,char**argv){try{std::cout.setf(std::ios::unitbuf);need89(argc>=3,"CORE_DIR race expansion [frames] | retained MAPS SAVES");core89(argv[1]);
#ifndef AI160_BASELINE
 if(std::string(argv[2])=="cases"){depletion_cases160();close_game();return 0;}
 if(std::string(argv[2])=="retained"){need89(argc==5,"CORE_DIR retained MAPS SAVES");return retained160(argv[1],argv[3],argv[4]);}
#endif
 need89(argc>=4,"CORE_DIR race expansion [frames]");depletion160(atoi(argv[2]),atoi(argv[3]),argc>4?atoi(argv[4]):120000,argc<=5||std::string(argv[5])!="natural",argc>5&&std::string(argv[5])=="raids");close_game();return 0;}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
