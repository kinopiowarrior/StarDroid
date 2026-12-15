#define main location105_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==105,"Location consumer evidence requires ENGINE105");
static unsigned checks105=0,saveFrames105=0,replayFrames105=0;
static void need105(bool ok,const char*why){++checks105;need89(ok,why);}
static void load105(const std::string&file,int viewer=0,unsigned timing=1,int interfaceMode=0){
 close_game();open_archive(3,file);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,interfaceMode,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
}
static void tick105(){if(g_ui->st.current_frame%native_network_turn_frames97==0){std::array<std::vector<uint8_t>,8>batch;net_apply_all(batch);}net_step();}
static trigger::action action105(unsigned type,uint32_t source,uint32_t dest,unsigned unit=0){trigger::action a{};a.type=type;a.location=int32_t(source);a.group2_n=int32_t(dest);a.group_n=0;a.extra_n=unit;a.num_n=1;return a;}
static void apply105(const trigger::action&a){state_functions::execute_trigger_struct ets{};running_trigger rt{};running_trigger::action ra{};need105(g_campaign->execute_trigger_action(ets,0,rt,ra,a),"Native location action unexpectedly waited");}
static std::vector<uint8_t> beacon_pixels105(){auto&c=*g_campaign;auto*u=find89(UnitTypes::Special_Terran_Beacon,0);need105(u&&u->sprite&&u->sprite->main_image,"Missing actual beacon image");c.screen_pos=xy(0,0);std::vector<uint8_t>pixels(c.screen_width*c.screen_height,37);const auto hash=sync89();c.draw_image(u->sprite->main_image,pixels.data(),c.screen_width,0);need105(sync89()==hash,"Beacon rendering changed simulation");return pixels;}
static void operands105(const std::string&file){
 load105(file);auto&c=*g_campaign;c.eud95_initialize();c.st.trigger_timer=1000000;
 need105(c.st.locations[0].area.from==xy(0,0)&&c.st.locations[0].area.to==xy(2048,2048)&&c.st.locations[63].area.from==xy(0,0)&&c.st.locations[63].area.to==xy(2048,2048),"Fixture source1/Anywhere64 was not authored as full map");
 c.st.locations[254].area=rect{xy(0,0),xy(2048,2048)};auto clean=net_save();
 for(unsigned source:{1u,64u,255u}){
  net_restore(clean);apply105(action105(38,source,2));const auto expected=world_bytes89();
  need105((g_ui->st.locations[1].area.from+g_ui->st.locations[1].area.to)/2==xy(256,256),"Ordinary MoveLocation failed unit center");
  for(uint32_t high:{0u,0x100u,0x7f000000u,0x80000000u,0xffffff00u}){net_restore(clean);auto a=action105(38,high|source,2);apply105(a);need105(uint32_t(a.location)==(high|source)&&a.group2_n==2,"MoveLocation changed raw authored fields");compare_world89(expected,"MoveLocation BYTE source differs from ordinary source");}
 }
 for(unsigned source:{1u,64u,255u})for(unsigned dest:{1u,3u,255u}){
  net_restore(clean);const auto old=find89(UnitTypes::Terran_Marine,0)->sprite->position;apply105(action105(39,source,dest));const auto expected=world_bytes89();need105(find89(UnitTypes::Terran_Marine,0)->sprite->position!=old,"Ordinary MoveUnit failed to move native sprite");
  for(uint32_t high:{0u,0x100u,0x7f000000u,0x80000000u,0xffffff00u}){net_restore(clean);auto a=action105(39,high|source,high|dest);apply105(a);need105(uint32_t(a.location)==(high|source)&&uint32_t(a.group2_n)==(high|dest),"MoveUnit changed raw authored operands");compare_world89(expected,"MoveUnit BYTE operands differ from ordinary action");}
 }
 net_restore(clean);const auto unmoved=world_bytes89();
 for(unsigned type:{38u,39u})for(uint32_t source:{0u,256u,0xffffff00u}){apply105(action105(type,source,3));compare_world89(unmoved,"Zero source BYTE was not an inert action");}
 for(uint32_t dest:{0u,256u,0xffffff03u,0x80000002u}){apply105(action105(38,64,dest));compare_world89(unmoved,"MoveLocation destination DWORD was incorrectly narrowed");}
 g_campaign->st.locations.emplace_back();g_campaign->st.locations.back().area=rect{xy(900,900),xy(940,940)};const auto wideTable=world_bytes89();apply105(action105(38,64,256));compare_world89(wideTable,"MoveLocation accepted destination256 from a256-record MRGN table");g_campaign->st.locations.pop_back();
 apply105(action105(39,64,0));compare_world89(unmoved,"Zero MoveUnit destination DWORD was not inert");
 for(uint32_t dest:{256u,0xffffff00u,0x80000000u}){bool rejected=false;try{apply105(action105(39,64,dest));}catch(const std::runtime_error&ex){rejected=std::string(ex.what()).find("MoveUnit destination low byte zero")!=std::string::npos;}need105(rejected,"Unsupported MoveUnit location256 was not rejected explicitly");compare_world89(unmoved,"Rejected MoveUnit destination mutated world");}
 // Action42 shares a host branch but retains its own full-width source.
 auto*trap=g_campaign->create_initial_unit(g_campaign->get_unit_type(UnitTypes::Special_Floor_Gun_Trap),xy(900,700),0);need105(trap,"Missing native trap fixture");auto a=action105(42,64,0,unsigned(UnitTypes::Special_Floor_Gun_Trap));a.num_n=4;apply105(a);need105(!g_campaign->u_disabled(trap),"Ordinary DoodadState enable failed");
 auto unchanged=world_bytes89();a.location=int32_t(0xffffff40u);a.num_n=5;apply105(a);compare_world89(unchanged,"Unrelated DoodadState source was narrowed");a.location=64;apply105(a);need105(g_campaign->u_disabled(trap)&&trap->order_type==trap->unit_type->return_to_idle,"Ordinary DoodadState disable/order failed");a.num_n=4;apply105(a);need105(!g_campaign->u_disabled(trap),"Ordinary DoodadState re-enable failed");
 std::cout<<"PASS native source BYTE aliases, source1/64/255, independent destination widths, atomic unsupported location256, and unchanged DoodadState\n";
}
static void authored_state105(bool eud){
 auto&c=*g_campaign;auto*u=find89(UnitTypes::Special_Terran_Beacon,0);need105(u&&u->sprite->position==xy(420,320),"Authored MoveUnit failed actual beacon displacement");
 need105(c.st.locations[1].area.from==xy(784,240)&&c.st.locations[1].area.to==xy(816,272),"Authored MoveLocation missed original beacon or changed location size");
 need105(c.st.locations[3].area.from==xy(404,304)&&c.st.locations[3].area.to==xy(436,336),"Later authored MoveLocation missed moved beacon");
 // Observe storage directly: eud95_read is a simulated VM operation and would
 // increment its serialized read counter only in this assertion's timeline.
 if(eud){const uint32_t expected=(0x12345678u&~0xf0ff00ffu)|(0xabcdef01u&0xf0ff00ffu);need105(uint32_t(c.deaths[0][100])==expected,"SetDeathsX full DWORD mask was narrowed");const uint32_t base=c.st.eud95.heads[0];need105(uint32_t(c.eud95_decode_action(base+328+32).location)==0xf0ff00ffu,"EUD decoder changed authored full DWORD mask");need105(uint32_t(c.eud95_decode_action(base+328+64).location)==0xffffff40u,"EUD decoder normalized original action source storage");}
}
static std::vector<uint64_t> authored105(const std::string&file,bool eud,int viewer,unsigned timing,int interfaceMode){
 load105(file,viewer,timing,interfaceMode);need105(g_ui->game_st.eud_enabled95==eud,"Fixture did not use expected ordinary/EUD trigger path");std::vector<uint64_t>hashes;std::vector<uint8_t>saved,pixels,firstWorld;const auto originalPixels=beacon_pixels105();auto initial=net_save();const auto initialWorld=world_bytes89();const auto initialHash=sync89();
 for(unsigned n=0;n<96;++n){tick105();hashes.push_back(sync89());if(!n)firstWorld=world_bytes89();if(n==3){authored_state105(eud);saved=net_save();pixels=beacon_pixels105();need105(pixels!=originalPixels&&std::any_of(pixels.begin(),pixels.end(),[](uint8_t x){return x!=37;}),"Authored native displacement did not change visible beacon pixels");render89();}}
 const auto end=world_bytes89(),replay=native_replay::save();net_restore(saved);need105(beacon_pixels105()==pixels,"Saved native beacon pixels differ");
 for(unsigned n=4;n<96;++n){tick105();need105(sync89()==hashes[n],"Location save continuation differs");++saveFrames105;}compare_world89(end,"Location save final world differs");
 net_restore(initial);compare_world89(initialWorld,"Pre-trigger save initial world was not restored exactly");need105(sync89()==initialHash,"Pre-trigger save initial hash was not restored exactly");for(unsigned n=0;n<96;++n){tick105();if(sync89()!=hashes[n]){const auto&e=g_campaign->st.eud95;std::cerr<<"PRETRIGGER frame="<<n+1<<" expectedHash="<<hashes[n]<<" actualHash="<<sync89()<<" initialized="<<e.initialized<<" cp="<<e.cp<<" owner="<<e.owner<<" memoryHash="<<e.memory_hash<<" reads="<<e.reads<<" writes="<<e.writes<<" current="<<e.current<<" executed="<<e.executed<<'\n';if(!n)compare_world89(firstWorld,"Saved pre-trigger first-frame world differs");}need105(sync89()==hashes[n],"Saved pre-trigger action execution differs");++saveFrames105;}compare_world89(end,"Pre-trigger save replayed different location action world");
 native_replay::open(replay.data(),replay.size());for(unsigned n=0;n<96;++n){native_step();need105(sync89()==hashes[n],"Location replay frame differs");if(n==3){authored_state105(eud);need105(beacon_pixels105()==pixels,"Replay beacon pixels differ");render89();}++replayFrames105;}compare_world89(end,"Location replay final world differs");return hashes;
}
int main(int argc,char**argv){try{std::cout<<std::unitbuf;need105(argc==3,"Usage DATA FIXTURES");core89(argv[1]);const std::string dir=argv[2];operands105(dir+"/location105-eud.scx");for(bool eud:{false,true})for(int mode:{0,2})for(unsigned timing:{1u,2u}){auto file=dir+"/location105-"+(eud?"eud":"ums")+".scx";auto a=authored105(file,eud,0,timing,mode),b=authored105(file,eud,1,timing,mode);need105(a==b,"Viewer changed location action simulation");}close_game();std::cout<<"RESULT {\"engineVersion\":105,\"checks\":"<<checks105<<",\"saveFrames\":"<<saveFrames105<<",\"replayFrames\":"<<replayFrames105<<",\"passed\":true}\n";return 0;}catch(const std::exception&ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}
