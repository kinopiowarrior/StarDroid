// Included by the defense regression runner; uses its native fixture/helpers.
static void groundmap97(const std::string& map){
 load97(map);auto& a=*g_campaign;const xy from{256,256};
 check97(!a.ai_groundmap97(1,from),"Groundmap accepted hostile infantry without a building");
 auto* enemy=add97(UnitTypes::Terran_Supply_Depot,0,{1600,512});
 check97(a.ai_groundmap97(1,from),"Reachable hostile grounded building was ignored");
 auto* region=const_cast<regions_t::region*>(a.get_region_at(enemy->sprite->position));
 check97(region!=a.get_region_at(from),"Groundmap path test needs distinct native regions");
 const auto original_group=region->group_index;const auto flags=enemy->pathing_flags;
 enemy->pathing_flags|=1;check97(a.ai_groundmap97(1,{-1,256})==-1,"Malformed path coordinate was not rejected");
 enemy->pathing_flags&=~1;check97(a.ai_groundmap97(1,{-1,256})==1,"Pathing flag bypass incorrectly queried malformed coordinate");enemy->pathing_flags=flags;
 // Explicitly synthetic disconnection isolates the exact native group comparison.
 region->group_index=original_group+1;enemy->pathing_flags|=1;
 check97(!a.ai_groundmap97(1,from),"Groundmap crossed disconnected path groups");
 enemy->pathing_flags&=~1;
 check97(a.ai_groundmap97(1,from),"Groundmap lost retail pathing-flag bypass");
 enemy->pathing_flags=flags;
 auto* other=add97(UnitTypes::Terran_Supply_Depot,0,{512,1536});
 check97(a.ai_groundmap97(1,from),"Unreachable first enemy masked another reachable building");
 a.hide_unit(other);check97(!a.ai_groundmap97(1,from),"Hidden unit list qualified as active building");
 region->group_index=original_group;
 a.st.alliances[1][0]=1;check97(!a.ai_groundmap97(1,from),"Allied grounded building qualified");a.st.alliances[1][0]=0;
 const auto status=enemy->status_flags;const auto visibility=enemy->sprite->visibility_flags;
 a.u_unset_status_flag(enemy,unit_t::status_flag_completed);enemy->sprite->visibility_flags=0;
 check97(a.ai_groundmap97(1,from),"Groundmap required completed/visible enemy building");
 enemy->status_flags=status;enemy->sprite->visibility_flags=visibility;
 a.u_unset_status_flag(enemy,unit_t::status_flag_grounded_building);
 check97(!a.ai_groundmap97(1,from),"Lifted building qualified as grounded");enemy->status_flags=status;
 const auto* order=enemy->order_type;enemy->order_type=a.get_order_type(Orders::Die);
 check97(!a.ai_groundmap97(1,from),"Dying building qualified");enemy->order_type=order;
 // Ownership projection is isolated without advancing native state between edits.
 const auto owner=enemy->owner;const auto sprite_owner=enemy->sprite->owner;enemy->owner=11;enemy->sprite->owner=1;
 check97(!a.ai_groundmap97(1,from),"Neutral unit ignored allied sprite ownership");enemy->sprite->owner=0;
 check97(a.ai_groundmap97(1,from),"Neutral unit ignored hostile sprite ownership");
 enemy->owner=owner;enemy->sprite->owner=sprite_owner;
 auto branch=[&](bool expected){
  a.ai_error.clear();a.ai_start(1,0x41373947u,1);auto& t=a.threads.back();
  a.ai_run(t);check97(!t.done&&t.wake==a.ai_clock+4,"Groundmap fixture did not execute leading wait");
  t.wake=a.ai_clock;a.ai_run(t);
  check97(t.done&&a.ai_error.empty()&&a.ai_random==(expected?0x55667788u:0x11223344u),"Groundmap WORD branch selected wrong native bytecode");
 };
 branch(true);a.st.alliances[1][0]=1;branch(false);a.st.alliances[1][0]=0;
 a.ai_start(1,0x41373947u,1);a.ai_run(a.threads.back());
 auto saved=save_game();const auto before=defence_world97();
 for(int i=0;i<8;++i)native_step();check97(a.ai_random==0x55667788u&&a.ai_error.empty(),"Queued branch failed through native script tick");
 const auto after=defence_world97();const auto hash=sync89();restore_game(saved);check97(defence_world97()==before,"Waiting groundmap thread restore differs");
 for(int i=0;i<8;++i)native_step();check97(defence_world97()==after&&sync89()==hash,"Groundmap save continuation differs");
 auto& live=*g_campaign;live.ai_start(1,0x41373947u,1);auto t=live.threads.back();live.ai_run(t);t.wake=live.ai_clock;
 const uint32_t source=live.eud95_read(0x68c104),code_end=live.eud95_read(source);const int branch_pc=t.pc;
 live.eud95_write(source,uint32_t(branch_pc+2));live.ai_error.clear();live.ai_run(t);
 check97(t.done&&!live.ai_error.empty()&&t.pc==branch_pc+1,"Truncated WORD branch operand did not fail before jumping");
 live.eud95_write(source,code_end);live.ai_error.clear();t.done=false;t.pc=branch_pc;
 live.eud95_write_bytes(source+uint32_t(branch_pc)+1,65535,2);live.ai_run(t);
 check97(t.done&&!live.ai_error.empty(),"Out-of-bounds groundmap destination was accepted");
 restore_game(saved);
 std::cout<<"PASS groundmap_jump native paths, active grounded units, neutral ownership, bounded WORD branch and saved continuation\n";
}
static void ai_branches97(const std::string& map){
 load97(map);auto& a=*g_campaign;
 auto branch=[&](uint32_t id,uint32_t expected){
  a.ai_error.clear();a.ai_start(1,id,1);check97(!a.threads.empty(),"AI branch fixture did not start");
  a.ai_run(a.threads.back());check97(a.threads.back().done&&a.ai_error.empty()&&a.ai_random==expected,"AI branch chose wrong authored block");
 };
 branch(0x41373954,0x11111111); // No enemy grounded building defaults to Terran.
 auto* enemy=add97(UnitTypes::Terran_Supply_Depot,0,{1600,512});
 for(auto race:{race_t::terran,race_t::zerg,race_t::protoss}){
  a.st.players[0].race=race;
  branch(0x41373954,race==race_t::terran?0x11111111:race==race_t::zerg?0x22222222:0x33333333);
 }
 // The unit remains a Terran Depot: branches read its player's race, not DAT race.
 a.st.alliances[1][0]=1;branch(0x41373954,0x11111111);a.st.alliances[1][0]=0;
 auto* near=add97(UnitTypes::Terran_Supply_Depot,11,{640,896});near->sprite->owner=0;a.st.players[11].race=race_t::none;
 check97(a.xy_length(near->position-a.to_xy(a.get_region_at(a.towns[1].center)->center))<a.xy_length(enemy->position-a.to_xy(a.get_region_at(a.towns[1].center)->center)),"Nearest race fixture is not nearest");
 branch(0x41373954,0x99999999); // Neutral effective enemy but actual owner has no playable race.
 a.hide_unit(near);branch(0x41373954,0x33333333);
 const auto status=enemy->status_flags;enemy->sprite->visibility_flags=0;a.u_unset_status_flag(enemy,unit_t::status_flag_completed);
 branch(0x41373954,0x33333333);enemy->status_flags=status;
 a.u_unset_status_flag(enemy,unit_t::status_flag_grounded_building);branch(0x41373954,0x11111111);enemy->status_flags=status;
 check97(a.ai_enemy_race97(1,{-1,0})==-1,"Race branch did not bound malformed town position");
 for(auto pair:{std::array<int,2>{499,300},std::array<int,2>{500,299},std::array<int,2>{500,300},std::array<int,2>{501,301},std::array<int,2>{-1,300},std::array<int,2>{500,-1}}){
  a.st.current_minerals[1]=pair[0];a.st.current_gas[1]=pair[1];branch(0x41373952,pair[0]>=500&&pair[1]>=300?0x55667788:0x11223344);
 }
 // Every operand is read before either branch is considered; truncated trailing
 // addresses must stop instead of turning a failed read into destination zero.
 for(uint32_t id:{0x41373952u,0x41373954u}){
  a.ai_error.clear();a.ai_start(1,id,1);auto t=a.threads.back();const uint32_t source=a.eud95_read(0x68c104),end=a.eud95_read(source);
  a.eud95_write(source,uint32_t(t.pc+6));a.ai_run(t);check97(t.done&&!a.ai_error.empty(),"Truncated conditional WORD destination accepted");a.eud95_write(source,end);
 }
 std::cout<<"PASS race_jump nearest native building/player race and resources_jump signed inclusive thresholds\n";
}
