// Test the separate map repair through real movement/card commands. Blocked
// return placement is an explicit adverse-state fixture, never shipped map data.
#define main retained_ums89_main
#include "native_ums_integration89.cpp"
#undef main
#include <algorithm>

static unit_t* token117(uint32_t id=0) {
 for(auto* u:ptr(g_ui->st.player_units[0]))
  if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,UnitTypes::Zerg_Drone)&&
     (id?g_ui->get_unit_id(u).raw_value==id:g_ui->u_invincible(u)&&u->position==xy(2512,3312)))return u;
 return nullptr;
}
static unit_t* unit117(uint32_t id) {
 for(int p=0;p<12;++p)for(auto*u:ptr(g_ui->st.player_units[p]))if(!g_ui->unit_dying(u)&&g_ui->get_unit_id(u).raw_value==id)return u;
 return nullptr;
}
static std::string text117() {
 std::string out;const auto& bytes=g_ui->st.eud95.text_bytes96[0];
 for(int row=0;row<13;++row){const auto* p=bytes.data()+row*218;for(size_t i=0;i<218&&p[i];++i)if(p[i]>=32)out+=char(p[i]);out+='\n';}return out;
}
static void move117(unit_t* u,xy pos) {
 need89(u,"Missing original Token");const uint32_t id=g_ui->get_unit_id(u).raw_value;
 g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,pos,0,false);
 std::cout<<"MOVE frame="<<g_ui->st.current_frame<<" id="<<id<<" target="<<pos.x<<","<<pos.y<<"\n";
}
static void card117() {
 unit_t* control=nullptr;for(auto*u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,UnitTypes::Protoss_Reaver)&&u->position==xy(1760,1536))control=u;
 need89(control&&!g_ui->us_hidden(control),"Main card control missing");auto& c=*g_ui;c.current_selection_clear();c.current_selection_add(control);c.menu=0;c.refresh_card();
 int slot=-1;for(unsigned i=0;i<c.card.size();++i)if(c.card[i].act==play_ui::C_FIGHTER){need89(c.card[i].enabled,"Main card button disabled");slot=i;}
 need89(slot>=0&&c.run_command(0,slot),"Main card input rejected");std::cout<<"MAIN_CARD frame="<<c.st.current_frame<<"\n";
}
static void dump117() {
 auto& c=*g_campaign;for(int index:{112,113,114,115}){const uint32_t at=0x10000000u+2408u*index;std::cout<<"TRIGGER index="<<index<<" flags="<<c.eud95_read(at+2376)<<"\n";
  for(int i=0;i<16;++i){const auto v=c.eud95_decode_condition(at+8+i*20);if(!v.type)break;std::cout<<" C "<<i<<" loc="<<v.location<<" group="<<v.group<<" count="<<v.count_n<<" unit="<<v.unit_id<<" comp="<<v.num_n<<" type="<<v.type<<" extra="<<v.extra_n<<" flags="<<v.flags<<"\n";}
  for(int i=0;i<8;++i){const auto v=c.eud95_decode_action(at+328+i*32);if(!v.type)break;std::cout<<" A "<<i<<" loc="<<v.location<<" string="<<v.string_index<<" group="<<v.group_n<<" dest="<<v.group2_n<<" unit="<<v.extra_n<<" type="<<v.type<<" count="<<v.num_n<<" flags="<<v.flags<<"\n";}
 }
 for(int index:{13,38,64,114,156,171,180}){const auto& a=c.st.locations[index-1].area;std::cout<<"LOCATION "<<index<<" "<<a.from.x<<","<<a.from.y<<" "<<a.to.x<<","<<a.to.y<<"\n";}
}
static uint64_t gameplay117() {
 std::vector<uint8_t> bytes;auto& s=g_ui->st;native_save::Codec c(false,bytes,s);
 c.fields(s.current_minerals,s.current_gas,s.lcg_rand_state,g_campaign->deaths,g_campaign->scores,g_campaign->switches,g_campaign->kills);
 for(int p=0;p<12;++p)for(auto*u:ptr(s.player_units[p]))if(!g_ui->unit_dying(u)){
  auto id=g_ui->get_unit_id(u).raw_value;int type=int(u->unit_type->id),order=int(u->order_type->id);
  uint32_t target=u->order_target.unit?g_ui->get_unit_id(u->order_target.unit).raw_value:0;
  c.fields(id,u->owner,type,u->position,u->hp,u->shield_points,u->energy,order,u->order_state,target,u->order_target.pos,u->remaining_build_time,u->status_flags);
 }return native_save::hash(bytes);
}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;need89(argc==7,"Usage CORE MAP TIMING MODE NETWORK FRAMES");
 const int timing=std::atoi(argv[3]),frames=std::atoi(argv[6]);const std::string mode=argv[4];const bool network=std::atoi(argv[5]);
 const bool baseline=mode=="original",idle=mode=="idle",blocked=mode=="blocked"||mode=="blocked3",three=mode=="safe3"||mode=="blocked3";
 need89(baseline||idle||blocked||three||mode=="safe","Bad case");
 core89(argv[1]);open_archive(3,argv[2]);auto chk=read_asset(3,"staredit/scenario.chk");auto own=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{};
 for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;controllers[p]=(own[p]==6||own[p]==2)?(p==0?1:0):(own[p]==5||own[p]==1?2:0);}
 configured_init(640,480,0,races,controllers,2,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,unsigned(timing),24,0);
 need89(g_campaign&&g_ui->game_st.eud_enabled95&&!g_campaign->melee_ai,"Not strict EUD UMS");
 uint32_t actor=0;int inputs=0,returns=0,denialFrames=0,peakReels=0,mainScarabs=0,blockedFrames=0,peakRound=0;bool entered=false,paid=false,blockedCreated=false,blockedVerified=false,saveChecked=false;std::vector<uint32_t> blockers;
 int beforeMinerals=0,beforeGas=0;bool pending=false,departed=false;std::vector<std::array<int,4>> resources;std::set<uint32_t> beforeTokens;
 auto token_ids=[&](){std::set<uint32_t> ids;for(auto*u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&g_ui->u_invincible(u)&&g_ui->unit_is(u,UnitTypes::Zerg_Drone))ids.insert(g_ui->get_unit_id(u).raw_value);return ids;};
 for(int f=0;f<frames&&!g_ui->outcome;++f){
  if(f==500){dump117();auto* u=token117();need89(u,"Original reward Token absent");actor=g_ui->get_unit_id(u).raw_value;beforeTokens=token_ids();}
  if(f==540)card117();
  if(!idle&&(f==600||(!baseline&&f==1100)||(!baseline&&f==1600))){
   auto*u=token117(actor);beforeMinerals=g_ui->st.current_minerals[0];beforeGas=g_ui->st.current_gas[0];pending=true;departed=false;move117(u,xy(2288,2856));++inputs;
  }
  if(blocked&&f==660){
   const auto& r=g_ui->st.locations[113].area;const xy center=(r.from+r.to)/2;
   for(int y=-160;y<=160;y+=32)for(int x=-160;x<=160;x+=32){auto*u=g_ui->create_completed_unit(g_ui->get_unit_type(UnitTypes::Terran_Supply_Depot),center+xy(x,y),5);need89(u,"Blocked return fixture allocation failed");u->hp=fp8::integer(500);g_ui->u_set_status_flag(u,unit_t::status_flag_grounded_building);g_ui->u_set_status_flag(u,unit_t::status_flag_invincible);blockers.push_back(g_ui->get_unit_id(u).raw_value);}
   blockedCreated=true;need89(!g_ui->find_unit_placement(token117(actor),center,true,false).first,"Return destination is not fully blocked");blockedVerified=true;
   std::cout<<"BLOCKED_RETURN frame="<<f<<" units="<<blockers.size()<<" center="<<center.x<<","<<center.y<<"\n";
  }
  if(blocked&&f>=660&&f<950){const auto&r=g_ui->st.locations[113].area;for(auto id:blockers)need89(unit117(id),"Collision fixture was removed by map");need89(!g_ui->find_unit_placement(token117(actor),(r.from+r.to)/2,true,false).first,"Return destination stopped being blocked");}
  if(blocked&&f==950){for(auto id:blockers)if(auto*u=unit117(id))g_ui->trigger_kill_unit(u);blockers.clear();move117(token117(actor),xy(2288,2992));pending=false;std::cout<<"UNBLOCKED_RETURN frame="<<f<<"\n";}
  if(f==2000&&!network){save_roundtrip89();saveChecked=true;std::cout<<"SAVE_ROUNDTRIP frame="<<f<<" exactWorld=true\n";}
  if(network){collect_eud_camera95();if(f%4==0){std::array<std::vector<uint8_t>,8> batch;batch[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);}net_step();}else native_step();
  const int frame=g_ui->st.current_frame;const auto text=text117();if(text.find("Slots are disabled solo")!=std::string::npos)++denialFrames;if(text.find("Slots:")!=std::string::npos)paid=true;
  auto round=text.find("Round: ");if(round!=std::string::npos)peakRound=std::max(peakRound,std::atoi(text.c_str()+round+7));
  if(idle&&frame%600==0)std::cout<<"GAMEPLAY "<<frame<<" "<<gameplay117()<<"\n";
  if(frame>540&&frame<600)mainScarabs=std::max(mainScarabs,count89(UnitTypes::Protoss_Scarab,0));
  int reels=0;for(auto*u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,UnitTypes::Protoss_Reaver)&&u->position.x<500&&u->position.y>3400)++reels;peakReels=std::max(peakReels,reels);
  if(actor){auto*u=token117(actor);need89(u,"Safety attempt consumed original Token");const bool inside=u->position.x<400&&u->position.y>3300&&u->position.y<3400;entered|=inside;
   const auto& r=g_ui->st.locations[113].area;const bool home=u->position.x>=r.from.x&&u->position.x<=r.to.x&&u->position.y>=r.from.y&&u->position.y<=r.to.y;
   if(pending&&!home)departed=true;
   if(pending&&departed&&home&&text.find("Slots are disabled solo")!=std::string::npos){++returns;pending=false;resources.push_back({beforeMinerals,beforeGas,g_ui->st.current_minerals[0],g_ui->st.current_gas[0]});std::cout<<"RETURN frame="<<frame<<" id="<<actor<<" pos="<<u->position.x<<","<<u->position.y<<" minerals="<<beforeMinerals<<","<<g_ui->st.current_minerals[0]<<" gas="<<beforeGas<<","<<g_ui->st.current_gas[0]<<"\n";}
   if(blockedCreated&&f>=700&&f<950){++blockedFrames;if(!three)need89(!inside&&reels==0,"Blocked return fell through into slot initializer");}
   if(frame%300==0)std::cout<<"TOKEN frame="<<frame<<" id="<<actor<<" pos="<<u->position.x<<","<<u->position.y<<" text="<<json89(text)<<"\n";
  }
 }
 need89(g_ui->st.current_frame==frames&&!g_ui->outcome,"Map stopped early");need89(g_ui->st.eud95.recovered109==0&&g_campaign->ai_error.empty(),"Error recovery used");need89(g_ui->eud96_graphics_fallbacks96==0,"Unsupported graphics fallback");
 need89(mainScarabs>=1,"Main card input did not produce Scarab");need89(!paid,"Safety repair generated payout");
 if(frames>=2400)need89(peakRound>=1,"Normal round did not advance");
 if(frames>2000&&!network)need89(saveChecked,"Save continuation not exercised");
 if(baseline)need89(entered&&peakReels==3,"Original failure no longer reproduced");
 else if(!idle&&mode!="blocked3"){need89(!entered&&peakReels==0,"Repaired map admitted Token");need89(returns>=(blocked?2:3)&&denialFrames>0,"Repeated safety returns failed");for(auto r:resources)need89(r[0]==r[2]&&r[1]==r[3],"Safety return changed resources");for(auto id:beforeTokens)need89(token117(id),"An existing Token disappeared");}
 if(blocked)need89(blockedVerified&&blockedFrames>=200,"Blocked return stress was not exercised");
 auto*u=token117(actor);std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"passed\":true,\"mode\":"<<json89(mode)<<",\"timingProfile\":"<<timing<<",\"network\":"<<(network?"true":"false")<<",\"frames\":"<<frames<<",\"ordinaryEntryInputs\":"<<inputs<<",\"safeReturns\":"<<returns<<",\"denialFrames\":"<<denialFrames<<",\"enteredSlot\":"<<(entered?"true":"false")<<",\"peakSlotControls\":"<<peakReels<<",\"mainControlScarabs\":"<<mainScarabs<<",\"blockedDestinationVerified\":"<<(blockedVerified?"true":"false")<<",\"blockedFrames\":"<<blockedFrames<<",\"tokenId\":"<<actor<<",\"tokenPreserved\":true,\"tokenX\":"<<u->position.x<<",\"tokenY\":"<<u->position.y<<",\"peakRound\":"<<peakRound<<",\"exactSaveRoundtrip\":"<<(saveChecked?"true":"false")<<",\"payoutGenerated\":false,\"slotMachineImplemented\":false,\"recoveredOperations\":0,\"fullPlaythrough\":false}\n";
 return 0;
 }catch(const std::exception&e){std::cerr<<"RESULT {\"passed\":false,\"error\":"<<json89(e.what())<<"}\n";return 1;}}
