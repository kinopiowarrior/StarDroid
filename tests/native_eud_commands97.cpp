// Verified stock BUTTON edits, native Terran controls and name-only unit panels.
#define EUD_CALLBACKS96_NO_MAIN
#include "native_eud_callbacks96.cpp"
#undef EUD_CALLBACKS96_NO_MAIN

static void commands97(const std::string& map){
 load95(map);auto& c=*g_campaign;c.eud95_initialize();c.st.trigger_timer=1000000;
 auto spawn=[&](UnitTypes id,bool complete=true){const auto* type=c.get_unit_type(id);unit_t* unit=nullptr;
  for(int y=128;y<c.game_st.map_height-128&&!unit;y+=128)for(int x=128;x<c.game_st.map_width-128&&!unit;x+=128){xy p(x,y);if(!c.unit_type_can_fit_at(type,p))continue;bool occupied=false;for(auto* other:c.find_units({p-xy(100,100),p+xy(100,100)})){(void)other;occupied=true;break;}if(!occupied)unit=complete?c.create_initial_unit(type,p,0):c.create_unit(type,p,0);}
  require95(unit!=nullptr,"Cannot spawn native97 command fixture");return unit;};
 auto select=[&](unit_t* unit){c.clear_pending();c.menu=0;c.current_selection_clear();c.current_selection_add(unit);c.on_selection(false);c.outgoing.clear();};
 auto button=[](uint32_t req,uint32_t act,unsigned arg=0,unsigned pos=1){return campaign_ui::eud95_button{uint16_t(pos),0,req,act,uint16_t(arg),uint16_t(arg),0,0};};
 size_t reserve=(c.st.eud95.strings.size()-4096)&~3u;
 auto install=[&](unit_t* unit,std::initializer_list<campaign_ui::eud95_button> rows){
  uint32_t p=c.eud95_string_base+uint32_t(reserve);unsigned index=0;
  for(const auto& b:rows){uint32_t at=p+20*index++;c.eud95_write(at,uint32_t(b.position)|uint32_t(b.icon)<<16);c.eud95_write(at+4,b.requirement);c.eud95_write(at+8,b.action);c.eud95_write(at+12,uint32_t(b.req_arg)|uint32_t(b.act_arg)<<16);c.eud95_write(at+16,0);}
  unsigned id=c.eud95_native_buttonset95(unit);uint32_t meta=c.eud95_buttons_base+id*12;c.st.eud95.button_words.clear();c.eud95_write(meta,index);c.eud95_write(meta+4,p);c.card.clear();require95(c.custom_card95(unit),"97 custom card absent");};
 auto run=[&](play_ui::cmd_act action){require95(c.card.size()==1&&c.card[0].act==action&&c.card[0].enabled,"Wrong97 command or requirement state");require95(c.run_command(0,0),"97 native command not dispatched");apply_pending95();};
 auto* marine=spawn(UnitTypes::Terran_Marine);auto marineId=c.get_unit_id(marine);select(marine);auto clean=net_save();
 const uint32_t array=c.eud95_read(c.eud95_buttons_base+4),original=c.eud95_read(array);auto originalHash=sync89();
 c.eud95_write(array,0,0xffff0000u);require95(c.eud95_read(array)==(original&0xffffu),"Stock body masked write lost position or icon");
 require95(c.st.eud95.button_words.size()==1&&c.st.eud95.button_words.count(array),"Stock body edit was not canonical sparse state");c.eud95_validate_buttons95(c.st.eud95);
 c.card.clear();require95(c.custom_card95(marine)&&!c.card.empty()&&c.card[0].eud_icon95==0,"Stock body edit did not change real command card");require95(sync89()!=originalHash,"Stock body absent from shared state hash");
 require95(c.eud96_original_button_word96(array)==original,"Stock body edit changed shared immutable baseline");auto changed=net_save();
 for(int i=0;i<8;++i){auto h=sync89();c.refresh_card();require95(sync89()==h,"Derived stock byte cache changed simulation");}
 net_restore(clean);marine=c.get_unit(marineId);select(marine);c.card.clear();require95(!c.custom_card95(marine)&&c.eud95_read(array)==original,"Clean restore retained stock body override/cache");
 net_restore(changed);marine=c.get_unit(marineId);select(marine);c.card.clear();require95(c.custom_card95(marine)&&c.card[0].eud_icon95==0,"Saved stock body/cache did not restore");
 c.eud95_write(array,original);require95(c.st.eud95.button_words.empty(),"Original body restoration retained redundant overlay");
 c.eud95_write(array+8,0xdeadbeef);c.eud95_validate_buttons95(c.st.eud95);c.card.clear();require95(c.custom_card95(marine),"Raw unknown callback lost its card");bool rejected=false;try{c.run_command(0,0);}catch(const std::exception&){rejected=true;}require95(rejected,"Unsupported stock callback executed");c.eud95_write(array+8,c.eud96_original_button_word96(array+8));
 auto* scv=spawn(UnitTypes::Terran_SCV);auto* depot=spawn(UnitTypes::Terran_Supply_Depot);select(scv);install(scv,{button(0x4285e0,0x423bd0)});
 require95(c.run_command(0,0)&&c.targeting&&c.pending_targ==play_ui::T_REPAIR,"Repair callback did not enter native repair targeting");c.set_unit_hp(depot,fp8::integer(100));c.issue_target(depot->position);apply_pending95();require95(scv->order_type->id==Orders::Repair||scv->order_type->id==Orders::MoveToRepair,"Repair callback did not issue real repair order");
 scv->order_type=c.get_order_type(Orders::ConstructingBuilding);require95(c.eud95_button_condition95(button(0x4285e0,0x423bd0),scv)<0,"Constructing SCV retained Repair");
 scv->carrying_flags=1;require95(c.eud95_button_condition95(button(0x428560,0x423760),scv)<0,"Constructing SCV retained cargo return");scv->order_type=c.get_order_type(Orders::Guard);require95(c.eud95_button_condition95(button(0x428560,0x423760),scv)==1,"Idle loaded SCV lost cargo return");
 scv->carrying_flags=0;require95(c.eud95_button_condition95(button(0x4285a0,0x423b70),scv)==1,"Idle empty SCV lost Gather");
 auto* academy=spawn(UnitTypes::Terran_Academy);auto* bay=spawn(UnitTypes::Terran_Engineering_Bay);auto* cc=spawn(UnitTypes::Terran_Command_Center);
 c.st.current_minerals[0]=10000;c.st.current_gas[0]=10000;c.st.game->tech_available[0][TechTypes::Stim_Packs]=1;c.st.tech_researched[0][TechTypes::Stim_Packs]=0;
 select(academy);install(academy,{button(0x429500,0x423350,0)});int minerals=c.st.current_minerals[0];run(play_ui::C_RESEARCH);require95(c.unit_is_researching(academy),"97 research fixture did not start");
 install(academy,{button(0x4288e0,0x423330)});run(play_ui::C_CANCEL);require95(!c.unit_is_researching(academy)&&!c.player_is_researching(0,TechTypes::Stim_Packs)&&c.st.current_minerals[0]==minerals,"Research cancellation callback failed native cancellation/refund");
 c.st.upgrade_levels[0][UpgradeTypes::Terran_Infantry_Armor]=0;c.st.game->max_upgrade_levels[0][UpgradeTypes::Terran_Infantry_Armor]=3;
 select(bay);install(bay,{button(0x429450,0x423310,0)});minerals=c.st.current_minerals[0];run(play_ui::C_UPGRADE);install(bay,{button(0x428900,0x4232f0)});run(play_ui::C_CANCEL);
 require95(!c.unit_is_upgrading(bay)&&!c.player_is_upgrading(0,UpgradeTypes::Terran_Infantry_Armor)&&c.st.current_minerals[0]==minerals,"Upgrade cancellation callback failed native cancellation/refund");
 select(cc);install(cc,{button(0x4287d0,0x423230)});run(play_ui::C_LIFT);require95(cc->order_type->id==Orders::BuildingLiftoff,"Lift callback did not issue real liftoff order");
 for(int i=0;i<180&&c.u_grounded_building(cc);++i)c.state_functions::next_frame();require95(!c.u_grounded_building(cc),"Native liftoff did not leave ground");
 install(cc,{button(0x4283f0,0x423c30,106)});require95(c.run_command(0,0)&&c.pending_land&&c.pending_build==cc->unit_type,"Land callback lost its authored unit type/native placement");c.clear_pending();
 // The addon callback must always place an addon; it must never fall through
 // to ordinary Train when a custom argument is not marked as an addon.
 install(cc,{button(0x4282d0,0x423d10,107)});require95(c.run_command(0,0)&&c.pending_addon==c.get_unit_type(UnitTypes::Terran_Comsat_Station)&&c.pending_build==cc->unit_type,"Addon callback did not use native addon placement");c.clear_pending();
 install(cc,{button(0x4282d0,0x423d10,0)});require95(c.run_command(0,0)&&c.pending_addon==c.get_unit_type(UnitTypes::Terran_Marine)&&c.outgoing.empty(),"Addon callback incorrectly trained a non-addon argument");c.clear_pending();
 // The stock High Templar set copied by Tank Defense uses both the disabled
 // one-unit row and a distinct multi-selection merge action.
 auto* templar=spawn(UnitTypes::Protoss_High_Templar);auto* templar2=spawn(UnitTypes::Protoss_High_Templar);
 select(templar);install(templar,{button(0x4296b0,0x423210,68)});
 require95(c.card.size()==1&&!c.card[0].enabled,"Single Templar merge should be visible but disabled");
 require95(c.eud95_button_condition95(button(0x4296f0,0x4233f0,23),templar)<0,"Usable merge retained disabled placeholder row");
 c.current_selection_add(templar2);c.on_selection(false);install(templar,{button(0x4296b0,0x423210,68)});run(play_ui::C_ARCHON);
 require95(templar->order_type->id==Orders::ArchonWarp&&templar2->order_type->id==Orders::ArchonWarp,"Archon callback failed to issue native pair-merge orders");
 auto* hatchery=spawn(UnitTypes::Zerg_Hatchery);spawn(UnitTypes::Zerg_Spawning_Pool);
 c.st.game->unit_type_allowed[0][UnitTypes::Zerg_Lair]=true;select(hatchery);install(hatchery,{button(0x428e60,0x423860,132)});
 run(play_ui::C_MORPHBLDG);require95(hatchery->order_type->id==Orders::ZergBuildingMorph&&!hatchery->build_queue.empty()&&hatchery->build_queue.front()->id==UnitTypes::Zerg_Lair,"Building morph callback failed to queue the actual Lair morph");
 auto* tank=spawn(UnitTypes::Terran_Siege_Tank_Tank_Mode);
 c.st.game->tech_available[0][TechTypes::Tank_Siege_Mode]=1;c.st.tech_researched[0][TechTypes::Tank_Siege_Mode]=1;
 select(tank);install(tank,{button(0x4291c0,0x423450,5)});run(play_ui::C_SIEGE);
 require95(tank->order_type->id==Orders::Sieging,"Siege callback did not issue native siege order");
 for(int i=0;i<200&&(!c.unit_is(tank,UnitTypes::Terran_Siege_Tank_Siege_Mode)||tank->order_type->id==Orders::Sieging||c.u_iscript_nobrk(tank));++i)c.state_functions::next_frame();
 require95(c.unit_is(tank,UnitTypes::Terran_Siege_Tank_Siege_Mode),"Native tank did not complete sieging");
 require95(c.eud95_button_condition95(button(0x428860,0x424440),tank)<0,"Sieged tank retained TankMove");
 c.current_selection_add(marine);c.on_selection(false);
 require95(c.eud95_button_condition95(button(0x428da0,0x424440),tank)==1,"Mobile secondary unit lost mixed Move");
 require95(c.eud95_button_condition95(button(0x428860,0x424440),tank)<0,"TankMove ignored a sieged member");
 select(tank);install(tank,{button(0x429170,0x423470,5)});run(play_ui::C_UNSIEGE);require95(tank->order_type->id==Orders::Unsieging,"Unsiege callback did not issue native order");
 auto* transport=spawn(UnitTypes::Terran_Dropship);auto* passenger=spawn(UnitTypes::Terran_Marine);
 select(transport);install(transport,{button(0x428ff0,0x423b40)});require95(c.run_command(0,0)&&c.pending_targ==play_ui::T_LOAD,"Transport Load did not enter native targeting");
 c.issue_target(passenger->position);require95(c.outgoing.size()>2&&c.outgoing[c.outgoing.size()-2]==unsigned(Orders::PickupTransport),"Transport callback lost its native pickup order");apply_pending95();
 require95(c.eud95_button_condition95(button(0x428ea0,0x423b00),transport)<0,"Empty transport retained Unload");
 c.unit_load_target(transport,passenger);install(transport,{button(0x428ea0,0x423b00)});
 require95(c.run_command(0,0)&&c.pending_targ==play_ui::T_UNLOAD,"Loaded flying transport did not request unload destination");c.clear_pending();
 auto* bunker=spawn(UnitTypes::Terran_Bunker);auto* passenger2=spawn(UnitTypes::Terran_Marine);c.unit_load_target(bunker,passenger2);
 select(bunker);install(bunker,{button(0x428ea0,0x423b00)});run(play_ui::C_UNLOADALL);
 require95(bunker->order_type->id==Orders::Unload,"Bunker callback did not issue immediate native unload");
 select(marine);install(marine,{button(0x428ed0,0x4242c0)});auto towerToken=c.command_token(c.card[0]);
 require95(c.run_command(0,0)&&c.pending_tower_attack97,"Tower callback lost fixed attack orders");c.issue_target(scv->position);
 require95(c.outgoing.size()>2&&c.outgoing[c.outgoing.size()-2]==unsigned(Orders::TowerAttack),"Tower callback became ordinary AttackDefault");c.outgoing.clear();
 c.issue_target(xy(2900,2900));require95(c.outgoing.size()>2&&c.outgoing[c.outgoing.size()-2]==unsigned(Orders::TowerGuard),"Tower empty-ground command became mobile attack-move");c.outgoing.clear();
 install(marine,{button(0x4282d0,0x424380)});require95(c.command_token(c.card[0])!=towerToken,"Tower attack variant absent from command identity");c.run_command(0,0);require95(!c.pending_tower_attack97,"Ordinary attack retained tower target policy");
 auto* larvaParent=spawn(UnitTypes::Zerg_Hatchery);auto* larva=c.create_initial_unit(c.get_unit_type(UnitTypes::Zerg_Larva),larvaParent->position+xy(64,64),0);
 require95(larva!=nullptr,"Could not create linked larva fixture");larva->connected_unit=larvaParent;select(larvaParent);install(larvaParent,{button(0x4282d0,0x423930)});
 c.original_larvae_selection=false;require95(c.run_command(0,0)&&std::find(c.current_selection.begin(),c.current_selection.end(),c.get_unit_id(larva))!=c.current_selection.end(),"Authored larva callback did not select its actual linked larva");
 for(auto id:c.current_selection){auto* selected=c.get_unit(id);require95(selected&&c.unit_is(selected,UnitTypes::Zerg_Larva)&&selected->connected_unit==larvaParent,"Select Larvae included unrelated units");}
 // These inherited stock rows were absent from the old explicit-pointer
 // dump: unit morph, the Ghost nuclear cursor, Medic Heal and battery recharge.
 spawn(UnitTypes::Zerg_Overlord);select(larva);install(larva,{button(0x428e60,0x423790,41)});run(play_ui::C_MORPH);
 require95(larva->order_type->id==Orders::ZergUnitMorph&&!larva->build_queue.empty()&&larva->build_queue.front()->id==UnitTypes::Zerg_Drone,"Unit-morph callback did not issue the native Drone morph");
 auto* medic=spawn(UnitTypes::Terran_Medic);c.st.game->tech_available[0][TechTypes::Healing]=1;c.set_unit_hp(marine,fp8::integer(20));
 select(medic);install(medic,{button(0x4294e0,0x4239e0,34)});require95(c.run_command(0,0)&&c.pending_spell_order==Orders::HealMove,"Medic Heal callback did not use HealMove");c.issue_target(marine->position);apply_pending95();
 require95(medic->order_type->id==Orders::HealMove,"Medic Heal callback did not reach native command processing");
 auto* ghost=spawn(UnitTypes::Terran_Ghost);auto* silo=spawn(UnitTypes::Terran_Nuclear_Silo);select(ghost);install(ghost,{button(0x428810,0x423a40)});
 require95(c.card.size()==1&&!c.card[0].enabled,"Ghost without missile should keep disabled Nuclear Strike");silo->building.silo.ready=true;install(ghost,{button(0x428810,0x423a40)});
 require95(c.run_command(0,0)&&c.pending_spell_order==Orders::NukePaint,"Nuclear callback did not use native targeting order");silo->building.silo.ready=false;c.clear_pending();
 auto* battery=spawn(UnitTypes::Protoss_Shield_Battery);c.u_unset_status_flag(battery,unit_t::status_flag_disabled);select(battery);install(battery,{button(0x428440,0x423aa0)});
 require95(c.run_command(0,0)&&c.pending_spell_order==Orders::RechargeShieldsBattery,"Shield recharge callback lost native target order");battery->lockdown_timer=1;require95(c.eud95_button_condition95(button(0x428440,0x423aa0),battery)<0,"Disabled battery retained Recharge");battery->lockdown_timer=0;c.clear_pending();
 // The native fighter packet takes no target ID. Each selected producer
 // chooses its actual fighter, and ordinary costs/queue limits still apply.
 auto* carrier=spawn(UnitTypes::Protoss_Carrier);auto* carrier2=spawn(UnitTypes::Protoss_Carrier);auto* reaver=spawn(UnitTypes::Protoss_Reaver);
 for(auto id:{UnitTypes::Protoss_Interceptor,UnitTypes::Protoss_Scarab})c.st.game->unit_type_allowed[0][id]=true;
 select(carrier);install(carrier,{button(0x428e00,0x423390,73)});minerals=c.st.current_minerals[0];run(play_ui::C_FIGHTER);
 require95(carrier->build_queue.size()==1&&carrier->build_queue.front()->id==UnitTypes::Protoss_Interceptor&&c.st.current_minerals[0]==minerals-c.get_unit_type(UnitTypes::Protoss_Interceptor)->mineral_cost,"Fighter callback failed native Interceptor production/cost");
 select(reaver);install(reaver,{button(0x428e00,0x423390,85)});minerals=c.st.current_minerals[0];run(play_ui::C_FIGHTER);
 require95(reaver->build_queue.size()==1&&reaver->build_queue.front()->id==UnitTypes::Protoss_Scarab&&c.st.current_minerals[0]==minerals-c.get_unit_type(UnitTypes::Protoss_Scarab)->mineral_cost,"Fighter callback failed native Scarab production/cost");
 select(carrier);for(int i=carrier->build_queue.size();i<5;++i)carrier->build_queue.push_back(c.get_unit_type(UnitTypes::Protoss_Interceptor));
 c.current_selection_add(carrier2);require95(c.eud95_button_condition95(button(0x428e00,0x423390,73),carrier)==1,"Full leading Carrier hid available secondary producer");
 c.current_selection_add(reaver);require95(c.eud95_button_condition95(button(0x428e00,0x423390,73),carrier)<0,"Mixed producer types retained fighter button");
 carrier->build_queue.resize(1);
 // Disabled is a nonzero retail result: it stops the subunit callback's
 // search even if a later matching producer would pass its prerequisites.
 auto originalRequirements=c.st.eud95.requirement_words;auto kind=c.eud95_requirement_kind(0);uint32_t where=0x515180;
 auto put16=[&](uint32_t at,uint16_t value){require95(c.eud95_write_requirement_word95(at&~3u,uint32_t(value)<<(8*(at&3)),65535u<<(8*(at&3))),"Cannot install controlled subunit requirement");};
 put16(kind.offsets+2*73,uint16_t((where-kind.base)/2));put16(where,0xff26);put16(where+2,0xffff);
 select(carrier);c.current_selection_add(carrier2);c.u_set_status_flag(carrier2,unit_t::status_flag_burrowed);
 require95(c.eud97_button_build_state97(carrier2,73,0)==1&&c.eud95_button_condition95(button(0x428e00,0x423390,73),carrier)==0,"Subunit callback replaced first disabled result with later enabled result");
 c.u_unset_status_flag(carrier2,unit_t::status_flag_burrowed);c.st.eud95.requirement_words=originalRequirements;
 // Zerg menus inspect their own exact native target lists. Disabled child
 // requirements keep the menu; burrow, mixed selection and unavailable
 // children hide it. A child from the other menu cannot leak visibility.
 auto* drone=spawn(UnitTypes::Zerg_Drone);select(drone);
 for(auto req:{0x428c30u,0x428cb0u}){
  const std::vector<unsigned> targets=req==0x428c30?std::vector<unsigned>{134,141,138,140,136}:std::vector<unsigned>{131,143,149,142,139,135};
  std::vector<bool> allowed;for(unsigned id:targets){allowed.push_back(c.game_st.unit_type_allowed[0][UnitTypes(id)]);c.st.game->unit_type_allowed[0][UnitTypes(id)]=false;}
  require95(c.eud95_button_condition95(button(req,0x423180),drone)<0,"Zerg menu retained unavailable child set");
  for(unsigned id:targets){c.st.game->unit_type_allowed[0][UnitTypes(id)]=true;require95(c.eud95_button_condition95(button(req,0x423180),drone)==1,"Exact Zerg target failed to expose its menu");c.st.game->unit_type_allowed[0][UnitTypes(id)]=false;}
  for(size_t i=0;i<targets.size();++i)c.st.game->unit_type_allowed[0][UnitTypes(targets[i])]=allowed[i];
  c.u_set_status_flag(drone,unit_t::status_flag_burrowed);require95(c.eud95_button_condition95(button(req,0x423180),drone)<0,"Burrowed Drone retained build menu");c.u_unset_status_flag(drone,unit_t::status_flag_burrowed);
  c.current_selection_add(marine);require95(c.eud95_button_condition95(button(req,0x423180),drone)<0,"Mixed selection retained Zerg build menu");select(drone);
 }
 // CancelConstruction and CancelMorph remain distinct native packets and
 // apply the existing partial/full refunds to genuine unfinished units.
 auto* unfinished=spawn(UnitTypes::Terran_Supply_Depot,false);select(unfinished);install(unfinished,{button(0x4284e0,0x423430)});minerals=c.st.current_minerals[0];run(play_ui::C_CANCEL);
 require95(c.unit_dying(unfinished)&&c.st.current_minerals[0]==minerals+unfinished->unit_type->mineral_cost*3/4,"Construction cancel failed native destruction/partial refund");
 select(depot);require95(c.eud95_button_condition95(button(0x4284e0,0x423430),depot)<0,"Completed building retained construction cancel");
 auto* larvaCancel=c.create_initial_unit(c.get_unit_type(UnitTypes::Zerg_Larva),larvaParent->position+xy(-64,64),0);require95(larvaCancel!=nullptr,"Cannot create cancellation Larva");larvaCancel->connected_unit=larvaParent;
 select(larvaCancel);install(larvaCancel,{button(0x428e60,0x423790,41)});run(play_ui::C_MORPH);
 for(int i=0;i<64&&!c.unit_is(larvaCancel,UnitTypes::Zerg_Egg);++i)c.state_functions::next_frame();require95(c.unit_is(larvaCancel,UnitTypes::Zerg_Egg)&&!c.u_completed(larvaCancel),"Native morph did not create unfinished Egg");
 select(larvaCancel);install(larvaCancel,{button(0x4284e0,0x423410)});minerals=c.st.current_minerals[0];run(play_ui::C_CANCEL);
 require95(c.unit_dying(larvaCancel)&&c.st.current_minerals[0]==minerals+c.get_unit_type(UnitTypes::Zerg_Drone)->mineral_cost,"Morph cancel failed native Egg cancellation/full refund");
 // Controlled active-guidance link exercises the real cancellation handler;
 // this is not a claimed complete missile-launch playthrough.
 auto* missile=spawn(UnitTypes::Terran_Nuclear_Missile);ghost->connected_unit=missile;missile->connected_unit=ghost;select(ghost);install(ghost,{button(0x4282d0,0x4231d0)});run(play_ui::C_CANCEL);
 require95(!ghost->connected_unit&&!missile->connected_unit,"Nuclear cancel failed to detach real native guidance links");
 // Exact local callbacks must never become Stop or cancel a simulation task.
 select(marine);c.targeting=false;c.clear_pending();
 for(uint32_t action:{0x423180u,0x429770u,0x429780u}){
  install(marine,{button(0x4282d0,action)});auto hash=sync89();auto order=marine->order_type;int token=c.command_token(c.card[0]);
  require95(c.run_command(0,0)&&c.outgoing.empty()&&sync89()==hash&&marine->order_type==order,"Idle local callback emitted a command or changed simulation");
  c.start_target(play_ui::T_ATTACK);install(marine,{button(0x4282d0,action)});c.run_command(0,0);
  require95(c.targeting==(action!=0x429770u)&&c.outgoing.empty(),"Local cancel affected wrong targeting mode");c.targeting=false;c.clear_pending();
  c.pending_build=c.get_unit_type(UnitTypes::Terran_Supply_Depot);c.pending_build_order96=int(Orders::PlaceBuilding);install(marine,{button(0x4282d0,action)});c.run_command(0,0);
  require95(bool(c.pending_build)==(action!=0x429780u)&&c.outgoing.empty(),"Local cancel affected wrong building placement mode");c.clear_pending();
  for(uint32_t other:{0x423180u,0x429770u,0x429780u})if(other!=action){install(marine,{button(0x4282d0,other)});require95(c.command_token(c.card[0])!=token,"Local callback identity missing from command token");}
 }
 // Entry91's ID is metadata, not a callback or a replacement unit type.
 while(c.st.current_frame%4)c.state_functions::next_frame();
 const uint32_t meta91=0x5193a0+91*12;auto beforeId=net_save();c.eud95_write(meta91,76);
 require95(c.eud95_read(meta91)==76&&c.eud95_read(meta91+4)==0x424500,"Authored unit-info ID corrupted callback fields");auto afterId=net_save();
 net_restore(beforeId);require95(c.eud95_read(meta91)==0,"Unit-info metadata did not rewind");
 net_restore(afterId);require95(c.eud95_read(meta91)==76,"Unit-info metadata did not round-trip");marine=c.get_unit(marineId);
 // Actual maps use this pair on Beacon195 and MineralCluster218. Exercise the
 // actual units, then a Marine to verify health/status/wireframe suppression.
 for(unsigned id:{195u,218u,0u}){
  auto* u=id==0?marine:spawn(UnitTypes(id));select(u);uint32_t address=0x5193a0+id*12;c.st.eud95.button_words.clear();
  c.eud95_write(address+4,0x424500);c.eud95_write(address+8,0x425ee0);require95(c.eud96_unit_panel96(u)==3,"Name-only callback not mapped");
  c.refresh_card();require95(c.card_text.find(c.unit_name(u->unit_type->id))==0&&c.card_text.find("HP ")==a_string::npos,"Name-only panel lost name or kept health");
  require95(std::string(c.unit_details()).empty()&&std::string(c.build_status()).empty()&&std::string(c.cargo_status()).empty(),"Name-only panel retained details/progress/cargo");
  auto* pixels=c.render_wireframe(0);require95(pixels&&std::all_of(pixels,pixels+64*64*4,[](uint8_t v){return v==0;}),"Name-only panel did not clear old wireframe bitmap");
 }
 std::cout<<"PASS "<<checks95<<" EUD commands97 checks: persistent stock body edits/cache/save, native repair/lift/cancellation, addon placement identity, name-only Beacon/Crystal/Marine panels\n";
}
#ifndef EUD_COMMANDS97_NO_MAIN
int main(int argc,char** argv){try{require95(argc==3,"Usage: native-eud-commands97 CORE EUD_MAP");core89(argv[1]);callbacks96(argv[2]);commands97(argv[2]);close_game();return 0;}
catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<'\n';return 1;}}

#endif
