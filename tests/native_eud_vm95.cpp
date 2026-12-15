// Original CC0 fixtures plus independent uint32 arithmetic expectations.
#define main vm95_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
#include <array>
#include <functional>
#include <limits>

static int checksVM95=0;
static void vm95_need(bool value,const char* message){++checksVM95;need89(value,message);}
static int vm95_bits(uint32_t value){int out;memcpy(&out,&value,4);return out;}
static constexpr uint32_t VM_DEATH=0x58a364u,VM_CP=0x6509b0u,VM_TRIG=0x10000000u;
static void vm95_load(const std::string& path,bool eud=true){
 close_game();open_archive(3,path);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true);
 vm95_need(g_campaign&&!g_campaign->melee_ai,"Generated EUD fixture did not launch as UMS");
 vm95_need(g_ui->game_st.eud_enabled95==eud,"Original fixture EUD detection differs");
}
static void vm95_step(){
 if(native_replay::is_active()){native_step();return;}
 if(g_ui->st.current_frame%4==0){collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;
  batch[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);}
 net_step();
}
static trigger::action vm95_action(uint32_t address,uint32_t amount,int modifier=7,uint32_t mask=0xffffffffu,bool masked=true){
 trigger::action a{};a.type=45;a.group_n=vm95_bits((address-VM_DEATH)/4);a.group2_n=vm95_bits(amount);a.num_n=modifier;
 if(masked){a.unk=0x4353;a.location=vm95_bits(mask);}return a;
}
static trigger::condition vm95_condition(uint32_t address,uint32_t amount,int comparison=10,uint32_t mask=0xffffffffu,bool masked=true){
 trigger::condition c{};c.type=15;c.group=vm95_bits((address-VM_DEATH)/4);c.count_n=vm95_bits(amount);c.num_n=comparison;
 if(masked){c.unk=0x4353;c.location=vm95_bits(mask);}return c;
}
static void vm95_execute(const trigger::action& a,int owner=0){
 state_functions::execute_trigger_struct ets{};running_trigger rt{};
 vm95_need(g_ui->execute_trigger_action(ets,owner,rt,rt.actions[0],a),"EUD arithmetic action unexpectedly waited");
}
static void vm95_fault(const std::function<void()>& fn,const char* context){
 bool rejected=false;try{fn();}catch(const std::exception& e){rejected=std::string(e.what()).find("EUD compatibility:")!=std::string::npos;}
 vm95_need(rejected,context);
}
static void vm95_arithmetic(const std::string& path){
 vm95_load(path);g_campaign->eud95_initialize();
 for(unsigned owner=0;owner<2;owner++){
  vm95_need(g_campaign->eud95_read_bytes(g_ui->st.eud95.heads[owner],4)==0x51a284u+12*owner,"First loaded trigger previous link does not point to TSList terminator");
  vm95_need(g_campaign->eud95_read_bytes(g_ui->st.eud95.tails[owner]+4,4)==~(0x51a284u+12*owner),"Last trigger next sentinel does not encode PTS last field");
 }
 for(unsigned owner=2;owner<8;owner++){
  vm95_need(g_ui->st.eud95.tails[owner]==0x51a284u+12*owner,"Empty trigger tail changed its PTS last-field sentinel");
  vm95_need(g_ui->st.eud95.heads[owner]==~(0x51a284u+12*owner),"Empty trigger head changed its high-bit sentinel");
 }
 vm95_need(g_ui->game_st.triggers[0].conditions[0].unk==0x4353,"Loader discarded condition EUDX mask marker");
 vm95_need(g_ui->game_st.triggers[0].actions[0].unk==0x4353,"Loader discarded action EUDX mask marker");
 constexpr uint32_t address=VM_DEATH+48*100;auto& storage=g_campaign->deaths[0][100];
 std::vector<uint32_t> masks={0,0xffffffffu,0x55555555u,0xaaaaaaaau,0x00ff0000u,0x0ff00ff0u};
 for(unsigned bit=0;bit<32;++bit)masks.push_back(uint32_t(1)<<bit);
 const std::array<uint32_t,8> values={0,1,0x7fffffffu,0x80000000u,0xffffffffu,0xa5a5a5a5u,0x01234567u,0xfedcba98u};
 for(auto mask:masks)for(auto before:values)for(auto amount:values){
  for(int modifier:{7,8,9}){
   storage=vm95_bits(before);vm95_execute(vm95_action(address,amount,modifier,mask));
   uint32_t part=before&mask,value=amount&mask;
   uint32_t after=modifier==7?value:modifier==8?part+value:part>value?part-value:0;
   uint32_t expected=(before&~mask)|(after&mask);
   vm95_need(uint32_t(storage)==expected,"EUDX Set/Add/Subtract differs from independent uint32 expectation");
  }
  storage=vm95_bits(before);
  for(int comparison:{0,1,10}){
   uint32_t actual=before&mask;bool expected=comparison==0?actual>=amount:comparison==1?actual<=amount:actual==amount;
   vm95_need(g_ui->test_trigger_condition(vm95_condition(address,amount,comparison,mask),0)==expected,
       "EUDX comparison lost a high bit, used signed ordering, or masked its threshold");
  }
 }
 // Unmasked 32-bit wrap/saturation and an explicit overflowing player selector.
 storage=vm95_bits(0xffffffffu);vm95_execute(vm95_action(address,1,8,0,false));vm95_need(storage==0,"Unmasked EUD Add did not wrap");
 storage=3;vm95_execute(vm95_action(address,9,9,0,false));vm95_need(storage==0,"Unmasked EUD Subtract did not saturate");
 auto wrap=vm95_action(VM_DEATH,0x89abcdefu,7,0,false);wrap.group_n=vm95_bits(0xfffffff4u);wrap.extra_n=1;
 vm95_execute(wrap);vm95_need(uint32_t(g_campaign->deaths[0][0])==0x89abcdefu,"Extended player/unit address arithmetic failed32bit wrap");
 vm95_execute(vm95_action(VM_CP,(address-VM_DEATH)/4,7,0,false));
 auto cp=vm95_action(address,0x10203040u);cp.group_n=13;cp.extra_n=0;
 vm95_execute(cp);vm95_need(uint32_t(storage)==0x10203040u,"CurrentPlayer memory indirection did not use mutable CP register");
 auto cpcond=vm95_condition(address,0x10203040u);cpcond.group=13;
 vm95_need(g_ui->test_trigger_condition(cpcond,0),"CurrentPlayer EUD read missed its indirect target");
 vm95_execute(vm95_action(VM_CP,0,7,0,false));
 // Disabled fields never evaluate unsupported addresses. Enabled ones fail
 // explicitly rather than aliasing host pointers or silently reading zero.
 auto disabled=vm95_condition(0x12345678u,0);disabled.flags=2;
 vm95_need(g_ui->test_trigger_condition(disabled,0),"Disabled EUD condition was evaluated");
 vm95_fault([&]{g_campaign->eud95_read(0x12345678u);},"Unknown virtual memory read did not fail explicitly");
 vm95_fault([&]{g_campaign->eud95_write(0x12345678u,1);},"Unknown virtual memory write did not fail explicitly");
 vm95_fault([&]{g_campaign->eud95_read(VM_TRIG+1);},"Unaligned virtual DWORD read was admitted");
 // Every partial blob write must change the incremental memory digest, and
 // restoring bytes must restore it exactly, including unaligned byte ranges.
 for(unsigned width:{1u,2u,3u,4u})for(unsigned alignment=0;alignment<4;++alignment){
  uint32_t at=VM_TRIG+800+alignment;auto previous=g_campaign->eud95_read_bytes(at,width);auto digest=g_ui->st.eud95.memory_hash;
  uint32_t changed=previous^(uint32_t(1)<<(8*width-1));g_campaign->eud95_write_bytes(at,changed,width);
  vm95_need(g_ui->st.eud95.memory_hash!=digest,"Partial EUD blob write did not affect memory digest");
  g_campaign->eud95_write_bytes(at,previous,width);vm95_need(g_ui->st.eud95.memory_hash==digest,"Restoring partial EUD blob bytes did not restore digest");
 }
 std::cout<<"PASS independent EUDX all32maskbits, unsigned comparisons, wrapping Add, saturating Subtract, CP, flags, bounds and partial-memory hashes\n";
}
static void vm95_flow(const std::string& path){
 vm95_load(path);std::vector<uint64_t> hashes;std::vector<uint8_t> snapshot,savedWorld;xy savedCamera;
 for(int i=0;i<120;i++){vm95_step();hashes.push_back(sync89());if(i==19){snapshot=net_save();savedWorld=world_bytes89();savedCamera=g_ui->screen_pos;}}
 vm95_need(g_ui->st.current_minerals[0]==1234,"Self-modified next-trigger action did not run or skipped node executed");
 vm95_need(g_ui->st.current_gas[0]==222,"Raw STR trigger node did not perform its authored resource action");
 vm95_need(uint32_t(g_campaign->deaths[0][100])==0x89abcdefu,"Scheduled trigger CP-indirect write failed");
 vm95_need(g_campaign->deaths[0][101]==55,"Raw STR payload's ordinary action did not execute");
 vm95_need(g_campaign->deaths[0][102]==77,"Self-modified later action in same trigger used stale decoded data");
 vm95_need(g_ui->st.eud95.payload_executed==1,"Raw STR node was skipped or executed repeatedly after disable");
 auto final=world_bytes89();auto replay=native_replay::save();vm95_need(!replay.empty(),"EUD VM flow did not record replay");
 net_restore(snapshot);compare_world89(savedWorld,"EUD snapshot changed immediately on restore");
 if(g_ui->screen_pos!=savedCamera)std::cerr<<"Camera expected="<<savedCamera.x<<','<<savedCamera.y<<" restored="<<g_ui->screen_pos.x<<','<<g_ui->screen_pos.y<<'\n';
 vm95_need(g_ui->screen_pos==savedCamera,"Same-view EUD checkpoint changed camera and will emit different synchronized input");
 for(int i=20;i<120;i++)vm95_step();compare_world89(final,"Self-modified trigger/STR/CP save continuation differs");
 native_replay::open(replay.data(),replay.size());for(int i=0;i<120;i++){vm95_step();vm95_need(sync89()==hashes[i],"Self-modified trigger flow replay differs");}
 compare_world89(final,"Self-modified trigger flow replay final state differs");
 std::cout<<"PASS raw STR nodes, next-pointer jumps, same-action-list mutation, CP writes, save continuation and120-frame exact replay\n";
}
static void vm95_players(const std::string& path){
 vm95_load(path);for(int i=0;i<2;i++)vm95_step();
 vm95_need(g_campaign->deaths[0][50]==100&&g_campaign->deaths[1][50]==100,"Per-owner CP did not reset for each player trigger list");
 vm95_need(g_campaign->deaths[1][51]==200&&g_campaign->deaths[2][51]==200,"CP changed to another player did not redirect ordinary Deaths action");
 vm95_need(g_campaign->deaths[0][51]==0,"CP redirected action also mutated original owner");
 for(int i=0;i<31;i++)vm95_step();vm95_need(g_campaign->deaths[0][50]==200&&g_campaign->deaths[1][50]==200,"Preserved per-owner triggers did not execute again");
 std::cout<<"PASS per-player trigger lists, CP ordinary-player redirection, preservation and repeated cadence\n";
}
static void vm95_flags(const std::string& path){
 vm95_load(path);for(int i=0;i<64;i++)vm95_step();
 vm95_need(g_campaign->deaths[0][110]==11,"Disabled memory condition prevented original action");
 vm95_need(g_campaign->deaths[0][111]==22,"Disabled memory action prevented following ordinary action");
 vm95_need(g_campaign->deaths[0][112]==33,"Zero condition terminator did not stop later memory condition");
 vm95_need(g_campaign->deaths[0][113]==0,"Zero action terminator did not stop later memory action");
 vm95_need(g_campaign->deaths[0][114]==55,"Disabled zero action terminated the list before its following action");
 std::cout<<"PASS disabled conditions/actions/triggers, unowned records, zero-opcode condition/action terminators\n";
}
static void vm95_wait(const std::string& path){
 vm95_load(path);std::vector<uint64_t> hashes;std::vector<uint8_t> snapshot;
 for(int i=0;i<240;i++){vm95_step();hashes.push_back(sync89());if(i==7)snapshot=net_save();}
 for(int p=0;p<2;p++){
  vm95_need(g_campaign->deaths[p][120]>1&&g_campaign->deaths[p][121]>1,"Preserved EUD Wait trigger never resumed/repeated");
  vm95_need(g_campaign->deaths[p][120]-g_campaign->deaths[p][121]<=1,"EUD Wait action cursor restarted or skipped after resume");
 }
 auto final=world_bytes89(),replay=native_replay::save();net_restore(snapshot);
 for(int i=8;i<240;i++)vm95_step();compare_world89(final,"Waiting EUD trigger save continuation differs");
 native_replay::open(replay.data(),replay.size());for(int i=0;i<240;i++){vm95_step();vm95_need(sync89()==hashes[i],"Waiting EUD trigger replay differs");}
 std::cout<<"PASS per-owner Wait cursor/flags, preserved repeat, mid-wait save continuation and240-frame exact replay\n";
}
static void vm95_lifecycle(const std::string& dir){
 auto run=[&](bool eud){
  vm95_load(dir+(eud?"/eud95-victory-eud.scx":"/eud95-victory-ordinary.scx"),eud);
  for(unsigned frame=0;frame<96;++frame)vm95_step();
  std::array<int,4> result{{g_ui->st.players[0].victory_state,g_ui->st.players[1].victory_state,g_campaign->deaths[0][130],g_campaign->deaths[1][130]}};
  vm95_need(result==std::array<int,4>{{3,2,1,1}},"Settled victory did not stop preserved triggers with the native winner/loser outcome");
  for(unsigned owner=0;owner<2;++owner){
   vm95_need(g_ui->st.running_triggers[owner].empty(),"Settled result retained a native trigger list");
   if(eud){const uint32_t last=0x51a284u+12u*owner;vm95_need(g_ui->st.eud95.heads[owner]==~last&&g_ui->st.eud95.tails[owner]==last,"Settled result retained its linked EUD trigger list");}
  }
  return result;
 };
 auto baseline=run(false);vm95_need(run(true)==baseline,"EUD result settlement differs from ordinary native triggers");
 vm95_load(dir+"/eud95-players.scx");for(unsigned frame=0;frame<4;++frame)vm95_step();
 g_ui->player_left(0);g_ui->player_dropped(1);
 for(unsigned owner=0;owner<2;++owner){const uint32_t last=0x51a284u+12u*owner;
  vm95_need(g_ui->st.running_triggers[owner].empty()&&g_ui->st.eud95.heads[owner]==~last&&g_ui->st.eud95.tails[owner]==last,"Leaving/dropped player retained a trigger list");}
 std::cout<<"PASS native/EUD victory parity, stopped preserved payload and exact empty list sentinels for settled/left/dropped players\n";
}
static void vm95_context_padding(const std::string& dir){
 vm95_load(dir+"/eud95-context-padding.scx");for(int i=0;i<2;i++)vm95_step();
 vm95_need(g_campaign->deaths[0][126]==123,"Unused player padding blocked an EPD-context trigger");
 vm95_need(g_campaign->switches[9],"SetSwitch consumed its unused player field");
 vm95_need(g_campaign->countdown_ms==17000&&!g_campaign->timer_paused,"Global timer/debug actions consumed unused player fields");
 vm95_load(dir+"/eud95-relative-give.scx");bool rejected=false;
 try{for(int i=0;i<4;i++)vm95_step();}catch(const std::exception& e){rejected=std::string(e.what()).find("action player context")!=std::string::npos;}
 vm95_need(rejected,"Give Units to CurrentPlayer silently ignored an invalid CP target");
 std::cout<<"PASS unused condition/action padding under EPD CP, global switch/timer actions, and relative Give destination validation\n";
}
static void vm95_disabled_zero_detection(const std::string& dir){
 for(bool disabled:{false,true}){
  vm95_load(dir+(disabled?"/eud95-detect-disabled-zero.scx":"/eud95-detect-zero-stop.scx"),disabled);
  auto chk=read_asset(3,"staredit/scenario.chk");
  vm95_need(ums_map_uses_eud95(chk.data(),chk.size())==disabled,"Admission scanner mishandled disabled versus terminating zero action");
  for(int i=0;i<2;i++)vm95_step();
  vm95_need(g_campaign->deaths[0][127]==(disabled?777:0),"Disabled-zero EUD detection disagreed with actual action execution");
 }
 std::cout<<"PASS EUD solely behind disabled-zero action detected/executed, ordinary zero still terminates\n";
}
static void vm95_unit_readshadow(const std::string& dir){
 vm95_load(dir+"/eud95-arithmetic.scx");g_campaign->eud95_initialize();
 std::vector<uint32_t> addresses={0x628438u,0x628430u,0x6283ecu,0x6283f0u,0x6283f4u};
 for(uint32_t at=0x6283f8u;at<0x628428u;at+=4)addresses.push_back(at);
 unsigned live=0;
 for(auto* u:ptr(g_ui->st.visible_units)){
  ++live;const auto base=g_ui->eud95_unit_pointer(u);
  for(uint32_t field:{0u,4u,12u,0x24u,0x2cu,0x64u,0x68u,0x6cu,0x94u})addresses.push_back(base+field);
  const uint32_t hp=uint32_t(u->hp.raw_value);vm95_need(hp>256,"Writable HP fixture is unhealthy");
  vm95_execute(vm95_action(base+8,hp-256,7,0,false));
  vm95_need(uint32_t(u->hp.raw_value)==hp-256&&g_campaign->eud95_read_shadow.empty(),"Writable HP incorrectly used the read-only shadow");
  vm95_execute(vm95_action(base+8,hp,7,0,false));
  vm95_need(uint32_t(u->hp.raw_value)==hp,"Live HP write did not restore its native value");
 }
 vm95_need(live>=2,"Structural-pointer fixture lacks linked live units");
 for(auto address:addresses){
  uint32_t before=0;vm95_need(g_ui->eud95_read_unit_dword(address,before),"Structural pointer has no native read adapter");
  uint32_t bit=before?(before&(~before+1u)):1u;
  vm95_execute(vm95_action(address,bit,before?9:7,0,false));
  vm95_need(g_campaign->eud95_read(address)==(before?before-bit:1u),"Structural-pointer destructive read lost its temporary value");
  uint32_t native=0;vm95_need(g_ui->eud95_read_unit_dword(address,native)&&native==before,"Virtual bit reader changed native unit-list or sprite structure");
  vm95_execute(vm95_action(address,before?bit:0u,before?8:7,0,false));
  vm95_need(g_campaign->eud95_read(address)==before&&g_campaign->eud95_read_shadow.empty(),"Restored structural pointer left transient state behind");
 }
 auto saved=net_save(),expected=world_bytes89();net_restore(saved);compare_world89(expected,"Structural bit readers changed saveable native lists");
 vm95_load(dir+"/eud95-readonly-head.scx");uint32_t before=0;
 vm95_need(g_ui->eud95_read_unit_dword(0x628430u,before)&&before,"Persistent-head fixture has no visible unit");
 bool rejected=false;try{for(int i=0;i<4;i++)vm95_step();}catch(const std::exception& e){rejected=std::string(e.what()).find("persistent write to read-only data")!=std::string::npos;}
 vm95_need(rejected,"Persistent unit-list mutation was accepted at pass completion");
 uint32_t after=0;vm95_need(g_ui->eud95_read_unit_dword(0x628430u,after)&&after==before,"Rejected list mutation corrupted the native visible list");
 std::cout<<"PASS destructive unit-list/count/CUnit-next/sprite/player-link/type/buttonset/cloak/movement/derived reads, live HP writes, exact restoration, unchanged native structures and persistent-write rejection\n";
}
static void vm95_readshadow(const std::string& dir){
 vm95_load(dir+"/eud95-readshadow.scx");const auto archive=g_ui->game_st.eud_archive95;
 for(int i=0;i<120;i++)vm95_step();
 vm95_need(g_campaign->deaths[0][125]==99,"Destructive frame/archive read did not observe its temporary value");
 vm95_need(g_ui->st.current_frame==120,"Temporary EUD frame read changed canonical simulation clock");
 vm95_need(g_ui->game_st.eud_archive95==archive,"Temporary archive read changed original map identity bytes");
 vm95_need(g_campaign->eud95_read(0x57f23cu)==120,"Restored frame read stopped tracking simulation clock");
 vm95_need(g_campaign->eud95_read(0x4fe544u)==0x15021a00u,"Archive import pointer was not restored");
 vm95_need(g_campaign->eud95_read(0x30001000u)==0x1a51504du,"Original archive header was not restored");
 auto original=net_save();auto expected=world_bytes89();net_restore(original);
 compare_world89(expected,"Read-only extraction left unsupported state outside its trigger pass");
 for(const char* name:{"readonly-write","readonly-wait"}){
  vm95_load(dir+"/eud95-"+name+".scx");bool rejected=false;
  try{for(int i=0;i<4;i++)vm95_step();}catch(const std::exception& e){rejected=std::string(e.what()).find("persistent write to read-only data")!=std::string::npos;}
  vm95_need(rejected,"Persistent or waiting read-only mutation was silently admitted");
  vm95_need(g_ui->st.current_frame==2,"Rejected read-only write altered canonical frame counter");
 }
 std::cout<<"PASS destructive frame/import/archive-header reads, restoration, canonical clock, save state, and persistent/waiting-write rejection\n";
}
static void vm95_loop(const std::string& path){
 vm95_load(path);bool bounded=false;try{for(int i=0;i<4;i++)vm95_step();}catch(const std::exception& e){bounded=std::string(e.what()).find("trigger execution budget")!=std::string::npos;}
 vm95_need(bounded,"Self-looping virtual trigger did not stop with a bounded execution error");
 std::cout<<"PASS bounded self-loop error without executing native code\n";
}
static std::vector<uint32_t> vm95_ordinary(const std::string& path,bool eud){
 vm95_load(path,eud);for(int i=0;i<120;i++)vm95_step();std::vector<uint32_t> result;
 for(int p=0;p<12;p++){result.push_back(g_ui->st.current_minerals[p]);result.push_back(g_ui->st.current_gas[p]);for(int u=0;u<233;u++)result.push_back(uint32_t(g_campaign->deaths[p][u]));}
 for(auto* u:ptr(g_ui->st.visible_units)){result.push_back(int(u->unit_type->id));result.push_back(u->owner);result.push_back(u->position.x);result.push_back(u->position.y);result.push_back(u->hp.raw_value);}
 if(!eud)vm95_need(!g_ui->st.eud95.initialized&&g_ui->st.eud95.triggers.empty(),"Ordinary UMS unexpectedly allocated EUD VM memory");
 return result;
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);vm95_need(argc==3,"Usage native-eud-vm95 CORE_DIR FIXTURE_DIR");core89(argv[1]);std::string dir=argv[2];
 vm95_arithmetic(dir+"/eud95-arithmetic.scx");vm95_flow(dir+"/eud95-flow.scx");vm95_players(dir+"/eud95-players.scx");vm95_flags(dir+"/eud95-flags.scx");vm95_wait(dir+"/eud95-wait.scx");vm95_lifecycle(dir);vm95_context_padding(dir);vm95_disabled_zero_detection(dir);vm95_unit_readshadow(dir);vm95_readshadow(dir);vm95_loop(dir+"/eud95-loop.scx");
 auto ordinary=vm95_ordinary(dir+"/eud95-ordinary.scx",false),eud=vm95_ordinary(dir+"/eud95-ordinary-eud.scx",true);vm95_need(ordinary==eud,"Ordinary actions differ when run beside an inert EUD trigger");
 close_game();std::cout<<"RESULT {\"checks\":"<<checksVM95<<",\"all32MaskBits\":true,\"sameTriggerSelfModification\":true,\"strPayload\":true,\"replayFrames\":360,\"waitContinuation\":true,\"readOnlyExtraction\":true,\"boundedSelfLoop\":true,\"saveContinuation\":true,\"ordinaryScenarioParity\":true}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
