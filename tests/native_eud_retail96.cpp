// Independent constants from a caller-owned, checksum-verified 1.16.1 binary.
#define main retail96_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
#include <functional>

static unsigned checks96=0;
static void check96(bool value,const char* why){++checks96;need89(value,why);}
static void load96(const std::string& path,bool initialize=true){
 close_game();open_archive(3,path);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true);
 check96(g_campaign&&g_ui->game_st.eud_enabled95,"EUD fixture failed to launch");if(initialize)g_campaign->eud95_initialize();
}
static void tick96(){
 if(native_replay::is_active()){native_step();return;}
 if(g_ui->st.current_frame%4==0){collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;
  batch[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);}
 net_step();
}
static void reject96(const std::function<void()>& action,const char* why){
 bool rejected=false;try{action();}catch(const std::exception& e){rejected=std::string(e.what()).find("EUD compatibility:")!=std::string::npos;}
 check96(rejected,why);
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);check96(argc==3,"Usage native-eud-retail96 CORE_DIR FIXTURE_DIR");core89(argv[1]);
 const std::string map=std::string(argv[2])+"/eud95-arithmetic.scx";load96(map);
 const std::array<uint32_t,8> expected{{0x00480d50,0,0x53454d54,0x0047e6d0,0xc0,0x20,0,0x53534553}};
 for(unsigned p=0;p<8;++p){
  const uint32_t sentinel=0x51a284+12*p,probe=sentinel+2376;
  check96(g_campaign->eud95_read(probe)==expected[p],"TSList sentinel probe differs from verified1.16.1 backing");
  // Reproduce a pre-EUDX destructive bit reader: subtract all set bits, then
  // restore them without changing native callback identities or stored state.
  uint32_t remain=expected[p],accumulator=0;
  for(int bit=31;bit>=0;--bit){uint32_t value=uint32_t(1)<<bit;
   if(g_campaign->eud95_read(probe)>=value){remain-=value;accumulator+=value;g_campaign->eud95_write(probe,remain);}
   check96(g_campaign->eud95_read(probe)==remain,"Destructive readonly extraction missed temporary bits");
  }
  check96(remain==0&&accumulator==expected[p],"Destructive reader reconstructed the wrong static word");
  g_campaign->eud95_write(probe,accumulator);
  check96(g_campaign->eud95_read_shadow.empty(),"Restored static probe left a read shadow");
  reject96([&]{g_campaign->eud95_read(probe+4);},"Neighboring static memory was implicitly admitted");
 }
 reject96([&]{g_campaign->eud95_read(0x51abc8);},"Unverified callback neighbor was admitted");
 reject96([&]{g_campaign->eud95_read(0x51ac2c);},"Out-of-range player probe was admitted");
 // A persistent mutation must fail at the same owner-pass boundary as any
 // readonly structural extraction; a callback value is not writable code.
 g_campaign->eud95_write(0x51abcc,0);state_functions::execute_trigger_struct ets{};
 reject96([&]{g_campaign->scenario_eud_triggers95(0,ets);},"Persistent retail-table mutation was accepted");
 load96(map,false);std::vector<uint64_t> hashes;std::vector<uint8_t> snapshot,atSave;
 for(int i=0;i<120;++i){tick96();hashes.push_back(sync89());if(i==19){snapshot=net_save();atSave=world_bytes89();}}
 auto final=world_bytes89(),replay=native_replay::save();net_restore(snapshot);compare_world89(atSave,"Retail-adapter save restore differs");
 while(g_ui->st.current_frame<120)tick96();compare_world89(final,"Retail-adapter continuation differs");
 native_replay::open(replay.data(),replay.size());for(int i=0;i<120;++i){tick96();check96(sync89()==hashes[i],"Retail-adapter replay differs");}
 close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"verifiedProbeWords\":8,\"destructiveReads\":true,\"persistentWritesRejected\":true,\"saveContinuation\":true,\"replayFrames\":120}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
