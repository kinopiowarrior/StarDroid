// Retains104 tests; only current-engine guard/default forged-save schema change.
// Actual memory dispatch, ordered packets, shared simulation, save and replay.
#define main pause104_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==105,"Final pause evidence requires integrated ENGINE105");
static unsigned checks104=0,saveFrames104=0,replayFrames104=0;
static void need104(bool okay,const char* why){++checks104;need89(okay,why);}
template<class F>static void reject104(F fn,const char* why){bool rejected=false;try{fn();}catch(const std::exception&){rejected=true;}need104(rejected,why);}
static void load104(const std::string& file,bool network=true,int viewer=0,unsigned timing=1){
 close_game();open_archive(3,file);int races[8]={1,1,1,1,1,1,1,1};int controllers[8]={1,network?1:0,0,0,0,0,2,0};
 configured_init(640,480,viewer,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
 need104(g_campaign&&g_ui->game_st.eud_enabled95,"Pause fixture did not start EUD");
}
static std::vector<uint8_t> bytes104(std::initializer_list<unsigned> ops){a_vector<uint8_t> bytes;bw_cmd cmd(bytes);for(unsigned op:ops)cmd.bare(op);return {bytes.begin(),bytes.end()};}
static void turn104(std::initializer_list<unsigned> p0={},std::initializer_list<unsigned> p1={},std::vector<uint64_t>* hashes=nullptr){
 need104(net_remaining==0,"Transport turn did not drain");std::array<std::vector<uint8_t>,8> commands;
 commands[0]=bytes104(p0);commands[1]=bytes104(p1);net_apply_all(commands);
 for(unsigned i=0;i<4;++i){net_step();if(hashes)hashes->push_back(sync89());}
}
static std::vector<uint8_t> unchecked104(unsigned version=18){
 std::vector<uint8_t> bytes;native_save::Codec c(false,bytes,g_ui->st);c.version=version;native_save::header(c,*g_ui,g_campaign);
 native_save::HostState host;c.io(host);c.world();c.presentation(*g_ui,g_campaign);auto checksum=native_save::hash(bytes);c.io(checksum);return bytes;
}
static void raw104(const std::string& map){
 load104(map);g_campaign->eud95_initialize();auto& e=g_ui->st.eud95;
 need104(g_campaign->eud95_read(0x58d718)==0x03030303u&&g_campaign->eud95_read(0x58d71c)==0x03030303u,"Retail default budget differs");
 for(unsigned i=0;i<8;++i)for(unsigned n=0;n<256;++n){g_campaign->eud95_write_bytes(0x58d718+i,n,1);need104(g_campaign->eud95_read_bytes(0x58d718+i,1)==n,"Unsigned pause byte did not roundtrip");}
 for(uint32_t at:{0x58d718u,0x58d71cu}){const auto old=g_campaign->eud95_read(at);g_campaign->eud95_write(at,0x12345678u,0x0055aa80u);need104(g_campaign->eud95_read(at)==((old&~0x0055aa80u)|(0x12345678u&0x0055aa80u)),"Pause masked write changed neighboring bits");}
 for(uint32_t at:{0x58d714u,0x58d720u,0x58d719u}){uint32_t value=0;need104(!g_campaign->eud104_read_pause104(at,value),"Pause adapter accepted outside dword");need104(!g_campaign->eud104_write_pause104(at,1,~0u),"Pause adapter wrote outside dword");}
 auto before=world_bytes89();std::array<std::vector<uint8_t>,8> malformed;malformed[0]={2,0,16,1};reject104([&]{net_apply_all(malformed);},"Extra pause payload accepted");compare_world89(before,"Malformed batch partially changed world");
 e.pause_remaining104=eud_pause104::defaults;e.pause_remaining104[0]=0;auto plainHash=sync89();turn104({16});need104(!e.game_paused104&&e.pause_remaining104[0]==0&&g_ui->st.current_frame==4,"Zero allowance stopped the game");need104(sync89()!=plainHash,"Ordinary simulation did not continue");
 e.pause_remaining104[0]=255;turn104({16,16});need104(e.game_paused104&&e.pause_remaining104[0]==254,"Unsigned budget or duplicate pause differs");
 const auto paused=world_bytes89();const auto pausedHash=sync89();for(unsigned i=0;i<12;++i){turn104();compare_world89(paused,"Simulation advanced during shared pause");need104(sync89()==pausedHash,"Frozen world hash changed during transport turns");}
 auto saved=net_save();e.pause_remaining104[1]=0;turn104({}, {17});need104(!e.game_paused104&&e.pause_remaining104[1]==0,"Other player with no allowance could not resume");
 net_restore(saved);compare_world89(paused,"Paused network snapshot did not restore exact world");need104(g_ui->st.eud95.game_paused104,"Snapshot lost shared pause");
 turn104({}, {17});need104(!g_ui->st.eud95.game_paused104,"Restored world could not resume");
 const auto was=g_ui->st.current_frame;std::array<std::vector<uint8_t>,8> computer;computer[6]=bytes104({16});net_apply_all(computer);for(int i=0;i<4;i++)net_step();need104(!g_ui->st.eud95.game_paused104&&g_ui->st.current_frame==was+4,"Computer used a human pause allowance");
 auto old=unchecked104(16);net_restore(old);need104(g_ui->st.eud95.pause_remaining104==eud_pause104::defaults&&!g_ui->st.eud95.game_paused104,"Schema16 migration retained future pause state");
 game_load_functions mutableRules(g_ui->st);mutableRules.game_st.eud_enabled95=false;g_ui->st.eud95.game_paused104=true;reject104([&]{net_save();},"Public save accepted hidden pause in ordinary game");auto forged=unchecked104();g_ui->st.eud95.game_paused104=false;before=world_bytes89();reject104([&]{net_restore(forged);},"Restore accepted hidden ordinary pause");compare_world89(before,"Rejected pause snapshot mutated live world");
 turn104({16});need104(!g_ui->st.eud95.game_paused104,"Classic new command changed ordinary host-pause behavior");
 std::cout<<"PASS exact byte table/masks/bounds, real pause/resume consumption, duplicate and inactive/ordinary rejection, transport freeze, save/migration/atomic validation\n";
}
static void before_init104(const std::string& map){
 load104(map);need104(!g_ui->st.eud95.initialized,"Fixture initialized too early");turn104({16});need104(g_ui->st.current_frame==0&&g_ui->st.eud95.pause_remaining104[0]==2,"Pretrigger pause was not applied");turn104();turn104({}, {17});need104(g_ui->st.eud95.initialized&&g_ui->st.eud95.pause_remaining104[0]==2,"First EUD initialization erased consumed budget");
 load104(map,false);g_campaign->eud95_initialize();g_campaign->eud95_write_bytes(0x58d718,0,1);g_ui->cmds.bare(16);native_step();need104(g_ui->st.current_frame==0&&g_ui->st.eud95.game_paused104&&g_ui->st.eud95.pause_remaining104[0]==0,"Singleplayer incorrectly required/spent multiplayer allowance");g_ui->cmds.bare(17);native_step();need104(g_ui->st.current_frame==1&&!g_ui->st.eud95.game_paused104,"Singleplayer resume did not arrive while paused");
 std::cout<<"PASS pause before first trigger and singleplayer allowance separation\n";
}
static void motion104(const std::string& map){
 load104(map);auto* marine=find89(UnitTypes::Terran_Marine,0);need104(marine!=nullptr,"No authored Marine for movement pause");const auto from=marine->position;uint32_t id=g_ui->get_unit_id(marine).raw_value;
 a_vector<uint8_t> bytes;bw_cmd cmd(bytes);cmd.select(&id,1);cmd.order(Orders::Move,from+xy(128,0),0,false);cmd.bare(16);
 std::array<std::vector<uint8_t>,8> commands;commands[0].assign(bytes.begin(),bytes.end());net_apply_all(commands);for(int i=0;i<4;i++)net_step();
 need104(marine->position==from&&g_ui->st.current_frame==0,"Movement advanced after ordered Pause");auto saved=net_save();
 for(int i=0;i<8;i++)turn104();need104(marine->position==from,"Ordered unit moved while transport continued paused");
 turn104({}, {17});for(int i=0;i<7;i++)turn104();need104(marine->position!=from,"Ordered unit did not move after Resume");auto final=world_bytes89();net_restore(saved);turn104({}, {17});for(int i=0;i<7;i++)turn104();compare_world89(final,"Paused moving-order snapshot continuation differs");
 std::cout<<"PASS actual moving-unit order freezes and resumes with exact paused-save continuation\n";
}
static int original104(const std::string& map,unsigned timing){
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{},viewer=-1;
 for(int p=0;p<8;p++){races[p]=side[p]<3?side[p]:1;if(owners[p]==6||owners[p]==2){controllers[p]=1;if(viewer<0)viewer=p;}else if(owners[p]==5||owners[p]==1)controllers[p]=2;}
 need104(viewer>=0,"Original map lacks human slot");configured_init(640,480,viewer,races,controllers,2,true,false,true,nullptr,false,false,true,nullptr,nullptr,viewer,timing,24);
 try{for(unsigned turn=0;turn<60&&!g_ui->outcome;++turn)turn104();}
 catch(const std::exception& ex){
  const std::string message=ex.what();const auto faultAt=message.find(" at 0x");
  if(faultAt!=std::string::npos){const uint32_t address=uint32_t(std::stoul(message.substr(faultAt+4),nullptr,16));try{const uint32_t old=g_campaign->eud95_read(address);std::cout<<"FAULT_WORD address="<<std::hex<<address<<" before="<<old<<std::dec<<"\n";
   if(const auto* node=g_campaign->eud95_blob(g_ui->st.eud95.current,2408))for(unsigned index=0;index<64;++index){const auto* action=node+328+index*32;const uint32_t owner=g_campaign->eud95_le(action+16),amount=g_campaign->eud95_le(action+20),unit=action[24]|uint32_t(action[25])<<8,at=0x58a364u+owner*4+unit*48;
    if(action[26]==45&&at==address){const unsigned op=action[27];const uint32_t next=op==7?amount:op==8?old+amount:old>amount?old-amount:0;std::cout<<"FAULT_ACTION index="<<index<<" op="<<op<<" amount="<<std::hex<<amount<<" candidate="<<next<<std::dec<<"\n";}
   }
  }catch(const std::exception&) {}}
  std::cout<<"BOUNDARY {\"frame\":"<<g_ui->st.current_frame<<",\"timingProfile\":"<<timing<<",\"trigger\":"<<g_ui->st.eud95.current<<",\"pauseTableWritten\":"<<(g_ui->st.eud95.pause_remaining104!=eud_pause104::defaults?"true":"false")<<",\"message\":"<<json89(ex.what())<<"}\n";return 3;}
 std::cout<<"PROBE {\"frames\":"<<g_ui->st.current_frame<<",\"pauseTableWritten\":"<<(g_ui->st.eud95.pause_remaining104!=eud_pause104::defaults?"true":"false")<<",\"fullPlaythrough\":false}\n";return 0;
}
static void authored104(const std::string& map){
 load104(map);turn104();need104(g_campaign->eud95_read(0x58d718)==0x05000100u&&g_campaign->eud95_read(0x58d71c)==0xff030201u,"Authored SetDeaths did not write exact pause table");
 turn104({16});need104(!g_ui->st.eud95.game_paused104,"Authored zero budget failed to block pause");turn104({}, {16});need104(g_ui->st.eud95.game_paused104&&g_ui->st.eud95.pause_remaining104[1]==0,"Authored one-pause budget not consumed");turn104({17});turn104({}, {16});need104(!g_ui->st.eud95.game_paused104,"Consumed authored budget allowed another pause");
 std::cout<<"PASS original CC0 map-authored allowance values alter actual command behavior\n";
}
static std::vector<uint64_t> replay104(const std::string& map,int viewer,unsigned timing){
 load104(map,true,viewer,timing);std::vector<uint64_t> hashes;std::vector<uint8_t> saved;
 for(unsigned f=0;f<120;f+=4){
  if(f==20){turn104({16});saved=net_save();turn104();turn104();}
  if(f==60){turn104({}, {16});turn104({16});}
  turn104({}, (f==20||f==60)?std::initializer_list<unsigned>{17}:std::initializer_list<unsigned>{},&hashes);
 }
 const auto final=world_bytes89(),replay=native_replay::save();need104(hashes.size()==120,"Replay frame count differs");
 net_restore(saved);need104(g_ui->st.current_frame==20&&g_ui->st.eud95.game_paused104,"Paused continuation checkpoint differs");
 for(unsigned f=20;f<120;f+=4){if(f==60){turn104({}, {16});turn104({16});}turn104({},(f==20||f==60)?std::initializer_list<unsigned>{17}:std::initializer_list<unsigned>{});saveFrames104+=4;}
 compare_world89(final,"Paused save continuation diverged");
 native_replay::open(replay.data(),replay.size());for(unsigned f=0;f<120;++f){native_step();need104(sync89()==hashes[f],"Same-frame pause/resume replay hash diverged");++replayFrames104;}compare_world89(final,"Final replay pause state differs");
 return hashes;
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need104(argc>=3,"Usage: native-eud-pause104 DATA FIXTURES [probe TIMING]");core89(argv[1]);if(argc>=4&&std::string(argv[3])=="probe")return original104(argv[2],argc>=5?std::stoul(argv[4]):1);std::string dir=argv[2],inert=dir+"/eud104-pause-inert.scx";
 raw104(inert);before_init104(inert);motion104(inert);authored104(dir+"/eud104-pause-authored.scx");
 for(unsigned timing:{1u,2u}){auto first=replay104(inert,0,timing),second=replay104(inert,1,timing);need104(first==second,"Local viewpoint changed shared pause hashes");}
 std::cout<<"PASS same-frame recorded pause/resume, 120-frame exact replay and paused save continuation for both viewers/timing profiles\n";
 std::cout<<"RESULT {\"engineVersion\":105,\"checks\":"<<checks104<<",\"savedFrames\":"<<saveFrames104<<",\"replayFrames\":"<<replayFrames104<<",\"passed\":true}\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<"\n";return 1;}}
