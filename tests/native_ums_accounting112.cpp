// Actual ordinary-unit cast, trigger-visible casualties, and saved/replayed state.
#define main accounting_baseline89_main
#include "native_ums_integration89.cpp"
#undef main
static std::vector<uint8_t> accounting112(){
 auto bytes=world_bytes89();native_save::Codec c(false,bytes,g_ui->st);
 c.fields(g_ui->score_killed,g_ui->score_razed,g_ui->score_lost,g_ui->score_buildings_lost,g_ui->score_kills,g_ui->score_razings,g_ui->scored_losses);return bytes;
}
static void cast112(){auto*q=find89(UnitTypes::Zerg_Queen,0);auto*cc=find89(UnitTypes::Terran_Command_Center,6);need89(q&&cc,"Missing infestation actors");uint32_t id=g_ui->get_unit_id(q).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::CastInfestation,cc->position,g_ui->get_unit_id(cc).raw_value,false);}
static void verify112(){
 auto&c=*g_campaign;auto*cc=find89(UnitTypes::Zerg_Infested_Command_Center,0);auto*q=find89(UnitTypes::Zerg_Queen,0);
 need89(cc&&q&&!find89(UnitTypes::Terran_Command_Center,6),"Infestation cast did not finish");
 need89(c.deaths[6][106]==1&&c.deaths[6][229]==1&&c.deaths[6][231]==1&&c.deaths[6][232]==1,"Infestation omitted original CC type/building/factory death");
 need89(c.kills[0][106]==1&&c.kills[0][229]==1&&c.kills[0][231]==1&&c.kills[0][232]==1,"Infestation omitted original CC type/building/factory kill");
 need89(c.score_buildings_lost[6]==1&&c.score_razed[0]==1&&c.score_razings[0]==c.get_unit_type(UnitTypes::Terran_Command_Center)->destroy_score,"Infestation scoreboard casualty/razing differs");
 need89(q->kill_count==0,"Infestation incorrectly increased Queen unit kill count");
 need89(c.deaths[0][227]==1,"Authored ordinary Kill+Deaths conditions did not fire after infestation");
 need89(!c.scored_losses.count(c.get_unit_id(cc).raw_value)&&!c.counted_deaths.count(c.get_unit_id(cc).raw_value),"Transformation left its living new type marked already dead");
 need89(!c.unit_dying(cc)&&c.u_completed(cc)&&cc->hp==cc->unit_type->hitpoints,"Accounting destroyed or damaged the transformed building");
}
static void after_death112(){
 auto&c=*g_campaign;auto*cc=find89(UnitTypes::Zerg_Infested_Command_Center,0);auto*enemy=find89(UnitTypes::Terran_Marine,6);need89(cc&&enemy,"Post-infestation casualty actors missing");
 c.unit_deal_damage(cc,cc->hp,enemy,6);c.kill_unit(cc);
 need89(c.deaths[0][130]==1&&c.deaths[0][231]==1&&c.deaths[6][106]==1,"New building death suppressed or old CC death counted twice");
 need89(c.kills[6][130]==1&&c.kills[0][106]==1&&c.score_buildings_lost[0]==1&&c.score_buildings_lost[6]==1,"New building casualty did not retain separate owner/type totals");
}
static void scene112(const std::string&file){
 map89(file);cast112();std::vector<uint64_t> hashes;std::vector<uint8_t> saved;
 for(int i=0;i<360;++i){native_step();hashes.push_back(sync89());if(i==11)saved=save_game();}
 verify112();auto final=accounting112(),replay=native_replay::save(),after=save_game();restore_game(saved);
 while(g_ui->st.current_frame<360)native_step();verify112();need89(accounting112()==final,"Infestation continuation differs after pre-transform save");
 native_replay::open(replay.data(),replay.size());for(int i=0;i<360;++i){native_step();need89(sync89()==hashes[i],"Infestation replay hash differs");}
 verify112();need89(accounting112()==final,"Infestation replay accounting differs");
 map89(file);restore_game(after);after_death112();auto killed=accounting112();restore_game(after);after_death112();need89(accounting112()==killed,"Infested building death differs after saving transformed state");
 std::cout<<"PASS actual Queen cast, old-type death/kill/score triggers, no Queen kill count, new-type eventual death, and exact save/replay continuation\n";
}
static void consume112(const std::string&file){
 map89(file);auto&c=*g_campaign;auto*def=find89(UnitTypes::Zerg_Defiler,0);auto*ling=find89(UnitTypes::Zerg_Zergling,0);need89(def&&ling,"Consume actors absent");def->energy=0_fp8;c.consume_unit(ling,def);
 need89(c.unit_dying(ling)&&c.deaths[0][37]==1&&c.deaths[0][230]==1&&c.score_lost[0]==1,"Ordinary Consume own-player casualty missing");
 need89(c.kills[0][37]==0&&c.score_killed[0]==0&&c.score_kills[0]==0&&def->kill_count==0,"Consume awarded same-owner kill credit");need89(def->energy==fp8::integer(50),"Consume did not restore50energy");
 c.kill_unit(ling);need89(c.deaths[0][37]==1&&c.score_lost[0]==1,"Consumed casualty double counted");
 for(auto type:{UnitTypes::Protoss_Zealot,UnitTypes::Terran_Marine,UnitTypes::Critter_Rhynadon}){
  auto*invalid=find89(type,0);need89(invalid,"Consume invalid-target control absent");const auto hp=invalid->hp,energy=def->energy;
  need89(!c.unit_tech_target_valid(def,c.get_tech_type(TechTypes::Consume),invalid),"Consume accepted a non-Zerg target");c.consume_unit(invalid,def);
  need89(!c.unit_dying(invalid)&&invalid->hp==hp&&def->energy==energy,"Rejected non-Zerg Consume changed victim/energy");
 }
 auto saved=save_game(),bytes=accounting112();restore_game(saved);need89(accounting112()==bytes,"Consume counters changed on save/restore");
 std::cout<<"PASS retained Consume casualty/energy and intentional no own-player kill credit\n";
}
static void invalid112(const std::string&file){
 map89(file);auto&c=*g_campaign;auto*cc=find89(UnitTypes::Terran_Command_Center,6);auto*q=find89(UnitTypes::Zerg_Queen,0);need89(cc&&q,"Invalid cast fixture absent");c.set_unit_hp(cc,cc->unit_type->hitpoints);c.set_unit_order(cc,c.get_order_type(Orders::InfestedCommandCenter),q);c.order_InfestedCommandCenter(cc);
 need89(cc->unit_type->id==UnitTypes::Terran_Command_Center&&c.deaths[6][106]==0&&c.kills[0][106]==0&&c.score_buildings_lost[6]==0,"Rejected infestation credited a casualty");
 c.set_unit_hp(cc,fp8::integer(100));c.set_unit_owner(cc,0,false);c.set_unit_order(cc,c.get_order_type(Orders::InfestedCommandCenter),q);cc->order_state=2;cc->remaining_build_time=0;c.order_InfestedCommandCenter(cc);
 need89(c.deaths[0][106]==1&&c.score_buildings_lost[0]==1&&c.kills[0][106]==0&&c.score_razed[0]==0,"Own-player infestation casualty/credit restriction differs");
 std::cout<<"PASS failed-cast isolation and same-owner transformation accounting\n";
}
int main(int argc,char**argv){try{need89(argc==3,"Usage: accounting112 DATA MAP");std::cout.setf(std::ios::unitbuf);core89(argv[1]);scene112(argv[2]);consume112(argv[2]);invalid112(argv[2]);close_game();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks89<<",\"engineVersion\":"<<native_replay::ENGINE<<"}\n";return 0;}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
