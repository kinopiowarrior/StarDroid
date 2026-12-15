// Actual command-card construction against scenario availability, including all
// stock campaign CHKs. Does not simulate or claim a campaign playthrough.
#define main campaign_buttons_baseline89_main
#include "native_ums_integration89.cpp"
#undef main
using U114=UnitTypes;
using T114=TechTypes;
using A114=play_ui;
static int cards114=0,entries114=0;
static void select114(unit_t* u) {g_ui->menu=0;g_ui->current_selection.clear();g_ui->current_selection.push_back(g_ui->get_unit_id(u));}
static unit_t* add114(UnitTypes id) {
 auto* u=g_ui->create_completed_unit(g_ui->get_unit_type(id),xy(256,256),g_ui->my_player);
 need89(u!=nullptr,"Cannot create command-card fixture unit");
 if(g_ui->ut_building(u))g_ui->u_set_status_flag(u,unit_t::status_flag_grounded_building);
 // A test producer need not be placed on valid terrain, but must be completed,
 // powered and attached, exactly like a functioning player-owned producer.
 g_ui->u_unset_status_flag(u,unit_t::status_flag_disabled);
 if(g_ui->ut_addon(u)) {
  auto parent=play_ui::bw_addon_parent(id);need89(parent!=UnitTypes::None,"Addon lacks parent");
  auto* p=g_ui->create_completed_unit(g_ui->get_unit_type(parent),xy(96,256),u->owner);
  need89(p!=nullptr,"Cannot create addon parent");p->building.addon=u;u->connected_unit=p;
 }
 return u;
}
static const play_ui::cmd_t* command114(play_ui::cmd_act act,UnitTypes type=UnitTypes::None,TechTypes tech=TechTypes::None) {
 for(const auto& c:g_ui->card)if(c.act==act&&(type==UnitTypes::None||c.ut==type)&&(tech==TechTypes::None||c.tech==tech))return &c;
 return nullptr;
}
static void refresh114(unit_t* u,int menu=0) {select114(u);g_ui->menu=menu;g_ui->refresh_card();++cards114;entries114+=g_ui->card.size();}
static void semantics114(const std::string& path) {
 close_game();open_archive(3,path);int races[]={1,1,1,1,1,1,1,1},controllers[]={1,2,0,0,0,0,0,0};configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true);game_load_functions rules(g_ui->st);using U=UnitTypes;using T=TechTypes;using A=play_ui;
 struct Case {U caster;T tech;A::cmd_act act;U product;};
 const Case cases[]={
  {U::Terran_Marine,T::Stim_Packs,A::C_STIM,U::None},
  {U::Terran_Siege_Tank_Tank_Mode,T::Tank_Siege_Mode,A::C_SIEGE,U::None},
  {U::Protoss_High_Templar,T::Archon_Warp,A::C_ARCHON,U::Protoss_Archon},
  {U::Protoss_Dark_Templar,T::Dark_Archon_Meld,A::C_DARCHON,U::Protoss_Dark_Archon},
  {U::Terran_Ghost,T::Lockdown,A::C_SPELL,U::None},
  {U::Protoss_High_Templar,T::Psionic_Storm,A::C_SPELL,U::None},
  {U::Terran_Wraith,T::Cloaking_Field,A::C_CLOAK,U::None},
  {U::Zerg_Hydralisk,T::Burrowing,A::C_BURROW,U::None}};
 for(auto c:cases){
  auto* u=add114(c.caster);auto owner=u->owner;
  if(c.product!=U::None)rules.game_st.unit_type_allowed[owner][c.product]=true;
  rules.game_st.tech_available[owner][c.tech]=false;g_ui->st.tech_researched[owner][c.tech]=true;
  refresh114(u);need89(!command114(c.act,c.product,c.act==A::C_SPELL?c.tech:T::None),"Forbidden technology still has a command button");
  rules.game_st.tech_available[owner][c.tech]=true;g_ui->st.tech_researched[owner][c.tech]=false;
  refresh114(u);auto* button=command114(c.act,c.product,c.act==A::C_SPELL?c.tech:T::None);
  need89(button!=nullptr,"Allowed unresearched command disappeared");need89(!button->enabled,"Unresearched or missing-pair command unexpectedly enabled");
  if(c.product!=U::None){
   rules.game_st.unit_type_allowed[owner][c.product]=false;
   refresh114(u);
   auto* solo=command114(c.act,c.product);
   need89(solo&&!solo->enabled,"Solo Templar lost its disabled merge when the result unit was prohibited");
   auto* partner=add114(c.caster);
   g_ui->current_selection_add(partner);
   g_ui->refresh_card();
   auto* pair=command114(c.act,c.product);
   need89(pair&&pair->enabled,"Paired Templar lost the permitted merge when the result unit was prohibited");
   rules.game_st.unit_type_allowed[owner][c.product]=true;
  }
  // Explicit EUD button conditions remain authoritative.
  A::cmd_t authored{'x',"Authored",c.act,c.product,false,c.tech};authored.eud_slot95=0;
  rules.game_st.tech_available[owner][c.tech]=false;
  need89(g_ui->scenario_command_visible114(u,authored),"Authored EUD button was overridden");
 }
 struct WorkerMenus {U worker, basic, advanced;};
 for(auto c:{WorkerMenus{U::Terran_SCV,U::Terran_Academy,U::Terran_Science_Facility},
             WorkerMenus{U::Zerg_Drone,U::Zerg_Hydralisk_Den,U::Zerg_Defiler_Mound},
             WorkerMenus{U::Protoss_Probe,U::Protoss_Shield_Battery,U::Protoss_Arbiter_Tribunal}}){
  auto* worker=add114(c.worker);
  auto& allowed=rules.game_st.unit_type_allowed[worker->owner];
  const auto saved=allowed;
  for(auto& entry:allowed)entry=false;
  refresh114(worker);
  need89(!command114(A::C_BUILDMENU)&&!command114(A::C_ADVMENU),"Worker exposes empty construction menus");
  allowed[c.basic]=true;refresh114(worker);
  need89(command114(A::C_BUILDMENU)&&!command114(A::C_ADVMENU),"Permitted basic building lost its construction menu");
  allowed[c.basic]=false;allowed[c.advanced]=true;refresh114(worker);
  need89(!command114(A::C_BUILDMENU)&&command114(A::C_ADVMENU),"Permitted advanced building lost its construction menu");
  allowed=saved;
 }
 for(U unit:{U::Protoss_Interceptor,U::Protoss_Scarab,U::Zerg_Nydus_Canal}){
  U caster=unit==U::Protoss_Interceptor?U::Protoss_Carrier:unit==U::Protoss_Scarab?U::Protoss_Reaver:unit;
  auto* u=add114(caster);auto act=unit==U::Zerg_Nydus_Canal?A::C_NYDUS:A::C_FIGHTER;
  rules.game_st.unit_type_allowed[u->owner][unit]=false;refresh114(u);need89(!command114(act,unit),"Forbidden ammunition or exit visible");
  rules.game_st.unit_type_allowed[u->owner][unit]=true;refresh114(u);need89(command114(act,unit),"Allowed ammunition or exit hidden");
 }
 auto* hydra=add114(U::Zerg_Hydralisk);rules.game_st.unit_type_allowed[hydra->owner][U::Zerg_Lurker]=true;
 rules.game_st.tech_available[hydra->owner][T::Lurker_Aspect]=false;g_ui->st.tech_researched[hydra->owner][T::Lurker_Aspect]=false;
 refresh114(hydra);need89(!command114(A::C_MORPH,U::Zerg_Lurker),"Unavailable Lurker Aspect still offers grey morph");
 rules.game_st.tech_available[hydra->owner][T::Lurker_Aspect]=true;refresh114(hydra);need89(command114(A::C_MORPH,U::Zerg_Lurker)&&!command114(A::C_MORPH,U::Zerg_Lurker)->enabled,"Allowed unresearched Lurker morph not grey");
 rules.game_st.tech_available[hydra->owner][T::Lurker_Aspect]=false;g_ui->st.tech_researched[hydra->owner][T::Lurker_Aspect]=true;
 refresh114(hydra);need89(command114(A::C_MORPH,U::Zerg_Lurker)&&command114(A::C_MORPH,U::Zerg_Lurker)->enabled,"Already granted Lurker Aspect lost morphing");
 auto* dt=add114(U::Protoss_Dark_Templar);auto* dt2=add114(U::Protoss_Dark_Templar);rules.game_st.tech_available[dt->owner][T::Dark_Archon_Meld]=true;
 select114(dt);g_ui->current_selection.push_back(g_ui->get_unit_id(dt2));g_ui->refresh_card();need89(command114(A::C_DARCHON,U::Protoss_Dark_Archon)&&command114(A::C_DARCHON,U::Protoss_Dark_Archon)->enabled,"Available Dark Archon pair not enabled");
 for(auto id:{U::Terran_Siege_Tank_Siege_Mode,U::Hero_Edmund_Duke_Siege_Mode}){
  auto* siege=add114(id);
  rules.game_st.tech_available[siege->owner][T::Tank_Siege_Mode]=false;
  refresh114(siege);
  need89(!command114(A::C_SIEGE)&&!command114(A::C_UNSIEGE),"Preplaced tank exposed a forbidden mode switch");
  rules.game_st.tech_available[siege->owner][T::Tank_Siege_Mode]=true;
  g_ui->st.tech_researched[siege->owner][T::Tank_Siege_Mode]=false;
  refresh114(siege);
  if(id==U::Terran_Siege_Tank_Siege_Mode)
   need89(command114(A::C_SIEGE)&&!command114(A::C_SIEGE)->enabled&&!command114(A::C_UNSIEGE),"Unresearched deployed tank lost its grey Siege Mode");
  else need89(command114(A::C_UNSIEGE)&&command114(A::C_UNSIEGE)->enabled,"Duke lost innate Tank Mode");
  g_ui->st.tech_researched[siege->owner][T::Tank_Siege_Mode]=true;
  refresh114(siege);
  need89(command114(A::C_UNSIEGE)&&!command114(A::C_SIEGE)&&!command114(A::C_MOVE)&&!command114(A::C_HOLD)
         &&!command114(A::C_PATROL)&&command114(A::C_STOP)&&command114(A::C_ATTACK),"Deployed tank movement or mode commands differ");
 }
 auto* ghost=add114(U::Terran_Ghost);
 rules.game_st.unit_type_allowed[ghost->owner][U::Terran_Nuclear_Missile]=false;
 refresh114(ghost);
 auto nuclearStrike=[](const A::cmd_t& c){return c.act==A::C_SPELL&&c.tech==T::None;};
 auto strike=std::find_if(g_ui->card.begin(),g_ui->card.end(),nuclearStrike);
 need89(strike!=g_ui->card.end()&&!strike->enabled,"Ghost missing its disabled Nuclear Strike when the map prohibits nuclear production");
 auto* silo=add114(U::Terran_Nuclear_Silo);auto* missile=add114(U::Terran_Nuclear_Missile);silo->building.silo.ready=true;silo->building.silo.nuke=missile;
 refresh114(ghost);
 strike=std::find_if(g_ui->card.begin(),g_ui->card.end(),nuclearStrike);
 need89(strike!=g_ui->card.end()&&strike->enabled,"Pre-supplied nuclear missile became unusable when production was prohibited");
 auto* barracks=add114(U::Terran_Barracks);rules.game_st.unit_type_allowed[barracks->owner][U::Terran_Firebat]=true;refresh114(barracks);need89(command114(A::C_TRAIN,U::Terran_Firebat)&&!command114(A::C_TRAIN,U::Terran_Firebat)->enabled,"Allowed missing-Academy Firebat hidden");
 rules.game_st.unit_type_allowed[barracks->owner][U::Terran_Firebat]=false;refresh114(barracks);need89(!command114(A::C_TRAIN,U::Terran_Firebat),"PUNI restriction bypassed on production");
 auto* academy=add114(U::Terran_Academy);rules.game_st.tech_available[academy->owner][T::Stim_Packs]=false;g_ui->st.tech_researched[academy->owner][T::Stim_Packs]=false;refresh114(academy);need89(!command114(A::C_RESEARCH,U::None,T::Stim_Packs),"Forbidden research visible");
 rules.game_st.tech_available[academy->owner][T::Stim_Packs]=true;refresh114(academy);need89(command114(A::C_RESEARCH,U::None,T::Stim_Packs),"Allowed research absent");
 auto* engineering=add114(U::Terran_Engineering_Bay);rules.game_st.max_upgrade_levels[engineering->owner][UpgradeTypes::Terran_Infantry_Weapons]=0;refresh114(engineering);need89(std::none_of(g_ui->card.begin(),g_ui->card.end(),[](const A::cmd_t&c){return c.act==A::C_UPGRADE&&c.upg==UpgradeTypes::Terran_Infantry_Weapons;}),"Forbidden upgrade visible");
 std::cout<<"PASS semantic availability, retained grey prerequisite states, EUD authored entries and reverse actions\n";
}
static void verify_card114(unit_t* u){
 using U=UnitTypes;using T=TechTypes;using A=play_ui;int owner=u->owner;
 for(auto& c:g_ui->card){
  if(c.eud_slot95>=0)continue;
  bool product=c.act==A::C_BUILD||c.act==A::C_TRAIN||c.act==A::C_MORPH||c.act==A::C_MORPHBLDG||c.act==A::C_FIGHTER||c.act==A::C_NYDUS;
  if(product&&c.ut!=U::None)need89(g_ui->game_st.unit_type_allowed[owner][c.ut],"Campaign command exposes forbidden unit");
  if(c.tech!=T::None)need89(g_ui->player_tech_available(owner,c.tech),"Campaign command exposes forbidden tech");
  if(c.act==A::C_STIM)need89(g_ui->player_tech_available(owner,T::Stim_Packs),"Campaign Stim bypasses tech restriction");
  if(c.act==A::C_SIEGE)need89(g_ui->player_tech_available(owner,T::Tank_Siege_Mode),"Campaign Siege bypasses tech restriction");
  if(c.act==A::C_ARCHON)need89(g_ui->player_tech_available(owner,T::Archon_Warp),"Campaign Archon bypasses tech restriction");
  if(c.act==A::C_DARCHON)need89(g_ui->player_tech_available(owner,T::Dark_Archon_Meld),"Campaign Dark Archon bypasses tech restriction");
  if(c.act==A::C_UPGRADE)need89(g_ui->player_upgrade_level(owner,c.upg)<g_ui->player_max_upgrade_level(owner,c.upg),"Campaign upgrade exceeds authored limit");
 }
}
static void campaigns114(const std::string& directory){
 using U=UnitTypes;using T=TechTypes;using A=play_ui;
 int missions=0;
 for(const auto& m:web_campaigns){
  close_game();open_archive(3,directory+(m.expansion?"/BroodWar.mpq":"/StarCraft.mpq"));openbw_init_campaign(640,480,m.code);
  need89(g_campaign&&g_campaign->presentation_mission==m.code&&g_ui->my_player==m.player,"Wrong campaign initialization");
  std::set<int> types;
  for(auto* u:ptr(g_ui->st.player_units[m.player]))if(!g_ui->unit_dying(u)&&!g_ui->ut_turret(u)){
   types.insert(int(u->unit_type->id));refresh114(u);verify_card114(u);
   if(g_ui->ut_worker(u)){refresh114(u,1);verify_card114(u);refresh114(u,2);verify_card114(u);}
  }
  // Probe every ordinary producer and caster with this mission's actual loaded
  // rules, including units not initially on screen. No rules are changed.
  for(int id=0;id<228;id++){
   U type=U(id);auto* ut=g_ui->get_unit_type(type);
   if(!A::bw_train_key(type)&&!A::bw_build_key(type)&&type!=U::Zerg_Larva&&type!=U::Protoss_Archon&&type!=U::Protoss_Dark_Archon&&type!=U::Terran_Siege_Tank_Siege_Mode&&type!=U::Zerg_Infested_Command_Center)continue;
   if(types.count(id))continue;
   auto* u=add114(type);refresh114(u);verify_card114(u);
   if(g_ui->ut_worker(u)){refresh114(u,1);verify_card114(u);refresh114(u,2);verify_card114(u);}
  }
  auto* dt=add114(U::Protoss_Dark_Templar);refresh114(dt);
  bool should_show=g_ui->player_tech_available(m.player,T::Dark_Archon_Meld);
  need89(bool(command114(A::C_DARCHON,U::Protoss_Dark_Archon))==should_show,"Dark Archon button differs from actual mission restrictions");
  std::cout<<"MISSION "<<m.code<<" darkArchon="<<should_show<<" cards="<<cards114<<" checks="<<checks89<<"\n";
  ++missions;
 }
 need89(missions==64,"Did not check every stock mission");
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need89(argc==4,"Usage: campaign-buttons114 CORE_DATA FIXTURE CAMPAIGN_DATA");core89(argv[1]);
 semantics114(argv[2]);campaigns114(argv[3]);close_game();
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks89<<",\"cards\":"<<cards114<<",\"entries\":"<<entries114<<",\"missions\":64,\"engineVersion\":"<<native_replay::ENGINE<<",\"fullPlaythrough\":false}\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
