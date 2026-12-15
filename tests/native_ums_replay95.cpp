// UMS replay/seek regression with original generated scenarios and caller-owned
// game archives. No claims of parity with replays from Blizzard's executable.
#define main replay81_historic_main
#include "native_replay81.cpp"
#undef main
#include <map>

struct UmsReplay89 {
 std::vector<uint8_t> bytes;
 a_vector<uint8_t> properties;
 std::vector<uint64_t> sync,world;
 int frames=0;bool network=false;
};
static uint64_t ums_world89(){
 std::vector<uint8_t> bytes;native_save::Codec c(false,bytes,g_ui->st);c.world();
 c.fields(g_ui->current_action_state.selection,g_ui->current_action_state.control_groups);
 if(g_campaign){auto& a=*g_campaign;
  c.fields(a.units_paused,a.countdown_ms,a.timer_paused,a.deaths,a.scores,a.counted_deaths,a.switches,a.kills,
   a.towns,a.threads,a.spawned,a.ai_actions,a.ai_error,a.ai_trace,a.ai_clock,a.ai_random,a.defence_alerts,a.defence_lists96,a.defence_scripted97,a.defence_regions97,a.panic_blocks97,a.resource_guards97);
  c.fields(a.use_map_settings,a.network_scenario,a.scenario_paused_frames,a.timer_visible,a.scenario_boards,a.scenario_objectives,a.scenario_speech_muted);
 }
 return native_save::hash(bytes);
}
static std::array<int,12> map_slots89(const a_vector<uint8_t>& chk,const char* tag){
 std::array<int,12> slots{};
 for(size_t at=0;at+8<=chk.size();){size_t n=native_replay::u32(chk.data()+at+4);check(n<=chk.size()-at-8,"Bad original fixture CHK");
  if(n>=12&&!memcmp(chk.data()+at,tag,4))for(int i=0;i<12;i++)slots[i]=chk[at+8+i];at+=8+n;}
 return slots;
}
static void ums_init89(const std::string& map,bool network){
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");
 auto owners=map_slots89(chk,"OWNR"),sides=map_slots89(chk,"SIDE");int races[8]{},controllers[8]{};
 for(int i=0;i<8;i++){races[i]=sides[i]<3?sides[i]:1;
  if(owners[i]==5||owners[i]==1)controllers[i]=2;
  else if(owners[i]==6||owners[i]==2)controllers[i]=i==0||network?1:0;}
 configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true);
 check(g_campaign&&g_campaign->use_map_settings&&!g_campaign->melee_ai,"UMS replay fixture launched with melee rules");
 check(g_campaign->threads.empty(),"UMS fixture auto-started an unrequested AI script");
 check(native_replay::recording.present,"UMS fixture is not recording");
}
static UmsReplay89 record_ums89(const std::string& map,bool network=false,bool classic=false){
 ums_init89(map,network);
 if(classic){
  // A footerless replay represents the original classic pools and wire format.
  // Do not strip the compatibility footer from current extended native input.
  check(g_ui->st.units_container.size<=1700&&g_ui->st.sprites_container.size<=2500&&g_ui->st.images_container.size<=5000&&g_ui->st.orders_container.size<=2000,"Classic fixture exceeds legacy pools");
  g_ui->st.units_container.allocation_limit=1700;g_ui->st.sprites_container.allocation_limit=2500;
  g_ui->st.images_container.allocation_limit=5000;g_ui->st.orders_container.allocation_limit=2000;
  g_ui->rep.setup_info.extended_unit_limits=false;native_replay::recording.extended=false;
 }
 UmsReplay89 ref;ref.network=network;ref.properties=g_campaign->properties;
 auto* mover=unit(UnitTypes::Terran_Marine);if(!mover)mover=unit(UnitTypes::Terran_SCV);
 check(mover!=nullptr,"Original UMS replay fixture has no command unit");
 auto id=g_ui->get_unit_id(mover);auto start=mover->position;
 ref.sync.push_back(sync_hash());ref.world.push_back(ums_world89());
 for(int frame=0;frame<1800&&!g_ui->outcome;frame++){
  a_vector<uint8_t> input;bw_cmd cmd(input);
  if(frame==0){if(classic){classic_select93(cmd,mover);classic_order93(cmd,Orders::Move,start+xy(64,0));}else{uint32_t selected=id.raw_value;cmd.select(&selected,1);cmd.order(Orders::Move,start+xy(64,0),0,false);}}
  // Deliberately use the restored action selection at a later command boundary.
  if(frame==1500){if(classic)classic_order93(cmd,Orders::Move,start+xy(32,32));else cmd.order(Orders::Move,start+xy(32,32),0,false);}
  if(network){if(frame%4==0){std::array<std::vector<uint8_t>,8> batch;batch[0].assign(input.begin(),input.end());net_apply_all(batch);}net_step();}
  else {g_ui->outgoing.insert(g_ui->outgoing.end(),input.begin(),input.end());native_step();}
  ref.sync.push_back(sync_hash());ref.world.push_back(ums_world89());
 }
 ref.frames=g_ui->st.current_frame;check(ref.frames>=1400,"UMS replay fixture ended too early");
 check(g_campaign->deaths[0][227]==10,"UMS fixture did not execute its force-owned state variable");
 if(map.find("settings")!=std::string::npos){auto* wraith=unit(UnitTypes::Terran_Wraith);
  check(wraith&&g_ui->u_invincible(wraith)&&wraith->hp==wraith->unit_type->hitpoints/2,"UMS fixture did not apply its nonzero UPRP spawn properties");}
 check(g_campaign->ai_error.empty(),"UMS replay fixture reported an AI error");
 ref.bytes=native_replay::save();check(!ref.bytes.empty(),"UMS replay file is empty");
 auto p=native_replay::parse(ref.bytes.data(),ref.bytes.size());
 check(p.use_map_settings&&p.frames==ref.frames&&p.actions.size()>10,"UMS replay metadata or real input is missing");
 check(p.rules.network==network,"UMS replay lost its network-mode flag");
 check(p.header[137]==0&&p.header[138]==0,"UMS replay changed victory/resource settings");
 auto info=native_replay::info(ref.bytes.data(),ref.bytes.size());auto first=info.substr(0,info.find('\n'));
 check(first.size()>=4&&first.substr(first.size()-4)=="\t1\t0","UMS replay info lacks mode/recorded-owner columns");
 if(network){auto another=ref.bytes;another[p.classicSize+33]=1;rehash(another);info=native_replay::info(another.data(),another.size());first=info.substr(0,info.find('\n'));
  check(first.substr(first.size()-4)=="\t1\t1","Replay info ignored the recorded second-human viewpoint");}
 return ref;
}
static void verify_ums89(const UmsReplay89& ref){
 auto frame=g_ui->st.current_frame;check(frame>=0&&frame<=ref.frames,"UMS seek escaped replay bounds");
 check(sync_hash()==ref.sync[frame],"UMS replay/seek changed simulation, triggers or commands");
 check(ums_world89()==ref.world[frame],"UMS replay/seek changed serialized scenario state");
 check(g_campaign&&g_campaign->use_map_settings&&!g_campaign->melee_ai&&g_campaign->ai_error.empty(),"UMS seek lost scenario mode or started melee AI");
 check(g_campaign->network_scenario==ref.network&&g_campaign->properties==ref.properties,"UMS seek lost network rules or spawn-property records");
 check(g_ui->outgoing.empty()&&g_ui->spectator&&!g_ui->rep_on,"UMS seek escaped read-only playback");
}
static void seek_ums89(const UmsReplay89& ref,int target){
 native_replay::seek(target);int pumps=0;
 while(native_replay::seeking){native_replay::pump_seek();check(g_campaign->events.empty(),"UMS seek retained stale text or portrait events");check(++pumps<10000,"UMS seek did not converge");}
 check(g_ui->st.current_frame==target,"UMS seek finished at wrong frame");verify_ums89(ref);
 check(g_campaign->events.empty(),"UMS seek completion retained stale scenario events");
}
static void exercise_ums89(const UmsReplay89& ref,const char* label,bool footerless){
 auto bytes=ref.bytes;auto p=native_replay::parse(bytes.data(),bytes.size());
 if(footerless)bytes.resize(p.classicSize);
 auto info=native_replay::info(bytes.data(),bytes.size());auto first=info.substr(0,info.find('\n'));
 check(first.size()>=4&&first.substr(first.size()-4)=="\t1\t0","Footerless replay info disagrees with its opening viewpoint");
 native_replay::open(bytes.data(),bytes.size());verify_ums89(ref);
 check(g_campaign->properties.size()==1280,"UMS replay omitted Create Unit With Properties data");
 for(int i=0;i<ref.frames;i++){native_step();verify_ums89(ref);}
 // Switching perspectives projects presentation state, without changing any
 // player's objectives, mute flags, leaderboard or the simulation.
 auto beforeView=ums_world89();native_replay::set_view(1);
 check(g_campaign->objectives==g_campaign->scenario_objectives[1]&&g_ui->campaign_speech_muted==g_campaign->scenario_speech_muted[1],"UMS replay viewpoint has stale objectives/mute state");
 check(ums_world89()==beforeView,"UMS viewpoint changed per-owner scenario state");native_replay::set_view(-1);
 if(ref.network){
  auto emit=[](){trigger::action text{};text.type=9;text.string_index=7;g_campaign->on_scenario_action(0,text);text.string_index=8;g_campaign->on_scenario_action(1,text);};
  for(int view:{0,1,-1}){native_replay::set_view(view);emit();bool first=g_campaign->events.find("9\t7\t")!=a_string::npos,second=g_campaign->events.find("9\t8\t")!=a_string::npos;
   check(first==(view==0)&&second==(view==1),"Scenario text events escaped the followed player");}
  check(ums_world89()==beforeView,"Replay event filtering changed per-owner scenario state");
 }
 g_campaign->events="9\t7\t0\t0\t0\n";
 for(int target:{1600,1499,1500,1501,64,0,720,ref.frames,145})seek_ums89(ref,std::min(ref.frames,target));
 native_replay::checkpoints.clear();native_replay::checkpoint_disabled=true;seek_ums89(ref,0);seek_ums89(ref,std::min(ref.frames,1501));
 auto before=ums_world89();openbw_render(42000.0);check(ums_world89()==before,"UMS post-seek renderer changed simulation");
 std::cout<<"PASS UMS replay "<<label<<" footerless="<<footerless<<" frames="<<ref.frames<<" linear+seek parity, action cursor, per-owner waits, UPRP and reload fallback\n";
}
static void ums_admission89(const UmsReplay89& ref){
 auto parsed=native_replay::parse(ref.bytes.data(),ref.bytes.size());
 auto changed=ref.bytes;changed[parsed.classicSize+229]=2;rehash(changed);
 rejected([&]{native_replay::parse(changed.data(),changed.size());},"Non-boolean replay network mode accepted");
 changed=ref.bytes;changed[parsed.classicSize+230]=2;rehash(changed);
 rejected([&]{native_replay::parse(changed.data(),changed.size());},"Non-boolean extended capacity flag accepted");
 changed=ref.bytes;put32(changed,parsed.classicSize+8,native_replay::ENGINE-1);rehash(changed);
 bool oldRejected=false;try{native_replay::parse(changed.data(),changed.size());}catch(const std::exception& e){oldRejected=std::string(e.what()).find("different version of the app")!=std::string::npos;}
 check(oldRejected,"Older StarDroid replay footer lacks explicit version rejection");
 auto bad=parsed;bad.header[137]=1;auto bytes=classic(bad);
 rejected([&]{native_replay::parse(bytes.data(),bytes.size());},"UMS replay with melee victory rules accepted");
 bad=parsed;bad.header[625]=2;bytes=classic(bad);
 rejected([&]{native_replay::parse(bytes.data(),bytes.size());},"Invalid UMS starting-unit flag accepted");
 bad=parsed;bad.header[161+6*36+9]=7;bytes=classic(bad);
 rejected([&]{native_replay::parse(bytes.data(),bytes.size());},"Unresolved UMS computer race accepted");
 changed=ref.bytes;changed[parsed.classicSize+37]=3;rehash(changed);
 rejected([&]{native_replay::parse(changed.data(),changed.size());},"Invalid UMS alliance state accepted");
 std::cout<<"PASS UMS replay admission: network flag, victory mode, starting units and computer race\n";
}
static void ums_compatibility89(){
 std::vector<uint8_t> chk(2408);memcpy(chk.data(),"TRIG",4);put32(chk,4,2400);
 chk[8+2372]=1;chk[8+15]=15;put32(chk,8+4,13);chk[8+12]=229;
 auto detected=[](const std::vector<uint8_t>& bytes,bool expected,const char* why){
  validate_ums_map_compatibility(bytes.data(),bytes.size());
  check(ums_map_uses_eud95(bytes.data(),bytes.size())==expected,why);
 };
 detected(chk,false,"Standard Any Unit group incorrectly marked EUD");
 auto bad=chk;put32(bad,8+4,1000000);detected(bad,true,"Extended Deaths player not detected");
 bad=chk;bad[8+12]=228;detected(bad,true,"Extended Deaths unit not detected");
 bad=chk;bad[8+18]='S';bad[8+19]='C';detected(bad,true,"Masked Deaths not detected");
 bad[8+17]=2;detected(bad,false,"Disabled EUD condition incorrectly activated VM");
 bad[8+17]=0;bad[8+2372]=0;detected(bad,false,"Unowned EUD trigger incorrectly activated VM");
 bad[8+2372]=1;put32(bad,8+2368,8);detected(bad,false,"Disabled EUD trigger incorrectly activated VM");
 bad=chk;auto action=8+320;bad[action+26]=45;put32(bad,action+16,0xffffffffu);bad[action+24]=227;
 detected(bad,true,"Extended SetDeaths player not detected");
 bad[action+28]=2;detected(bad,false,"Disabled extended action incorrectly activated VM");
 // A protected CHK jumps back into a section inside the preceding payload.
 std::vector<uint8_t> protectedChk(2424);memcpy(protectedChk.data(),"JUNK",4);put32(protectedChk,4,2408);
 memcpy(protectedChk.data()+8,chk.data(),chk.size());put32(protectedChk,16+4,1000000);
 memcpy(protectedChk.data()+2416,"BACK",4);put32(protectedChk,2420,uint32_t(-2416));
 detected(protectedChk,true,"Signed CHK jump bypassed EUD detection");
 put32(protectedChk,16+4,13);detected(protectedChk,false,"Protected standard trigger incorrectly detected EUD");
 std::cout<<"PASS raw UMS EUD detection/admission: standard groups, extended selectors, masks, disabled/unowned records and bounded protected-CHK jumps\n";
}

