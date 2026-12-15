// Unchanged user EUD archives: admission, simulation, save, replay, viewpoints.
// The executable never rewrites the original map or strips its compiled payload.
#define main ums_integration89_unused_main
#include "native_ums_integration89.cpp"
#undef main
#include <tuple>
static_assert(native_replay::ENGINE == 105, "Corpus runner requires engine105");

static int checks96=0,local96=-1;
static unsigned timing_profile99=1,provider_rate99=24;
static int input_owner97(const std::string& map){return map.find("dDzjhH8B-")!=std::string::npos||map.find("97RxyDYs-")!=std::string::npos?1:0;}
static std::vector<int> humans96;
static void need96(bool value,const char* why){++checks96;need89(value,why);}
static void verify_timing99(){
 need96(g_ui->st.eud95.timing_profile99==timing_profile99,"Actual world timing profile differs from requested profile");
 need96(g_ui->st.eud95.provider_rate99==provider_rate99,"Actual world provider rate differs from requested rate");
}
static void load96(const std::string& map,int viewpoint=-1,bool solo=false,bool oneHumanLan=false){
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");
 auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");
 int races[8]{},controllers[8]{};local96=-1;humans96.clear();
 for(int p=0;p<8;p++){
  races[p]=side[p]<3?side[p]:1;
  if(owners[p]==6||owners[p]==2){controllers[p]=1;humans96.push_back(p);if(local96<0)local96=p;}
  else if(owners[p]==5||owners[p]==1)controllers[p]=2;
 }
 if(viewpoint<0&&input_owner97(map)!=0)viewpoint=input_owner97(map);
 if(viewpoint>=0){need96(viewpoint<8&&controllers[viewpoint]==1,"Viewpoint is not an authored human slot");local96=viewpoint;}
 need96(local96>=0,"Map has no authored human slot");
 if(solo||oneHumanLan)for(int p:humans96)if(p!=local96)controllers[p]=0;
 if(oneHumanLan)humans96.assign(1,local96);
 std::array<std::string,8> names98;
 for(int p=0;p<8;++p)names98[p]="Corpus player "+std::to_string(p+1);
 const int host98=solo?local96:humans96.front();
 configured_init(640,480,local96,races,controllers,2,true,false,oneHumanLan||(!solo&&humans96.size()>1),nullptr,false,false,true,nullptr,&names98,host98,timing_profile99,provider_rate99);
 verify_timing99();
 const auto& expectedHost98=names98[host98];
 need96(std::equal(expectedHost98.begin(),expectedHost98.end(),g_ui->rep.host_name98.begin())&&g_ui->rep.host_name98[expectedHost98.size()]==0,"Shared host identity differs from authored host slot");
 need96(g_campaign&&!g_campaign->melee_ai,"Map did not enter its authored scenario");
 need96(g_ui->game_st.eud_enabled95,"Map's EUD program was not recognized");
 std::cout<<"PHASE loaded viewpoint="<<local96<<" humans="<<humans96.size()<<" solo="<<solo<<" units="<<all89()<<"\n";
}
static void tick96(){
 if(!net_active){native_step();return;}
 if(g_ui->st.current_frame%4==0){
  collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;
  batch[local96].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);
 }
 net_step();
}
static void dump96(){
 const char* prefix=std::getenv("STARDROID_EUD_DUMP96");if(!prefix||!*prefix||!g_ui||!g_campaign)return;
 try{
  const auto& e=g_ui->st.eud95;
  auto dump=[&](const char* suffix,const std::vector<uint8_t>& bytes){std::ofstream out(std::string(prefix)+suffix,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());};
  dump("-strings.bin",e.strings);dump("-triggers.bin",e.triggers);
  std::ofstream out(std::string(prefix)+"-state.txt");out<<std::hex;
  out<<"frame "<<g_ui->st.current_frame<<" owner "<<e.owner<<" cp "<<e.cp<<" current "<<e.current<<" str_pointer "<<e.str_pointer<<"\n";
  for(unsigned file=0;file<2;++file){
   const auto size=g_campaign->ai_script_size96(file);std::vector<uint8_t> bytes(size);
   for(size_t i=0;i<size;++i)bytes[i]=g_campaign->ai_script_byte96(file,i);
   dump(("-ai"+std::to_string(file)+".bin").c_str(),bytes);
   out<<"ai_file "<<file<<" pointer "<<e.ai_script_pointers96[file]<<" size "<<size<<"\n";
  }
  std::map<uint32_t,uint32_t> ai(e.ai_script_words96.begin(),e.ai_script_words96.end());
  for(const auto& word:ai)out<<"ai_word "<<word.first<<' '<<word.second<<"\n";
  out<<"stat_text_pointer "<<e.stat_text_pointer96<<" stat_text_words "<<e.stat_text_words96.size()<<" graphics_words "<<e.graphics_words96.size()<<"\n";
  std::map<uint32_t,uint32_t> graphics(e.graphics_words96.begin(),e.graphics_words96.end());
  for(const auto& word:graphics)out<<"graphics "<<word.first<<' '<<word.second<<"\n";
  std::map<uint32_t,uint32_t> requirements(e.requirement_words.begin(),e.requirement_words.end());
  for(const auto& word:requirements)out<<"requirement_word "<<word.first<<' '<<word.second<<"\n";
  std::map<uint32_t,uint32_t> buttons(e.button_words.begin(),e.button_words.end());
  for(const auto& word:buttons)out<<"button_word "<<word.first<<' '<<word.second<<"\n";
  for(unsigned id=0;id<250;++id){
   if(!g_campaign->eud96_changed_buttonset96(e,id))continue;
   const uint32_t base=0x5187e8u+id*12u,count=g_campaign->eud96_button_word96(e,base),pointer=g_campaign->eud96_button_word96(e,base+4);
   if(!count||count>64)continue;
   out<<"button_set "<<id<<" count "<<count<<" pointer "<<pointer<<"\n";
   const auto* data=g_campaign->eud95_button_blob95(e,pointer,count*20u);
   if(!data){out<<"button_set_external "<<id<<"\n";continue;}
   for(unsigned i=0;i<count;++i){auto b=g_campaign->eud95_decode_button95(data+i*20);
    out<<"button "<<id<<' '<<i<<" position "<<b.position<<" icon "<<b.icon<<" requirement "<<b.requirement<<" action "<<b.action
       <<" req_arg "<<b.req_arg<<" act_arg "<<b.act_arg<<" label "<<b.label<<" disabled_label "<<b.disabled_label<<"\n";
   }
  }
  if(!graphics.empty()){
   const auto& raw=g_ui->eud96_graphics_assets96();
   for(unsigned kind=0;kind<raw.size();++kind){std::ofstream bytes(std::string(prefix)+"-graphics"+std::to_string(kind)+".bin",std::ios::binary);bytes.write(reinterpret_cast<const char*>(raw[kind].data()),raw[kind].size());}
  }
  for(unsigned slot=0;slot<1700;++slot){
   auto* u=g_ui->st.units_container.try_get(slot);if(!u)continue;
   bool free=false;for(const auto& item:g_ui->st.units_container.free_list)if(&item==u){free=true;break;}
   if(free)continue;
   uint32_t raw=0;g_ui->eud95_read_unit_dword(0x59cca8u+slot*336u+0x4cu,raw);
   out<<"pool_unit "<<slot<<" id "<<g_ui->get_unit_id(u).raw_value<<" dead "<<g_ui->unit_dead(u)<<" dying "<<g_ui->unit_dying(u)<<" sprite "<<bool(u->sprite)<<" raw4c "<<raw<<" owner "<<u->owner<<" type "<<unsigned(u->unit_type->id)<<" order "<<unsigned(u->order_type->id)<<" state "<<u->order_state<<" signal "<<u->order_signal<<" status "<<uint32_t(u->status_flags)<<"\n";
  }
  for(unsigned owner=0;owner<12;++owner){out<<"alliances "<<owner;for(unsigned target=0;target<12;++target)out<<' '<<g_ui->st.alliances[owner][target];out<<"\n";}
  for(int owner=0;owner<12;++owner)for(auto* u:ptr(g_ui->st.player_units[owner]))if(!g_ui->unit_dying(u)&&!g_ui->ut_turret(u))out<<"unit "<<owner<<" type "<<unsigned(u->unit_type->id)<<" id "<<g_ui->get_unit_id(u).raw_value<<" x "<<u->position.x<<" y "<<u->position.y<<" mapowner "<<unsigned(u->map_owner)<<"\n";
  for(unsigned owner=0;owner<8;owner++)out<<"owner "<<owner<<" head "<<e.heads[owner]<<" tail "<<e.tails[owner]<<"\n";
  for(const auto& item:g_campaign->eud95_read_shadow)out<<"readonly "<<item.first<<" original "<<item.second.first<<" current "<<item.second.second<<"\n";
  if(const auto* p=g_campaign->eud95_blob(e.current,2408)){
   out<<"node prev "<<g_campaign->eud95_le(p)<<" next "<<g_campaign->eud95_le(p+4)<<" flags "<<g_campaign->eud95_le(p+2376)<<" cursor "<<unsigned(p[2407])<<"\n";
   for(unsigned i=0;i<16;i++){out<<"condition "<<i;for(unsigned j=0;j<20;j+=4)out<<' '<<g_campaign->eud95_le(p+8+i*20+j);out<<"\n";}
   for(unsigned i=0;i<64;i++){out<<"action "<<i;for(unsigned j=0;j<32;j+=4)out<<' '<<g_campaign->eud95_le(p+328+i*32+j);out<<"\n";}
  }
 }catch(...){std::cerr<<"Could not finish diagnostic dump\n";}
}
static void units96(){
 for(int p=0;p<12;p++)for(auto* u:ptr(g_ui->st.player_units[p])){
  if(g_ui->unit_dying(u)||g_ui->ut_turret(u))continue;
  std::cout<<"UNIT owner="<<p<<" type="<<int(u->unit_type->id)<<" id="<<g_ui->get_unit_id(u).raw_value<<" x="<<u->position.x<<" y="<<u->position.y<<"\n";
 }
}
static bool potato96(const std::string& map){const std::string name="Potatos Defense EUD.scx";return map.size()>=name.size()&&map.substr(map.size()-name.size())==name;}
static bool training96(const std::string& map){const std::string name="Training(PVE).scx";return map.size()>=name.size()&&map.substr(map.size()-name.size())==name;}
static const std::string chat96="compatibility check";
static uint32_t chat_event96(){uint32_t value=0;need96(g_campaign->eud96_read_legacy96(0x58d900u,value),"Training chatEvent scratch unavailable");return value;}
static uint32_t easy_choice96(bw_cmd& commands){
 // This unchanged map's authored EASY branch is Bring(P1,Exactly1,Civilian,
 // Location18). Select its placed chooser and use a normal move command.
 // The map, not the harness, applies the difficulty and starts its waves.
 need96(g_ui->st.current_frame==4,"Difficulty input was not scheduled after bootstrap");
 const auto& location=g_ui->st.locations.at(17).area;
 need96(location.from==xy(2048,192)&&location.to==xy(2112,256),"Potato EASY rectangle differs from authored location18");
 unit_t* chooser=nullptr;
 for(auto* u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,UnitTypes::Terran_Civilian)
     &&u->position.x>=2048&&u->position.x<=2304&&u->position.y>=192&&u->position.y<=416){need96(!chooser,"Ambiguous difficulty chooser");chooser=u;}
 need96(chooser!=nullptr,"Potato difficulty chooser was not created");
 uint32_t id=g_ui->get_unit_id(chooser).raw_value;commands.select(&id,1);commands.order(Orders::Move,xy(2080,224),0,false);
 std::cout<<"PHASE ordinary difficulty move unit="<<id<<" destination=2080,224\n";return id;
}
struct movement96 {unit_t* unit=nullptr;uint32_t id=0;xy from{},target{};bool moved=false;};
static movement96 normal_move96(bw_cmd& commands,int owner=0,bool required=true){
 // Exercise the live command path after the map's setup. Prefer a worker;
 // choose a nearby reachable clear position, without modifying any unit.
 movement96 result;
 const std::array<xy,8> offsets{{{64,0},{0,64},{-64,0},{0,-64},{48,48},{-48,48},{48,-48},{-48,-48}}};
 for(int worker=1;worker>=0;--worker){
  for(auto* u:ptr(g_ui->st.player_units[owner])){
   if(!g_ui->u_can_move(u)||g_ui->unit_dying(u)||g_ui->us_hidden(u)||g_ui->ut_building(u)||g_ui->ut_turret(u)||g_ui->u_burrowed(u)
       ||!g_ui->u_completed(u)||g_ui->unit_is_disabled(u)||g_ui->unit_is(u,UnitTypes::Special_Map_Revealer)
       ||(worker&&!g_ui->ut_worker(u)))continue;
   for(auto delta:offsets){const xy target=u->position+delta;
    if(target.x<32||target.y<32||target.x>=int(g_ui->game_st.map_width)-32||target.y>=int(g_ui->game_st.map_height)-32)continue;
    if(!g_ui->unit_type_can_fit_at(u->unit_type,target)||g_ui->is_blocked(u,target).first||!g_ui->is_reachable(u->position,target))continue;
    const uint32_t id=g_ui->get_unit_id(u).raw_value;
    if(!result.unit||id<result.id)result={u,id,u->position,target,false};break;
   }
  }
  if(result.unit)break;
 }
 if(!result.unit){if(required)need96(false,"Authored setup produced no controllable mobile unit");return result;}
 commands.select(&result.id,1);commands.order(Orders::Move,result.target,0,false);
 std::cout<<"PHASE ordinary gameplay move frame="<<g_ui->st.current_frame<<" unit="<<result.id<<" from="<<result.from.x<<','<<result.from.y<<" destination="<<result.target.x<<','<<result.target.y<<"\n";
 return result;
}
// The original Keys Movement demo explicitly documents W/A/S/D. This is a
// harness input profile only; production never branches on map filenames.
static bool keys_demo100(const std::string& map){return map.find("rB64dT6R-")!=std::string::npos;}
// Preserve the historical D-then-W edge case before adding A/S. Each key
// must reach the shared input state, choose an authored directional Move
// target and cause matching civilian displacement. A prior movement alone
// cannot satisfy the target proof. Resolve the generation-tagged unit ID
// after checkpoints rather than retaining a freed native-state pointer.
struct key_movement105 {
 unit_t* unit=nullptr;uint32_t id=0;
 std::array<xy,4> start{},finish{},target{};
 std::array<bool,4> held{},targeted{},moved{},released{};
 unsigned commands=0;
};
static constexpr std::array<int,4> key_start105{{120,320,520,720}};
static constexpr std::array<uint8_t,4> key_code105{{'D','W','A','S'}};
static const std::array<xy,4> key_direction105{{xy(1,0),xy(0,-1),xy(-1,0),xy(0,1)}};
static unit_t* key_unit105(key_movement105& key){
 key.unit=g_ui->get_unit(unit_id(key.id));
 need96(key.unit&&key.unit->owner==0&&g_ui->unit_is(key.unit,UnitTypes::Terran_Civilian),
        "Authored Keys civilian identity changed unexpectedly");
 return key.unit;
}
static unsigned key_directions105(const key_movement105& key){
 unsigned count=0;for(size_t i=0;i<4;++i)if(key.held[i]&&key.targeted[i]&&key.moved[i]&&key.released[i])++count;return count;
}
static void keys_input105(const std::string& map,bw_cmd& commands,int frame,movement96& movement,key_movement105& key){
 if(!keys_demo100(map))return;
 if(frame==120){
  for(auto* u:ptr(g_ui->st.player_units[0]))if(g_ui->unit_is(u,UnitTypes::Terran_Civilian)&&!g_ui->unit_dying(u)){
   const auto id=g_ui->get_unit_id(u).raw_value;if(!key.id||id<key.id)key.id=id;
  }
  need96(key.id!=0,"Original Keys demo has no P1 civilian");
  auto* unit=key_unit105(key);movement={unit,key.id,unit->position,{},false};
 }
 for(size_t i=0;i<4;++i){
  if(frame==key_start105[i]){
   auto* unit=key_unit105(key);key.start[i]=unit->position;
   commands.eud_key95(key_code105[i],true);++key.commands;
  }
  if(frame==key_start105[i]+32){commands.eud_key95(key_code105[i],false);++key.commands;}
 }
}
static void keys_observe105(const std::string& map,int frame,key_movement105& key){
 if(!keys_demo100(map)||!key.id||frame>760)return;
 auto* unit=key_unit105(key);
 for(size_t i=0;i<4;++i){
  const int start=key_start105[i],released=start+32;
  if(frame>start&&frame<=released&&g_ui->st.eud_keys95[0][key_code105[i]]){
   key.held[i]=true;key.finish[i]=unit->position;key.target[i]=unit->order_target.pos;
   const auto direction=key_direction105[i];
   const auto delta=unit->position-key.start[i];const auto intended=unit->order_target.pos-key.start[i];
   const int forward=intended.x*direction.x+intended.y*direction.y;
   const int across=intended.x*direction.y-intended.y*direction.x;
   // Authored mobile-grid targets are cardinal with at most one8px placement
   // lattice snap. A wrong diagonal cell must not count as cardinal input.
   const bool target_matches=unit->order_type&&unit->order_type->id==Orders::Move&&forward>0&&std::abs(across)<=8;
   if(target_matches)key.targeted[i]=true;
   if(target_matches&&delta.x*direction.x+delta.y*direction.y>0)key.moved[i]=true;
  }
  if(frame==released+8){
   key.released[i]=!g_ui->st.eud_keys95[0][key_code105[i]];
   const auto& loc=g_ui->st.locations[0];const auto center=(loc.area.from+loc.area.to)/2;
   const auto delta=key.finish[i]-key.start[i];
   std::cout<<"KEYPHASE key="<<char(key_code105[i])<<" start="<<key.start[i].x<<','<<key.start[i].y
            <<" finish="<<key.finish[i].x<<','<<key.finish[i].y<<" delta="<<delta.x<<','<<delta.y
            <<" target="<<key.target[i].x<<','<<key.target[i].y<<" location="<<center.x<<','<<center.y
            <<" held="<<key.held[i]<<" targeted="<<key.targeted[i]<<" moved="<<key.moved[i]<<" released="<<key.released[i]<<"\n";
  }
 }
 if(frame==760){
  need96(key.commands==8&&key_directions105(key)==4,"Original D/W/A/S triggers did not move civilian toward authored targets in all four directions");
  for(uint8_t code:key_code105)need96(!g_ui->st.eud_keys95[0][code],"Authored movement test left a key held");
  std::cout<<"PHASE authored D/W/A/S target and displacement verified, all key releases verified\n";
 }
}

