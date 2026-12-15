// Original native resource-guard scenarios, included after the shared AI97 helpers.
static unit_t* resource97(xy pos,int amount=1500,UnitTypes type=UnitTypes::Resource_Mineral_Field) {
 auto* u=add97(type,11,pos);g_campaign->set_unit_resources(u,amount);return u;
}
static std::vector<uint8_t> guard_world97(){auto b=defence_world97();native_save::Codec c(false,b,g_ui->st);c.fields(g_campaign->resource_guards97);return b;}
static void guard_sites97(const std::string& map) {
 load97(map);auto& a=*g_campaign;
 resource97({256,256});resource97({384,256});resource97({512,256},5000,UnitTypes::Resource_Vespene_Geyser);
 resource97({1728,256});resource97({256,1728});resource97({1728,1728},0);
 add97(UnitTypes::Terran_Command_Center,2,{1728,480});a.st.alliances[1][2]=1;
 campaign_ai::town pending;pending.pending=true;pending.center={256,1664};a.extra_towns[3].push_back(pending);
 check97(a.ai_guard_resources97(1,0),"Resource guard registration failed");
 check97(a.resource_guards97[1].size()==1,"Resources split one connected site or included allied/pending/depleted sites");
 check97(a.ai_guard_resources97(1,2)&&a.resource_guards97[1].size()==1,"Repeated different guard type duplicated same site");
 check97(a.ai_guard_resources97(0,0)&&a.resource_guards97[0].size()==1,"Guard dedup incorrectly excluded another player's guard");a.resource_guards97[0].clear();
 check97(!a.ai_guard_resources97(1,7)&&!a.ai_guard_resources97(1,106)&&!a.ai_guard_resources97(1,228),"Unsupported worker/building/invalid guard type silently accepted");
 auto* marine=add97(UnitTypes::Terran_Marine,1,{800,512});const auto id=a.get_unit_id(marine);const int money=a.st.current_minerals[1];
 a.ai_guard_tick97(1);check97(a.resource_guards97[1][0].unit==id&&!a.resource_guards97[1][0].producer.raw_value,"Idle existing unit was not recruited before production");
 check97(a.st.current_minerals[1]==money&&marine->order_type->id==Orders::AttackMove,"Guard recruitment spent resources or failed to issue a native order");
 check97(a.ai_count(1,0,true,true)==0,"Guard counted as available attack wave unit");a.ai_attack(1,true);check97(!a.ai_attacking(a.towns[1],marine),"Attack wave stole resource guard");
 a.move_unit(marine,{1100,1400});a.set_unit_order(marine,a.get_order_type(Orders::Nothing));a.ai_guard_tick97(1);
 check97(marine->order_type->id==Orders::AttackMove&&marine->order_target.pos==a.resource_guards97[1][0].home,"Idle guard did not return to home site");
 auto saved=save_game();const auto before=guard_world97();const auto hash=sync89();
 a.resource_guards97[1][0].wake+=1;check97(sync89()!=hash,"Guard retry deadline missing from network hash");restore_game(saved);
 check97(guard_world97()==before&&sync89()==hash,"Resource guard state did not restore exactly");
 a.defence_regions97[1].push_back({});a.defence_regions97[1].back().defenders.push_back(id);
 reject97([&]{a.ai_validate_guards97();},"Cross-manager duplicate guard reservation accepted");a.defence_regions97[1].clear();
 marine=a.get_unit(id);check97(a.trigger_give_unit_to(marine,0),"Cannot transfer guard fixture unit");a.ai_guard_tick97(1);
 check97(!a.resource_guards97[1][0].unit.raw_value&&!a.ai_guard_reserved97(1,marine),"Transferred guard retained original owner's reservation");
 auto* replacement=add97(UnitTypes::Terran_Marine,1,{800,512});auto& guard=a.resource_guards97[1][0];guard.unit=a.get_unit_id(replacement);guard.wake=0;
 a.kill_unit(replacement);a.ai_guard_tick97(1);check97(guard.deaths==1&&!guard.unit.raw_value&&guard.wake>a.ai_clock,"Dead guard was not released with bounded replacement backoff");
 replacement=add97(UnitTypes::Terran_Marine,1,{800,576});guard.unit=a.get_unit_id(replacement);guard.deaths=2;a.towns[1].campaign=true;
 a.kill_unit(replacement);a.ai_guard_tick97(1);check97(a.resource_guards97[1].empty(),"Campaign guard survived its third loss");
 check97(a.ai_guard_resources97(1,0),"Cannot register hallucination guard test");
 auto* fake=add97(UnitTypes::Terran_Marine,1,{600,512});a.u_set_status_flag(fake,unit_t::status_flag_hallucination);
 auto* real=add97(UnitTypes::Terran_Marine,1,{800,512});a.ai_guard_tick97(1);
 check97(a.resource_guards97[1][0].unit==a.get_unit_id(real),"Resource guard recruited a hallucination");
 a.u_set_status_flag(real,unit_t::status_flag_hallucination);a.ai_guard_tick97(1);
 check97(a.resource_guards97[1].empty(),"Assigned hallucination guard was not retired");
 std::cout<<"PASS connected resource sites, allied and pending claims, existing recruitment, home return, reservation, transfer/loss and saved state\n";
}
static void guard_production97(const std::string& map) {
 load97(map);auto& a=*g_campaign;resource97({256,256});check97(a.ai_guard_resources97(1,0),"Cannot register paid guard");
 a.st.current_minerals[1]=a.st.current_gas[1]=0;a.ai_guard_tick97(1);
 check97(!a.resource_guards97[1][0].producer.raw_value&&!find89(UnitTypes::Terran_Marine,1),"Unfunded guard created a free unit");
 a.st.current_minerals[1]=a.st.current_gas[1]=5000;a.ai_clock+=24;a.ai_guard_tick97(1);
 check97(a.resource_guards97[1][0].producer.raw_value&&a.st.current_minerals[1]<5000,"Guard did not start paid native training");
 auto saved=save_game();const auto before=guard_world97();
 for(int i=0;i<96;++i)native_step();auto after=guard_world97();const auto hash=sync89();
 check97(a.resource_guards97[1][0].unit.raw_value&&!a.resource_guards97[1][0].producer.raw_value,"Completed native child did not become its exact guard");
 restore_game(saved);check97(guard_world97()==before,"Queued guard snapshot differs");for(int i=0;i<96;++i)native_step();
 check97(guard_world97()==after&&sync89()==hash,"Paid guard continuation differs after save/restore");
 restore_game(saved);auto* producer=a.get_unit(a.resource_guards97[1][0].producer);action_functions actions(a.st,a.ai_actions);actions.action_select(1,producer);
 check97(actions.action_cancel_build_queue(1,0),"Cannot cancel native guard queue");a.st.current_minerals[1]=0;a.ai_guard_tick97(1);
 check97(!a.resource_guards97[1][0].producer.raw_value&&!a.resource_guards97[1][0].unit.raw_value,"Cancelled guard production retained reservation");
 restore_game(saved);producer=a.get_unit(a.resource_guards97[1][0].producer);check97(a.trigger_give_unit_to(producer,0),"Cannot transfer guard producer");a.ai_guard_tick97(1);
 check97(!a.resource_guards97[1][0].producer.raw_value&&!a.ai_guard_reserved97(1,producer),"Transferred guard producer retained reservation");
 restore_game(saved);const_cast<unit_type_t*>(a.get_unit_type(UnitTypes::Terran_Marine))->build_time=64;
 for(int i=0;i<8&&!a.resource_guards97[1][0].unit.raw_value;++i)native_step();
 auto* child=a.get_unit(a.resource_guards97[1][0].unit);producer=a.get_unit(a.resource_guards97[1][0].producer);
 check97(child&&producer&&!a.u_completed(child),"Raw capture fixture needs a real incomplete child");
 a.eud95_write(a.eud95_unit_pointer(producer)+0x4c,0,0xff);a.ai_guard_tick97(1);
 check97(producer->owner==0&&child->owner==1&&!a.resource_guards97[1][0].producer.raw_value&&!a.resource_guards97[1][0].unit.raw_value,"EUD-captured producer retained an incomplete old-owner guard child");
 std::cout<<"PASS paid guard production, exact native completion, cancellation/producer transfer and saved continuation\n";
}
static void guard_egg97(const std::string& map) {
 load97(map);auto& a=*g_campaign;resource97({256,1728});
 add97(UnitTypes::Zerg_Hatchery,1,{700,700});add97(UnitTypes::Zerg_Spawning_Pool,1,{550,850});add97(UnitTypes::Zerg_Overlord,1,{650,650});
 for(int i=0;i<96&&!find89(UnitTypes::Zerg_Larva,1);++i)native_step();check97(find89(UnitTypes::Zerg_Larva,1),"Guard fixture hatchery did not produce larva");
 const_cast<unit_type_t*>(a.get_unit_type(UnitTypes::Zerg_Zergling))->build_time=1;
 a.ai_start(1,0x41373951u,1);check97(!a.threads.empty(),"Guard opcode fixture did not start");a.ai_run(a.threads.back());
 check97(a.ai_error.empty()&&a.threads.back().done&&a.resource_guards97[1].size()==1
     &&a.resource_guards97[1][0].type==37,"Authored guard_resources WORD operand did not register actual ZMCx Zergling type");a.ai_guard_tick97(1);
 auto& guard=a.resource_guards97[1][0];check97(guard.producer.raw_value&&guard.unit==guard.producer,"Guard egg did not bind exact morph identity");const auto first=guard.unit;
 for(int i=0;i<240&&count89(UnitTypes::Zerg_Zergling,1)<2;++i)native_step();a.ai_guard_tick97(1);
 check97(count89(UnitTypes::Zerg_Zergling,1)==2,"Guard egg did not produce both native Zerglings");
 check97(guard.unit==first&&!guard.producer.raw_value&&a.u_completed(a.get_unit(first)),"Fast guard morph lost exact child binding");
 int reserved=0;for(auto* u:ptr(a.st.player_units[1]))if(a.unit_is(u,UnitTypes::Zerg_Zergling)&&a.ai_guard_reserved97(1,u))++reserved;
 check97(reserved==1,"Single guard request reserved the surplus second egg child");
 std::cout<<"PASS actual Zergling operand, paid larva morph, one-frame completion and recruitable second egg child\n";
}
static void guards97(const std::string& map){guard_sites97(map);guard_production97(map);guard_egg97(map);}