int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);check(argc==3||argc==4,"Usage: native-ums_replay89 CORE_DIR FIXTURE_DIR [MELEE_MAP]");
 ums_compatibility89();
 std::string core=argv[1],fixtures=argv[2];open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
 auto settings=record_ums89(fixtures+"/ums89-settings.scx");exercise_ums89(settings,"settings",false);
 auto stripped=settings.bytes;auto settingsHeader=native_replay::parse(stripped.data(),stripped.size());stripped.resize(settingsHeader.classicSize);
 bool extendedRejected=false;try{native_replay::parse(stripped.data(),stripped.size());}catch(const std::exception& e){extendedRejected=std::string(e.what()).find("Extended commands require")!=std::string::npos;}
 check(extendedRejected,"Current extended replay lost its required footer admission guard");
 auto classicSettings=record_ums89(fixtures+"/ums89-settings.scx",false,true);exercise_ums89(classicSettings,"settings",true);ums_admission89(classicSettings);
 auto protectedSettings=classicSettings;auto parsed=native_replay::parse(classicSettings.bytes.data(),classicSettings.bytes.size());auto original=std::move(parsed.map);
 parsed.map.resize(original.size()+16);memcpy(parsed.map.data(),"JUNK",4);
 for(int i=0;i<4;i++)parsed.map[4+i]=uint8_t(original.size()>>(i*8));
 std::copy(original.begin(),original.end(),parsed.map.begin()+8);size_t back=original.size()+8;
 memcpy(parsed.map.data()+back,"BACK",4);uint32_t jump=uint32_t(-int64_t(original.size()+8));
 for(int i=0;i<4;i++)parsed.map[back+4+i]=uint8_t(jump>>(i*8));
 protectedSettings.bytes=classic(parsed);exercise_ums89(protectedSettings,"protected-chunk-layout",true);
 auto defense=record_ums89(fixtures+"/ums89-defense.scx");exercise_ums89(defense,"defense-waves",false);
 auto network=record_ums89(fixtures+"/ums89-settings.scx",true);exercise_ums89(network,"two-human-network",false);auto classicNetwork=record_ums89(fixtures+"/ums89-settings.scx",true,true);exercise_ums89(classicNetwork,"two-human-network",true);
 for(const char* variant:{"settings-human-only","settings-neutral-computer","settings-neutral-human","settings-user-select"}){
  auto path=fixtures+"/ums89-"+variant+".scx";std::ifstream input(path,std::ios::binary);check(input.good(),"Missing required UMS replay variant; regenerate fixtures");
  auto ref=record_ums89(path);exercise_ums89(ref,variant,false);auto classicRef=record_ums89(path,false,true);exercise_ums89(classicRef,variant,true);
 }
 if(argc==4){close_game();open_archive(3,argv[3]);auto melee=roundtrip(1,1,true,false,false,false,true);malformed(melee);classic_human();}
 close_game();std::cout<<"PASS "<<checks<<" UMS replay checks\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}
