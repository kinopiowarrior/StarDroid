// Exact retail callback identities mapped onto native game commands.
#define EUD_CAMERA95_NO_MAIN
#include "native_eud_camera95.cpp"
#undef EUD_CAMERA95_NO_MAIN

static void callbacks96(const std::string& map){
 load95(map);auto& c=*g_campaign;c.eud95_initialize();c.st.trigger_timer=1000000;
 require95(local95==0,"Callback fixture expects first player human");
 auto spawn=[&](UnitTypes id){
  const auto* type=c.get_unit_type(id);unit_t* unit=nullptr;
  for(int y=128;y<c.game_st.map_height-128&&!unit;y+=96)for(int x=128;x<c.game_st.map_width-128&&!unit;x+=96){
   xy p(x,y);if(!c.unit_type_can_fit_at(type,p))continue;bool occupied=false;
   for(auto* other:c.find_units({p-xy(80,80),p+xy(80,80)})){(void)other;occupied=true;break;}
   if(!occupied)unit=c.create_initial_unit(type,p,0);
  }
  require95(unit!=nullptr,"Cannot spawn native callback fixture");return unit;
 };
 auto select=[&](unit_t* unit){c.clear_pending();c.menu=0;c.current_selection_clear();c.current_selection_add(unit);c.on_selection(false);c.outgoing.clear();};
 auto button=[](uint32_t req,uint32_t act,unsigned arg=0,unsigned pos=1,unsigned reqarg=0xffffffffu){
  return campaign_ui::eud95_button{uint16_t(pos),0,req,act,uint16_t(reqarg==0xffffffffu?arg:reqarg),uint16_t(arg),0,0};
 };
 size_t reserve=(c.st.eud95.strings.size()-4096)&~3u;
 auto install=[&](unit_t* unit,std::initializer_list<campaign_ui::eud95_button> rows){
  uint32_t p=c.eud95_string_base+uint32_t(reserve);unsigned index=0;
  for(const auto& b:rows){uint32_t at=p+20*index++;
   c.eud95_write(at,uint32_t(b.position)|uint32_t(b.icon)<<16);c.eud95_write(at+4,b.requirement);c.eud95_write(at+8,b.action);
   c.eud95_write(at+12,uint32_t(b.req_arg)|uint32_t(b.act_arg)<<16);c.eud95_write(at+16,uint32_t(b.label)|uint32_t(b.disabled_label)<<16);
  }
  unsigned id=c.eud95_native_buttonset95(unit);uint32_t meta=c.eud95_buttons_base+id*12;
  // A shared reserved area means only this fixture set remains customized.
  c.st.eud95.button_words.clear();c.eud95_write(meta,index);c.eud95_write(meta+4,p);
  c.card.clear();require95(c.custom_card95(unit),"Authored callbacks not selected");
 };
 auto refresh=[&](unit_t* unit){c.card.clear();require95(c.custom_card95(unit),"Custom card absent after native state transition");};
 auto run=[&](play_ui::cmd_act action){require95(c.card.size()==1&&c.card[0].act==action&&c.card[0].enabled,"Wrong or disabled native callback action");require95(c.run_command(0,0),"Native callback not dispatched");apply_pending95();};
 auto* bay=spawn(UnitTypes::Terran_Engineering_Bay);auto* bay2=spawn(UnitTypes::Terran_Engineering_Bay);
 const auto upgrade=UpgradeTypes::Terran_Infantry_Armor;c.st.upgrade_levels[0][upgrade]=0;c.st.game->max_upgrade_levels[0][upgrade]=3;c.st.upgrade_upgrading[0][upgrade]=false;
 select(bay);install(bay,{button(0x429450,0x423310,unsigned(upgrade))});
 c.st.current_minerals[0]=0;c.st.current_gas[0]=0;require95(c.run_command(0,0),"Unaffordable upgrade button not handled");
 require95(c.outgoing.empty()&&!c.player_is_upgrading(0,upgrade),"Unaffordable custom upgrade bypassed native cost check");
 c.st.current_minerals[0]=10000;c.st.current_gas[0]=10000;int minerals=c.st.current_minerals[0];run(play_ui::C_UPGRADE);
 require95(c.player_is_upgrading(0,upgrade)&&bay->building.upgrading_type&&c.st.current_minerals[0]==minerals-c.upgrade_mineral_cost(0,c.get_upgrade_type(upgrade)),"Custom upgrade did not start/pay native cost");
 select(bay2);refresh(bay2);require95(c.card.empty(),"Already-upgrading option remained on another building");
 c.cancel_upgrade(bay);refresh(bay2);require95(c.card.size()==1&&c.card[0].enabled,"Cancelled upgrade did not reappear elsewhere");
 c.st.upgrade_levels[0][upgrade]=3;refresh(bay2);require95(c.card.empty(),"Maxed upgrade remained visible");
 auto* academy=spawn(UnitTypes::Terran_Academy);auto* academy2=spawn(UnitTypes::Terran_Academy);const auto tech=TechTypes::Stim_Packs;
 c.st.game->tech_available[0][tech]=1;c.st.tech_researched[0][tech]=0;c.st.tech_researching[0][tech]=false;
 select(academy);install(academy,{button(0x429500,0x423350,unsigned(tech))});minerals=c.st.current_minerals[0];run(play_ui::C_RESEARCH);
 require95(c.player_is_researching(0,tech)&&academy->building.researching_type&&c.st.current_minerals[0]==minerals-c.get_tech_type(tech)->mineral_cost,"Custom research did not start/pay native cost");
 select(academy2);refresh(academy2);require95(c.card.empty(),"Already-researching option remained on another building");
 c.cancel_research(academy);refresh(academy2);require95(c.card.size()==1&&c.card[0].enabled,"Cancelled research did not reappear elsewhere");
 c.st.tech_researched[0][tech]=1;refresh(academy2);require95(c.card.empty(),"Researched technology remained visible");
 auto* barracks=spawn(UnitTypes::Terran_Barracks);select(barracks);int previousCancelToken=-1;
 for(unsigned slot:{0u,1u,2u,3u,4u,254u}){
  barracks->build_queue.clear();for(auto id:{UnitTypes::Terran_Marine,UnitTypes::Terran_Ghost,UnitTypes::Terran_Firebat,UnitTypes::Terran_Medic,UnitTypes::Terran_Marine})barracks->build_queue.push_back(c.get_unit_type(id));
  auto expected=barracks->build_queue;unsigned index=slot==254?4:slot;const auto* removed=expected[index];expected.erase(expected.begin()+index);
  install(barracks,{button(0x428530,0x423490,slot)});int token=c.command_token(c.card[0]);require95(token!=previousCancelToken,"Authored cancel-slot change retained stale UI command token");previousCancelToken=token;
  minerals=c.st.current_minerals[0];run(play_ui::C_CANCEL);
  require95(std::equal(barracks->build_queue.begin(),barracks->build_queue.end(),expected.begin(),expected.end()),"Cancel callback removed wrong native queue entry");require95(c.st.current_minerals[0]==minerals+removed->mineral_cost,"Cancel callback did not refund native queued-unit cost");
 }
 for(unsigned slot:{5u,255u,65535u})require95(!c.eud95_button_callbacks95(button(0x428530,0x423490,slot)),"Out-of-range cancellation argument admitted");
 auto* marine=spawn(UnitTypes::Terran_Marine);select(marine);install(marine,{button(0x4294e0,0x4234d0)});
 marine->hp=fp8::integer(40);auto hp=marine->hp;run(play_ui::C_STIM);require95(marine->stim_timer>0&&marine->hp==hp-fp8::integer(10),"Custom Stim did not change real HP/speed timer");
 auto* drone=spawn(UnitTypes::Zerg_Drone);select(drone);install(drone,{button(0x428780,0x423b70),button(0x428730,0x423760,0,2)});
 require95(c.card.size()==1&&c.card[0].act==play_ui::C_GATHER,"Empty Drone cargo callback differs");
 require95(c.run_command(0,0)&&c.targeting&&c.pending_targ==play_ui::T_GATHER,"Gather callback did not enter native targeting");c.clear_pending();
 drone->carrying_flags=1;refresh(drone);require95(c.card.size()==1&&c.card[0].act==play_ui::C_RETURN,"Loaded Drone cargo callback differs");
 c.u_set_status_flag(drone,unit_t::status_flag_burrowed);refresh(drone);require95(c.card.empty(),"Burrowed Drone cargo controls visible");
 install(drone,{button(0x4283c0,0x424440)});require95(c.card.empty(),"Burrowed movement callback visible");c.u_unset_status_flag(drone,unit_t::status_flag_burrowed);refresh(drone);require95(c.card.size()==1,"Unburrowed movement callback absent");
 auto* drone2=spawn(UnitTypes::Zerg_Drone);c.st.game->tech_available[0][TechTypes::Burrowing]=1;c.st.tech_researched[0][TechTypes::Burrowing]=1;
 select(drone);drone->carrying_flags=0;install(drone,{button(0x4290f0,0x4232b0,11),button(0x429070,0x423290,11)});
 require95(c.card.size()==1&&c.card[0].act==play_ui::C_BURROW,"Unburrowed unit has wrong burrow callback");run(play_ui::C_BURROW);
 require95(drone->order_type->id==Orders::Burrowing,"Burrow callback did not issue native burrow order");refresh(drone);require95(c.card.empty(),"Burrow transition retained actionable controls");
 c.u_set_status_flag(drone,unit_t::status_flag_burrowed);drone->order_type=c.get_order_type(Orders::Burrowed);refresh(drone);require95(c.card.size()==1&&c.card[0].act==play_ui::C_UNBURROW,"Fully burrowed unit lacks Unburrow");
 c.current_selection_add(drone2);refresh(drone);require95(c.card.size()==1&&c.card[0].act==play_ui::C_BURROW,"Mixed burrow group exposed Unburrow instead of Burrow");
 c.u_set_status_flag(drone2,unit_t::status_flag_burrowed);drone2->order_type=c.get_order_type(Orders::Burrowed);refresh(drone);require95(c.card.size()==1&&c.card[0].act==play_ui::C_UNBURROW,"Fully burrowed group lacks Unburrow");
 drone2->order_type=c.get_order_type(Orders::Unburrowing);refresh(drone);require95(c.card.empty(),"Unburrow transition retained actionable group controls");
 auto* emptyVulture=spawn(UnitTypes::Terran_Vulture);auto* chargedVulture=spawn(UnitTypes::Terran_Vulture);
 c.st.game->tech_available[0][TechTypes::Spider_Mines]=1;c.st.tech_researched[0][TechTypes::Spider_Mines]=1;
 emptyVulture->vulture.spider_mine_count=0;chargedVulture->vulture.spider_mine_count=3;
 select(emptyVulture);install(emptyVulture,{button(0x429470,0x423f70,3)});require95(c.card.empty(),"Empty Vulture should hide Mines");
 c.current_selection_add(chargedVulture);refresh(emptyVulture);require95(c.card.size()==1&&c.card[0].enabled&&c.card[0].act==play_ui::C_SPELL,"Charged secondary Vulture failed to enable Mines");
 c.st.tech_researched[0][TechTypes::Spider_Mines]=0;refresh(emptyVulture);require95(c.card.size()==1&&!c.card[0].enabled,"Mixed unresearched mines should be disabled");
 c.st.tech_researched[0][TechTypes::Spider_Mines]=1;chargedVulture->vulture.spider_mine_count=0;refresh(emptyVulture);require95(c.card.empty(),"All-empty Vulture selection should hide Mines");
 select(marine);install(marine,{button(0x429470,0x423f70,3)});require95(c.card.empty(),"Non-Vulture selection exposed Mines");
 auto* scv=spawn(UnitTypes::Terran_SCV);select(scv);auto oldOrder=scv->order_type;scv->order_type=c.get_order_type(Orders::ConstructingBuilding);
 for(auto req:{0x428670u,0x428640u,0x428610u})require95(c.eud95_button_condition95(button(req,0x4233f0),scv)==-1,"Constructing SCV movement callback visible");
 require95(c.eud95_button_condition95(button(0x428310,0x4233f0),scv)==1,"Constructing SCV Halt callback absent");scv->order_type=oldOrder;
 require95(c.eud95_button_condition95(button(0x428310,0x4233f0),scv)==-1,"Idle SCV Halt callback visible");
 // The callback chooses a race-specific placement order, independently of the
 // target unit's race. Exercise actual UI placement serialization for each.
 for(auto row:{std::pair<uint32_t,Orders>{0x423eb0,Orders::PlaceBuilding},{0x423c50,Orders::DroneStartBuild},{0x423dd0,Orders::PlaceProtossBuilding}}){
  select(scv);install(scv,{button(0x4282d0,row.first,unsigned(UnitTypes::Protoss_Pylon))});
  require95(c.run_command(0,0)&&c.pending_build_order96==int(row.second)&&c.pending_build->id==UnitTypes::Protoss_Pylon,"Build callback lost its authored race order");
  for(auto& tile:c.st.tiles)tile.explored&=~1u;
  bool placed=false;
  for(int y=128;y<c.game_st.map_height-128&&!placed;y+=32)for(int x=128;x<c.game_st.map_width-128&&!placed;x+=32){
   c.screen_pos={x-160,y-120};if(c.placement_valid(160,120)){c.place_pending(160,120);placed=true;}
  }
  require95(placed,"No native placement found for callback order test");bool found=false;
  for(size_t cursor=0;cursor<c.outgoing.size();){size_t length=c.outgoing[cursor]|size_t(c.outgoing[cursor+1])<<8;require95(length&&cursor+2+length<=c.outgoing.size(),"Malformed native callback command stream");
   if(c.outgoing[cursor+2]==12){require95(c.outgoing[cursor+3]==unsigned(row.second),"Serialized construction order followed target race rather than callback");found=true;}cursor+=2+length;}
  require95(found&&c.pending_build_order96==-1&&!c.pending_build,"Build callback placement did not clear its authored order");c.outgoing.clear();
 }
 select(scv);install(scv,{button(0x4282d0,0x424440),button(0x4282d0,0x459af0,228,0xffff),button(0x4282d0,0x4233f0,0,2)});
 require95(c.card.size()==1&&c.card[0].act==play_ui::C_MOVE,"Visible sentinel did not hide all later entries");
 install(scv,{button(0x428310,0x459af0,228,0xffff),button(0x4282d0,0x4233f0,0,2)});
 require95(c.card.size()==1&&c.card[0].act==play_ui::C_STOP,"Hidden sentinel did not advance to later entry");
 auto before=sync89();for(int i=0;i<10;++i)refresh(scv);require95(sync89()==before,"Custom callback rendering changed simulation state");
 std::cout<<"PASS "<<checks95<<" callback96 checks: real upgrade/research/Stim commands and costs, global in-progress hiding, worker cargo/construction, race-specific placement packets, hidden sentinel and pure UI\n";
}
#ifndef EUD_CALLBACKS96_NO_MAIN
int main(int argc,char** argv){try{require95(argc==3,"Usage: native-eud-callbacks96 CORE EUD_MAP");core89(argv[1]);callbacks96(argv[2]);close_game();return 0;}
catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<'\n';return 1;}}

#endif