// Original Futbol asks the host to move its civilian into a winning-mode
// rectangle before any soccer player can move. This is test input only.
static bool futbol105(const std::string& map){return map.find("Hsrtb36z-")!=std::string::npos;}
struct futbol_input105 {bool choiceIssued=false,modeVerified=false,started=false,burrowIssued=false,burrowObserved=false,buriedObserved=false,burrowCounterReset=false,burrowReleased=false;uint32_t player=0,burrowCounterBefore=0;};
static void futbol_commands105(const std::string& map,bw_cmd& commands,int frame,futbol_input105& input){
 if(!futbol105(map))return;
 if(frame==4){
  const auto& a=g_ui->st.locations.at(38).area;
  need96(a.from==xy(896,928)&&a.to==xy(992,992),"Original Futbol first-to-seven rectangle changed");
  auto* u=find89(UnitTypes::Terran_Civilian,0);need96(u!=nullptr,"Original Futbol chooser is missing");
  uint32_t id=g_ui->get_unit_id(u).raw_value;commands.select(&id,1);commands.order(Orders::Move,(a.from+a.to)/2,0,false);
  input.choiceIssued=true;std::cout<<"PHASE Futbol ordinary chooser move to first-to-seven\n";
 }
 if(frame==600){
  need96(input.modeVerified&&input.started,"Original Futbol did not start its chosen mode");
  auto* u=find89(UnitTypes::Zerg_Zergling,0);need96(u!=nullptr,"Original Futbol player is missing");
  input.burrowCounterBefore=g_campaign->deaths[0][173];need96(input.burrowCounterBefore>0,"Original Futbol burrow counter did not run before input");
  input.player=g_ui->get_unit_id(u).raw_value;commands.select(&input.player,1);commands.burrow(false);input.burrowIssued=true;
  std::cout<<"PHASE Futbol original burrow control unit="<<input.player<<"\n";
 }
}
static void futbol_observe105(const std::string& map,futbol_input105& input){
 if(!futbol105(map))return;
 input.modeVerified|=input.choiceIssued&&g_campaign->deaths[7][85]==1;
 input.started|=input.modeVerified&&g_campaign->switches[255];
 if(input.burrowIssued){auto*u=g_ui->get_unit(unit_id(input.player));
  if(u&&!g_ui->unit_dying(u)){input.burrowObserved|=g_ui->u_burrowed(u)||u->order_type->id==Orders::Burrowing||u->order_type->id==Orders::Burrowed;
   input.buriedObserved|=g_ui->u_burrowed(u);input.burrowReleased|=input.buriedObserved&&!g_ui->u_burrowed(u);
   input.burrowCounterReset|=input.buriedObserved&&input.burrowCounterBefore>0&&g_campaign->deaths[0][173]==0;
  }
 }
}
static void futbol_verify105(const std::string& map,const futbol_input105& input){
 if(!futbol105(map))return;
 need96(input.choiceIssued&&input.modeVerified&&input.started,"Original Futbol mode selection did not activate gameplay");
 need96(input.burrowIssued&&input.burrowObserved&&input.buriedObserved,"Original Futbol burrow control did not reach native buried state");
 need96(input.burrowCounterReset&&input.burrowReleased,"Original Futbol triggers did not reset the counter and release the burrow input");
}
// These tower maps use a queued choice as their documented creation control.
// A normal train command must be consumed by the original EUD program; the
// harness never grants resources, clears a queue or creates the rewarded Probe.
static bool god_tower105(const std::string& map){return map.find("God Tower Defense.scx")!=std::string::npos||map.find("갓타워디펜스5V0.10.scx")!=std::string::npos;}
struct god_input105 {bool bonusVerified=false,trainIssued=false,queueConsumed=false,probeCreated=false;uint32_t producer=0,probe=0;};
static void god_commands105(const std::string& map,bw_cmd& commands,int frame,god_input105& input){
 if(!god_tower105(map)||frame!=800)return;
 need96(g_ui->st.current_minerals[0]==55&&g_ui->st.current_gas[0]==6&&g_campaign->deaths[0][226]==20,
        "Original God Tower intro did not grant its start bonus and lives");
 need96(!find89(UnitTypes::Protoss_Probe,0),"Original God Tower already contains an ambiguous Probe");
 auto* u=find89(UnitTypes::Protoss_Nexus,0);need96(u!=nullptr,"Original God Tower Nexus is missing");
 input.bonusVerified=true;input.producer=g_ui->get_unit_id(u).raw_value;
 commands.select(&input.producer,1);commands.type(31,UnitTypes::Zerg_Overlord);input.trainIssued=true;
 std::cout<<"PHASE God Tower original Create Probe train42 unit="<<input.producer<<"\n";
}
static void god_observe105(const std::string& map,god_input105& input){
 if(!god_tower105(map)||!input.trainIssued)return;
 if(auto* p=find89(UnitTypes::Protoss_Probe,0)){input.probeCreated=true;input.probe=g_ui->get_unit_id(p).raw_value;}
 auto* u=g_ui->get_unit(unit_id(input.producer));
 input.queueConsumed|=input.probeCreated&&u&&u->build_queue.empty()&&u->secondary_order_type->id==Orders::Nothing
     &&g_ui->st.current_minerals[0]==15&&g_ui->st.current_gas[0]==6;
}
static void god_verify105(const std::string& map,const god_input105& input){
 if(!god_tower105(map))return;
 need96(input.bonusVerified&&input.trainIssued&&input.probeCreated&&input.queueConsumed,
        "Original God Tower creation control did not consume its queue and create a Probe without refund");
}
static void smoke96(const std::string& map,int requested,int viewpoint,bool solo,bool probe){
 load96(map,viewpoint,solo);const auto expectedHost98=g_ui->rep.host_name98;const bool network=net_active;int initial=all89(),peak=initial;
 std::vector<uint64_t> hashes;std::vector<uint8_t> saved,at720;std::set<uint32_t> observedUnits;
 int savedFrame=0,comparisonFrame=0;
 int createdLiveUnits=0,createdAfterStartup=0,enemyUnitsAfterStartup=0;uint64_t startupPayload=0;bool difficultyInput=false,chatIssued=false,chatSeen=false;movement96 movement;key_movement105 keyMovement;futbol_input105 futbolInput;god_input105 godInput;
 auto observe=[&](bool first){for(int p=0;p<12;p++)for(auto* u:ptr(g_ui->st.player_units[p])){
  if(u->map_owner||g_ui->unit_dying(u)||g_ui->ut_turret(u)||g_ui->unit_is(u,UnitTypes::Special_Map_Revealer))continue;
  if(observedUnits.insert(g_ui->get_unit_id(u).raw_value).second&&!first){
   ++createdLiveUnits;if(g_ui->st.current_frame>2){++createdAfterStartup;if(p<8&&p!=local96&&!g_ui->st.alliances[local96][p])++enemyUnitsAfterStartup;}
  }
 }};observe(true);
 for(int i=0;i<requested&&!g_ui->outcome;i++){
  if(!probe&&potato96(map)&&g_ui->st.current_frame==4){need96(local96==0,"Potato authored difficulty is controlled by P1");easy_choice96(g_ui->cmds);difficultyInput=true;}
  if(!probe&&!potato96(map)&&!keys_demo100(map)&&(!futbol105(map)||(futbolInput.started&&g_ui->st.current_frame>=320))&&(!god_tower105(map)||godInput.probeCreated)&&!movement.unit&&g_ui->st.current_frame>=120&&g_ui->st.current_frame<=2400&&g_ui->st.current_frame%120==0){need96(local96==input_owner97(map),"Gameplay input is controlled by the authored human role");movement=normal_move96(g_ui->cmds,input_owner97(map),false);}
  if(!probe&&training96(map)&&g_ui->st.current_frame==160){
   need96(chat_event96()==0,"Training chatEvent was not idle before ordinary chat");
   g_ui->cmd_eud_chat96(reinterpret_cast<const uint8_t*>(chat96.data()),chat96.size());chatIssued=true;
  }
  if(!probe){keys_input105(map,g_ui->cmds,g_ui->st.current_frame,movement,keyMovement);futbol_commands105(map,g_ui->cmds,g_ui->st.current_frame,futbolInput);god_commands105(map,g_ui->cmds,g_ui->st.current_frame,godInput);}
  if(keys_demo100(map)&&!probe&&(g_ui->st.current_frame==124||g_ui->st.current_frame==324||g_ui->st.current_frame==356))
   std::cout<<"KEYDIAG frame="<<g_ui->st.current_frame<<" D="<<unsigned(g_ui->st.eud_keys95[0]['D'])<<" W="<<unsigned(g_ui->st.eud_keys95[0]['W'])<<" counter="<<g_campaign->deaths[0][181]<<" chat="<<g_campaign->deaths[0][179]<<" right="<<keyMovement.moved[0]<<" up="<<keyMovement.moved[1]<<" pos="<<keyMovement.unit->position.x<<','<<keyMovement.unit->position.y<<"\n";
  tick96();if(!probe){keys_observe105(map,g_ui->st.current_frame,keyMovement);futbol_observe105(map,futbolInput);god_observe105(map,godInput);}hashes.push_back(sync89());peak=std::max(peak,all89());observe(false);
  if(chatIssued&&g_ui->st.current_frame<=224&&chat_event96()==1)chatSeen=true;
  if(movement.unit&&g_ui->get_unit_id(movement.unit).raw_value==movement.id&&movement.unit->position!=movement.from)movement.moved=true;
  if(g_ui->st.current_frame<=2)startupPayload=g_ui->st.eud95.payload_executed;
  if(i%240==0)render89();
  if(!probe&&saved.empty()&&g_ui->st.current_frame>=((keys_demo100(map)||futbol105(map))?800:240)&&(!network||g_ui->st.current_frame%4==0)&&(movement.moved||potato96(map))){saved=network?net_save():save_game();savedFrame=g_ui->st.current_frame;comparisonFrame=savedFrame+480;}
  if(comparisonFrame&&g_ui->st.current_frame==comparisonFrame)at720=world_bytes89();
  if(g_ui->st.current_frame%600==0)std::cout<<"PHASE frame="<<g_ui->st.current_frame<<" units="<<all89()<<" payload="<<g_ui->st.eud95.payload_executed<<"\n";
 }
 render89();
 const int frames=g_ui->st.current_frame,outcome=g_ui->outcome,finalUnits=all89();const auto stats=g_ui->st.eud95;const auto rasterFallbacks=g_ui->eud96_graphics_fallbacks96;
 need96(frames==requested||outcome,"Map stopped without authored outcome");
 need96(g_campaign->ai_error.empty(),("AI error: "+g_campaign->ai_error).c_str());
 if(probe){if(std::getenv("STARDROID_EUD_DUMP_SUCCESS96"))dump96();units96();std::cout<<"RESULT {\"testedBuild\":105,\"probeOnly\":true,\"frames\":"<<frames<<",\"payloadTriggers\":"<<stats.payload_executed<<",\"createdLiveUnits\":"<<createdLiveUnits
  <<",\"eudReads\":"<<stats.reads<<",\"eudWrites\":"<<stats.writes<<",\"eudExecuted\":"<<stats.executed<<",\"frameMilliseconds\":"<<g_campaign->eud97_frame_ms97()<<",\"wireframeOverlayWords\":"<<stats.graphics_words96.size()<<",\"statTextPointer\":"<<stats.stat_text_pointer96<<",\"statTextOverlayWords\":"<<stats.stat_text_words96.size()<<",\"wireframeRasterFallbacks\":"<<rasterFallbacks<<"}\n";return;}
 need96(rasterFallbacks==0,"Original EUD map required a wireframe raster diagnostic fallback");
 need96(stats.reads+stats.writes>0&&stats.executed>0,"EUD map performed no actual memory program");
 need96(createdLiveUnits>0||movement.moved,"Map showed no native gameplay activity");
 if(frames>=240&&startupPayload)need96(stats.payload_executed>startupPayload,"Compiled EUD program stopped after bootstrap");
 if(potato96(map)&&frames>=1200){need96(difficultyInput,"Potato difficulty was not chosen");need96(enemyUnitsAfterStartup>0,"Potato authored waves created no enemy after startup");}
 if(!potato96(map)&&frames>=240)need96(movement.moved,"Normal movement command did not move an authored co-op unit");
 if(training96(map)&&frames>=240)need96(chatIssued&&chatSeen,"Original Training chatEvent did not recognize framed ordinary chat");
 futbol_verify105(map,futbolInput);god_verify105(map,godInput);
 const auto replay=native_replay::save();bool saveVerified=false;
 if(!saved.empty()&&!at720.empty()){
  if(network)net_restore(saved);else restore_game(saved);
  verify_timing99();
  need96(g_ui->st.current_frame==savedFrame,"Saved checkpoint frame differs");
  need96(g_ui->rep.host_name98==expectedHost98,"Map save changed shared host identity");
  while(g_ui->st.current_frame<comparisonFrame&&!g_ui->outcome)tick96();
  compare_world89(at720,"Original EUD map save continuation diverged");saveVerified=true;
 }
 need96(frames<((keys_demo100(map)||futbol105(map))?1280:720)||saveVerified,"Long run lacks verified save continuation");
 need96(!replay.empty(),"Original map failed to export a replay");
 std::cout<<"PHASE replay frames="<<frames<<"\n";native_replay::open(replay.data(),replay.size());verify_timing99();need96(g_ui->rep.host_name98==expectedHost98,"Replay changed shared host identity");
 for(int i=0;i<frames;i++){native_step();if(sync89()!=hashes[i]){std::cerr<<"Replay mismatch frame "<<i+1<<'\n';need96(false,"Replay diverged at a simulation frame");}++checks96;}
 std::cout<<"RESULT {\"testedBuild\":105,\"timingProfile\":"<<timing_profile99<<",\"providerTurnsPerSecond\":"<<provider_rate99<<",\"frames\":"<<frames<<",\"requestedFrames\":"<<requested<<",\"viewpoint\":"<<local96<<",\"solo\":"<<(solo?"true":"false")
  <<",\"outcome\":"<<outcome<<",\"initialUnits\":"<<initial<<",\"peakUnits\":"<<peak<<",\"finalUnits\":"<<finalUnits
  <<",\"eudReads\":"<<stats.reads<<",\"eudWrites\":"<<stats.writes<<",\"eudExecutedTriggers\":"<<stats.executed<<",\"eudPayloadTriggers\":"<<stats.payload_executed
  <<",\"createdLiveUnits\":"<<createdLiveUnits<<",\"payloadTriggersAfterStartup\":"<<(stats.payload_executed-startupPayload)
  <<",\"createdUnitsAfterStartup\":"<<createdAfterStartup<<",\"createdEnemyUnitsAfterStartup\":"<<enemyUnitsAfterStartup
  <<",\"authoredDifficultyMoveIssued\":"<<(difficultyInput?"true":"false")
  <<",\"frameMilliseconds\":"<<g_campaign->eud97_frame_ms97()<<",\"ordinaryGameplayMoveVerified\":"<<((movement.moved&&!keys_demo100(map))?"true":"false")
  <<",\"authoredKeyMovementVerified\":"<<((key_directions105(keyMovement)==4)?"true":"false")<<",\"authoredKeyCommands\":"<<keyMovement.commands<<",\"authoredKeyDirections\":"<<key_directions105(keyMovement)
  <<",\"futbolModeVerified\":"<<(futbolInput.modeVerified?"true":"false")<<",\"futbolStarted\":"<<(futbolInput.started?"true":"false")<<",\"futbolBurrowObserved\":"<<(futbolInput.burrowObserved?"true":"false")
  <<",\"futbolBurrowCounterReset\":"<<(futbolInput.burrowCounterReset?"true":"false")<<",\"futbolBurrowReleased\":"<<(futbolInput.burrowReleased?"true":"false")
  <<",\"godTowerBonusVerified\":"<<(godInput.bonusVerified?"true":"false")<<",\"godTowerProbeCreated\":"<<(godInput.probeCreated?"true":"false")<<",\"godTowerQueueConsumed\":"<<(godInput.queueConsumed?"true":"false")
  <<",\"authoredChatEventVerified\":"<<(chatSeen?"true":"false")
  <<",\"wireframeOverlayWords\":"<<stats.graphics_words96.size()<<",\"statTextPointer\":"<<stats.stat_text_pointer96<<",\"statTextOverlayWords\":"<<stats.stat_text_words96.size()<<",\"wireframeRasterFallbacks\":"<<rasterFallbacks
  <<",\"saveFrame\":"<<savedFrame<<",\"saveContinuationFrame\":"<<comparisonFrame<<",\"saveContinuationVerified\":"<<(saveVerified?"true":"false")<<",\"replayVerified\":true,\"replayFrames\":"<<frames<<",\"checks\":"<<checks96<<",\"fullPlaythrough\":false}\n";
}
static std::vector<uint64_t> viewpoint96(const std::string& map,int viewpoint,int requested){
 load96(map,viewpoint);const auto expectedHost98=g_ui->rep.host_name98;std::vector<uint64_t> hashes;bool chatSeen=false;movement96 movement;key_movement105 keyMovement;futbol_input105 futbolInput;god_input105 godInput;
 for(int frame=0;frame<requested&&!g_ui->outcome;frame+=4){
  std::array<std::vector<uint8_t>,8> batches;
  // Every peer receives precisely the same complete input stream. Initial
  // logical cameras are explicit; the local device's projection is irrelevant.
  if(frame==0)for(int p:humans96){a_vector<uint8_t> out;bw_cmd cmd(out);cmd.eud_camera95({0,0});batches[p].assign(out.begin(),out.end());}
  if(frame==4&&potato96(map)){a_vector<uint8_t> out;bw_cmd cmd(out);easy_choice96(cmd);batches[0].assign(out.begin(),out.end());}
  if(frame>=120&&frame<=2400&&frame%120==0&&!potato96(map)&&!keys_demo100(map)&&(!futbol105(map)||(futbolInput.started&&frame>=320))&&(!god_tower105(map)||godInput.probeCreated)&&!movement.unit){a_vector<uint8_t> out;bw_cmd cmd(out);movement=normal_move96(cmd,input_owner97(map),false);batches[input_owner97(map)].assign(out.begin(),out.end());}
  if(frame==160&&training96(map)){a_vector<uint8_t> out;bw_cmd cmd(out);cmd.eud_chat96(reinterpret_cast<const uint8_t*>(chat96.data()),chat96.size());batches[0].assign(out.begin(),out.end());}
  if(keys_demo100(map)){a_vector<uint8_t> out;bw_cmd cmd(out);keys_input105(map,cmd,frame,movement,keyMovement);if(!out.empty())batches[0].assign(out.begin(),out.end());}
  if(futbol105(map)){a_vector<uint8_t> out;bw_cmd cmd(out);futbol_commands105(map,cmd,frame,futbolInput);if(!out.empty())batches[0].insert(batches[0].end(),out.begin(),out.end());}
  if(god_tower105(map)){a_vector<uint8_t> out;bw_cmd cmd(out);god_commands105(map,cmd,frame,godInput);if(!out.empty())batches[0].insert(batches[0].end(),out.begin(),out.end());}
  net_apply_all(batches);for(int i=0;i<4&&frame+i<requested&&!g_ui->outcome;i++){net_step();keys_observe105(map,g_ui->st.current_frame,keyMovement);futbol_observe105(map,futbolInput);god_observe105(map,godInput);hashes.push_back(net_hash());if(training96(map)&&frame>=160&&frame<224&&chat_event96()==1)chatSeen=true;}
  if(frame==400){auto before=world89();auto saved=net_save();net_restore(saved);verify_timing99();need96(world89()==before,"Viewpoint checkpoint changed simulation");need96(g_ui->rep.host_name98==expectedHost98,"Viewpoint save changed shared host identity");}
  if((frame+4)%120==0)std::cout<<"HEARTBEAT viewpoint="<<viewpoint<<" frame="<<g_ui->st.current_frame<<" hashes="<<hashes.size()<<"\n";
 }
 if(training96(map)&&requested>=240)need96(chatSeen,"Training chatEvent depends on local viewpoint");
 if(requested>=720){futbol_verify105(map,futbolInput);god_verify105(map,godInput);}
 return hashes;
}
// This separate terminal test does not replace the retained 1,600-frame solo
// gameplay gate. It proves the original no-opponent victory and its continuity.
static size_t original_trigger_offset105(int owner,size_t index){
 need96(index<g_ui->game_st.triggers.size(),"Original terminal trigger index is absent");
 size_t offset=0;for(int p=0;p<8;++p)for(const auto& rt:g_ui->st.running_triggers[p]){
  if(p==owner&&rt.t==&g_ui->game_st.triggers[index])return offset;
  offset+=2408;
 }need96(false,"Original terminal trigger has no initial player instance");return 0;
}
static uint32_t original_trigger_flags105(size_t offset){
 need96(offset+2408<=g_ui->st.eud95.triggers.size(),"Original terminal trigger storage is absent");
 const auto* b=g_ui->st.eud95.triggers.data()+offset+2376;
 return uint32_t(b[0])|(uint32_t(b[1])<<8)|(uint32_t(b[2])<<16)|(uint32_t(b[3])<<24);
}
static void futbol_terminal105(const std::string& map){
 need96(futbol105(map),"Terminal profile requires the unchanged original Futbol map");
 need96(timing_profile99==1&&provider_rate99==24,"Futbol terminal timing witness requires Classic/24");
 load96(map,0,true);need96(!net_active,"Futbol terminal profile requires closed-slot solo");
 need96(g_ui->game_st.triggers.size()>452,"Original Futbol trigger table changed");
 const auto& gate=g_ui->game_st.triggers[387];const auto& win=g_ui->game_st.triggers[452];
 const auto& red=gate.conditions[0];const auto& blue=gate.conditions[1];const auto& elapsed=gate.conditions[2];
 need96(red.type==3&&red.location==64&&red.group==18&&red.unit_id==37&&red.num_n==0&&red.count_n==1,
        "Original Futbol terminal Force1 condition changed");
 need96(blue.type==3&&blue.location==64&&blue.group==19&&blue.unit_id==37&&blue.num_n==10&&blue.count_n==0,
        "Original Futbol terminal Force2 condition changed");
 need96(elapsed.type==12&&elapsed.num_n==0&&elapsed.count_n==3&&gate.actions[1].type==4&&gate.actions[1].time_n==0,
        "Original Futbol terminal timing condition changed");
 need96(gate.actions[3].type==13&&gate.actions[3].group2_n==26&&gate.actions[3].num_n==4&&gate.actions[4].type==3,
        "Original Futbol terminal switch path changed");
 need96(win.conditions[0].type==11&&win.conditions[0].extra_n==26&&win.conditions[0].num_n==2&&win.actions[0].type==1,
        "Original Futbol terminal victory action changed");
 std::vector<uint64_t> hashes;std::vector<uint8_t> saved,terminal;futbol_input105 input;
 const size_t gateOffset=original_trigger_offset105(0,387),winOffset=original_trigger_offset105(0,452);
 int firstRed=0,firstBlue=-1,gateFrame=0,victorySwitchFrame=0;bool gateWaiting=false;
 for(int f=0;f<200&&!g_ui->outcome;++f){
  futbol_commands105(map,g_ui->cmds,g_ui->st.current_frame,input);tick96();hashes.push_back(sync89());
  const int frame=g_ui->st.current_frame;
  if(frame==20){firstRed=firstBlue=0;for(int p=0;p<8;++p)for(auto* u:ptr(g_ui->st.player_units[p]))
    if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,UnitTypes::Zerg_Zergling)){
     if(g_ui->st.players[p].force==1)++firstRed;if(g_ui->st.players[p].force==2)++firstBlue;
    }
   need96(firstRed>0&&firstBlue==0,"Solo terminal run has an opposing team or lacks the original player");
  }
  const uint32_t flags=g_ui->st.eud95.initialized?original_trigger_flags105(gateOffset):0;
  if(flags&1u){gateWaiting=true;if(!gateFrame)gateFrame=frame;}
  if(g_campaign->switches[26]&&!victorySwitchFrame)victorySwitchFrame=frame;
  if(frame==20)saved=save_game();
 }
 const int frames=g_ui->st.current_frame;
 std::cout<<"PHASE Futbol terminal gateFrame="<<gateFrame<<" switchFrame="<<victorySwitchFrame<<" terminalFrame="<<frames<<" outcome="<<g_ui->outcome<<"\n";
 need96(gateWaiting&&gateFrame==49&&victorySwitchFrame==51&&frames==51&&g_ui->outcome==1&&g_ui->st.players[0].victory_state==3,
        "Original no-opponent victory did not occur at its exact Classic timing");
 need96((original_trigger_flags105(gateOffset)&4u)!=0&&(original_trigger_flags105(winOffset)&8u)!=0,
        "Original terminal gate and victory trigger did not complete");
 need96(!saved.empty(),"Terminal test lacks its pre-victory saved checkpoint");
 terminal=world_bytes89();const auto replay=native_replay::save();need96(!replay.empty(),"Terminal test lacks a native replay");
 restore_game(saved);verify_timing99();need96(g_ui->st.current_frame==20&&!g_ui->outcome,"Terminal checkpoint did not restore before victory");
 while(g_ui->st.current_frame<frames&&!g_ui->outcome)tick96();
 need96(g_ui->st.current_frame==frames&&g_ui->outcome==1,"Saved terminal continuation changed victory timing");
 compare_world89(terminal,"Saved terminal continuation changed canonical world");
 native_replay::open(replay.data(),replay.size());verify_timing99();
 for(int f=0;f<frames;++f){native_step();need96(sync89()==hashes[f],"Terminal replay diverged at a simulation frame");}
 // Replay inspection intentionally suppresses the local outcome screen;
 // its canonical player result and completed original trigger must match.
 need96(g_ui->st.current_frame==frames&&g_ui->st.players[0].victory_state==3&&g_campaign->switches[26]
        &&(original_trigger_flags105(winOffset)&8u),"Terminal replay changed canonical victory state");
 std::cout<<"RESULT {\"testedBuild\":105,\"timingProfile\":"<<timing_profile99<<",\"providerTurnsPerSecond\":"<<provider_rate99
  <<",\"terminalValidation\":true,\"authoredEarlyVictory\":true,\"opposingTeamUnits\":"<<firstBlue<<",\"ownTeamUnits\":"<<firstRed
  <<",\"gateTriggerIndex\":387,\"victoryTriggerIndex\":452,\"gateFrame\":"<<gateFrame<<",\"victorySwitchFrame\":"<<victorySwitchFrame
  <<",\"frames\":"<<frames<<",\"outcome\":1,\"victoryState\":3,\"replayVictoryState\":3,\"saveFrame\":20,\"saveContinuationFrame\":"<<frames<<",\"saveContinuationVerified\":true"
  <<",\"replayVerified\":true,\"replayFrames\":"<<frames<<",\"fullPlaythrough\":false,\"checks\":"<<checks96<<"}\n";
}
static void god_terminal105(const std::string& map){
 need96(god_tower105(map)&&timing_profile99==2&&provider_rate99==24,"God Tower terminal witness requires its original map and Modern/24");
 const uint32_t nodeAddress=map.find("God Tower Defense.scx")!=std::string::npos?0x19bde2b4u:0x19b2488cu;
 load96(map,0,true);need96(!net_active,"God Tower terminal witness requires closed-slot solo");
 int pylons=0;for(int p=0;p<12;++p)pylons+=count89(UnitTypes::Protoss_Pylon,p);
 need96(pylons==1&&g_ui->st.current_gas[6]==0,"God Tower solo does not meet its original one-Pylon/early-round condition");
 std::vector<uint64_t> hashes;std::vector<uint8_t> saved;
 for(int f=0;f<10&&!g_ui->outcome;++f){tick96();hashes.push_back(sync89());if(g_ui->st.current_frame==1)saved=save_game();}
 need96(g_ui->st.current_frame==2&&g_ui->outcome==2&&g_ui->st.players[0].victory_state==2,"Original one-Pylon solo defeat timing changed");
 const auto* node=g_campaign->eud95_blob(nodeAddress,2408);need96(node!=nullptr,"Original one-Pylon defeat node is absent");
 const auto gas=g_campaign->eud95_decode_condition(nodeAddress+8),pylon=g_campaign->eud95_decode_condition(nodeAddress+28);
 need96(gas.type==4&&gas.group==6&&gas.count_n==1&&gas.num_n==1&&gas.extra_n==1,
        "Original solo gas condition changed");
 need96(pylon.type==3&&pylon.location==64&&pylon.group==17&&pylon.count_n==1&&pylon.unit_id==156&&pylon.num_n==10,
        "Original solo one-Pylon condition changed");
 const auto mark=g_campaign->eud95_decode_action(nodeAddress+328),defeat=g_campaign->eud95_decode_action(nodeAddress+360);
 need96(mark.type==45&&mark.group_n==13&&mark.extra_n==202&&mark.group2_n==200&&mark.num_n==7&&defeat.type==2,
        "Original solo defeat action chain changed");
 need96((g_campaign->eud95_le(node+2376)&9u)==9u&&g_campaign->deaths[0][202]==200,
        "Original solo defeat node did not execute its marker and terminal action");
 const auto terminal=world_bytes89(),replay=native_replay::save();need96(!saved.empty()&&!replay.empty(),"God terminal test lacks save/replay evidence");
 restore_game(saved);verify_timing99();need96(g_ui->st.current_frame==1&&!g_ui->outcome,"God terminal checkpoint did not restore before outcome");tick96();
 need96(g_ui->st.current_frame==2&&g_ui->outcome==2,"God terminal saved continuation changed defeat timing");compare_world89(terminal,"God terminal saved continuation changed canonical world");
 native_replay::open(replay.data(),replay.size());verify_timing99();for(int f=0;f<2;++f){native_step();need96(sync89()==hashes[f],"God terminal replay diverged");}
 need96(g_ui->st.current_frame==2&&g_ui->st.players[0].victory_state==2&&g_campaign->deaths[0][202]==200,
        "God terminal replay changed its canonical defeat marker/result");
 std::cout<<"RESULT {\"testedBuild\":105,\"timingProfile\":2,\"providerTurnsPerSecond\":24,\"terminalValidation\":true"
  <<",\"authoredSinglePlayerDefeat\":true,\"pylons\":1,\"roundGas\":0,\"terminalNode\":"<<nodeAddress<<",\"defeatCounter202\":200"
  <<",\"frames\":2,\"outcome\":2,\"victoryState\":2,\"replayVictoryState\":2,\"saveFrame\":1,\"saveContinuationFrame\":2"
  <<",\"saveContinuationVerified\":true,\"replayVerified\":true,\"replayFrames\":2,\"fullPlaythrough\":false,\"checks\":"<<checks96<<"}\n";
}
#include "native_eud_controls105.h"
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need96(argc>=4,"Usage: native-eud-maps105 CORE MAP smoke|solo|probe|viewpoints|futbol-terminal|god-terminal [FRAMES] [VIEWPOINT] [TIMING_PROFILE] [PROVIDER_RATE]");
 core89(argv[1]);std::string map=argv[2],mode=argv[3];int frames=argc>4?std::stoi(argv[4]):6000,viewpoint=argc>5?std::stoi(argv[5]):-1;
 timing_profile99=argc>6?std::stoul(argv[6]):1;provider_rate99=argc>7?std::stoul(argv[7]):24;
 need96(timing_profile99<=2,"Invalid explicit timing profile");
 if(mode=="smoke"||mode=="solo"||mode=="probe")smoke96(map,frames,viewpoint,mode=="solo",mode=="probe");
 else if(mode=="futbol-terminal")futbol_terminal105(map);
 else if(mode=="god-terminal")god_terminal105(map);
 else if(mode=="authored-controls")authored_controls105(map);
 else if(mode=="authored-controls-solo")authored_controls105(map,true);
 else if(mode=="authored-controls-lan")authored_controls105(map,false,true);
 else if(mode=="viewpoints"){
  load96(map);const auto humans=humans96;need96(humans.size()>1,"Viewpoint test needs two authored human slots");std::vector<uint64_t> first;
  for(int p:humans){auto hashes=viewpoint96(map,p,frames);if(first.empty())first=hashes;else need96(first==hashes,"Canonical EUD state depends on local viewpoint");}
  std::cout<<"RESULT {\"testedBuild\":105,\"timingProfile\":"<<timing_profile99<<",\"providerTurnsPerSecond\":"<<provider_rate99<<",\"viewpointFrames\":"<<first.size()<<",\"humanViewpoints\":"<<humans.size()<<",\"viewpointIndependent\":true,\"checks\":"<<checks96<<"}\n";
 }else throw std::runtime_error("Unknown original-map test mode");
 close_game();std::cout<<"PASS "<<checks96<<" original-map EUD checks\n";return 0;
}catch(const std::exception& e){dump96();std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
