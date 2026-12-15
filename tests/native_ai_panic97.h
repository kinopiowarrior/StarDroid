static void panic97(const std::string& map){
 load97(map);auto& a=*g_campaign;
 a.ai_start(1,0x41373950u,1);a.ai_run(a.threads.back());
 check97(a.panic_blocks97[1]&&a.threads.back().done&&a.ai_random==0x44332211u,"Panic registration jumped immediately or lost following instruction");
 check97(!a.ai_panic_needed97(1),"Panic expanded without a resource area");
 std::vector<unit_t*> local;
 for(int y:{640,704})for(int x:{960,1024,1088,1152}){
  auto* u=add97(UnitTypes::Resource_Mineral_Field,11,{x,y});u->building.resource.resource_count=2000;local.push_back(u);
 }
 for(int y:{1536,1600})for(int x:{1536,1600,1664}){
  auto* u=add97(UnitTypes::Resource_Mineral_Field,11,{x,y});u->building.resource.resource_count=1500;
 }
 add97(UnitTypes::Terran_SCV,1,{640,1152});
 a.st.current_minerals[1]=3000;a.st.current_gas[1]=2000;
 check97(!a.ai_panic_needed97(1),"Panic ignored sufficient mineral patch capacity");
 for(auto* u:local)u->building.resource.resource_count=500;
 check97(a.ai_panic_needed97(1),"Panic failed to detect depleted main-town resources");
 a.st.current_minerals[1]=5000;a.st.current_gas[1]=3000;
 check97(!a.ai_panic_needed97(1),"Well-stocked non-campaign panic was not suppressed");
 a.towns[1].campaign=true;check97(a.ai_panic_needed97(1),"Campaign panic incorrectly used stockpile suppression");a.towns[1].campaign=false;
 a.st.current_minerals[1]=3000;a.st.current_gas[1]=2000;
 auto* depot=find89(UnitTypes::Terran_Command_Center,1);a.u_unset_status_flag(depot,unit_t::status_flag_completed);
 check97(!a.ai_panic_needed97(1),"Panic expanded while a town depot was unfinished");a.u_set_status_flag(depot,unit_t::status_flag_completed);
 auto before=save_game();auto before_world=defence_world97();auto before_hash=sync89();
 a.panic_blocks97[1]=0;check97(!a.ai_panic_needed97(1)&&sync89()!=before_hash,"Disabled panic remained active or un-hashed");
 restore_game(before);check97(defence_world97()==before_world&&sync89()==before_hash,"Panic callback registration restore differs");
 a.ai_clock=24;a.ai_panic_tick97(1);
 check97(a.extra_towns[1].size()==1&&a.extra_towns[1][0].pending&&!a.extra_towns[1][0].workers.empty(),"Panic did not reserve a real expansion worker and town");
 check97(a.spawned.size()==1&&a.spawned[0].file==0&&a.spawned[0].pc==a.panic_blocks97[1]&&a.spawned[0].town_index==1,"Panic did not create its authored file0 expansion callback");
 a.ai_panic_tick97(1);check97(a.extra_towns[1].size()==1,"Pending panic expansion duplicated its site");
 auto pending=save_game();const auto at_save=defence_world97();
 for(int i=0;i<360;++i)native_step();check97(a.ai_error.empty(),"Panic expansion AI failed");
 check97(count89(UnitTypes::Terran_Command_Center,1)>1&&a.st.current_minerals[1]<3000,"Panic callback did not begin real paid depot construction");
 const auto expected=defence_world97();const auto expected_hash=sync89();restore_game(pending);check97(defence_world97()==at_save,"Pending panic save differs");
 for(int i=0;i<360;++i)native_step();check97(defence_world97()==expected&&sync89()==expected_hash,"Panic expansion continuation differs");
 std::cout<<"PASS persistent panic registration, scarcity/stockpile gates, real worker/site/callback and paid expansion save continuation\n";
}
