// Original CC0 producer-layout conformance tests; upstream table bytes are MIT.
#define main producer101_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main

static int producer101_checks=0;
static void producer101_need(bool value,const char* message){++producer101_checks;need89(value,message);}
static void producer101_step(){
 if(native_replay::is_active()){native_step();return;}
 if(g_ui->st.current_frame%4==0){collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;
  batch[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);}
 net_step();
}
static bool producer101_branch(unsigned i){return ((i*17+i/7)%5)<2;}
static uint32_t producer101_word(uint32_t address){
 auto* bytes=g_campaign->eud95_blob(address,4);
 producer101_need(bytes!=nullptr,"Producer probe escaped its bounded trigger/string blob");
 return uint32_t(bytes[0])|uint32_t(bytes[1])<<8|uint32_t(bytes[2])<<16|uint32_t(bytes[3])<<24;
}
static void producer101_state(unsigned count){
 constexpr uint32_t table=0x191943c8u+1024,trigger=0x10000000u;
 const unsigned stride=count<=593?4:8;unsigned firstB=0;
 for(unsigned i=0;i<count;i++)firstB+=producer101_branch(i);
 auto& deaths=g_campaign->deaths[0];const unsigned passes=deaths[100];
 producer101_need(passes>0,"Compact producer table never completed a pass");
 producer101_need(deaths[101]==0,"Compact dispatch stopped before resetting its live index");
 const unsigned expectedB=passes*firstB-(passes-1);
 producer101_need(unsigned(deaths[103])==expectedB,"Compact table selected the wrong B targets or ignored live target mutation");
 producer101_need(unsigned(deaths[102])==passes*count-expectedB,"Compact table omitted/duplicated a dynamically dispatched entry");
 producer101_need(g_ui->st.current_minerals[0]==int(passes),"Completed compact passes did not update visible resources");
 producer101_need(g_ui->st.current_gas[0]==int(expectedB),"Compact branch B did not execute its visible resource action");
 producer101_need(producer101_word(trigger+2408+4)==table-4,"Dispatcher next pointer did not reset to compact node address minus4");
 producer101_need(g_ui->st.eud95.payload_executed==0,"TF_COMPLETE compact node evaluated a nonexistent trigger body");
 producer101_need((producer101_word(trigger+2376)&8)!=0,"Setup trigger did not become complete");
 for(unsigned n=1;n<6;n++)producer101_need((producer101_word(trigger+2408*n+2376)&8)==0,"Dynamic branch stopped preserving itself");
 for(unsigned i=0;i<count;i++){
  const uint32_t target=trigger+2408*(i&&producer101_branch(i)?3:2);
  producer101_need(producer101_word(table+stride*i)==target,"Live compact next pointer differs from selected target");
  producer101_need(producer101_word(table+stride*i+2372)==8,"Compact skip flag overlapped a next pointer or was mutated by dispatch");
 }
}
static void producer101_run(const std::string& path,unsigned count){
 close_game();open_archive(3,path);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true);
 producer101_need(g_campaign&&!g_campaign->melee_ai&&g_ui->game_st.eud_enabled95,"Producer fixture did not start in EUD UMS mode");
 std::vector<uint64_t> hashes;std::vector<uint8_t> snapshot,savedWorld;
 for(int frame=0;frame<120;frame++){
  producer101_step();hashes.push_back(sync89());
  if(frame==19){producer101_state(count);snapshot=net_save();savedWorld=world_bytes89();}
 }
 producer101_state(count);producer101_need(g_campaign->deaths[0][100]>=4,"Preserved compact dispatch did not repeat across trigger passes");
 auto final=world_bytes89(),replay=native_replay::save();producer101_need(!replay.empty(),"Producer table run did not record a replay");
 net_restore(snapshot);compare_world89(savedWorld,"Compact pointers/flags/modified target changed on save restore");
 for(int frame=20;frame<120;frame++)producer101_step();
 compare_world89(final,"Compact table saved continuation diverged");producer101_state(count);
 native_replay::open(replay.data(),replay.size());
 for(int frame=0;frame<120;frame++){producer101_step();producer101_need(sync89()==hashes[frame],"Compact table exact replay diverged at a simulation frame");}
 compare_world89(final,"Compact table replay final world differs");producer101_state(count);
 std::cout<<"PASS "<<count<<" entries, stride"<<(count<=593?4:8)<<", every entry dispatched, live pointer mutation, skip flags, saved continuation and120-frame exact replay\n";
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);producer101_need(argc==3,"Usage: native-eud-producer101 CORE_DIR FIXTURE_DIR");core89(argv[1]);
 for(unsigned count:{593u,594u,4096u})producer101_run(std::string(argv[2])+"/eud101-producer-"+std::to_string(count)+".scx",count);
 close_game();std::cout<<"RESULT {\"checks\":"<<producer101_checks<<",\"tables\":3,\"entriesPerPass\":5283,\"boundary593594\":true,\"largeTable4096\":true,\"dynamicDispatch\":true,\"liveTableMutation\":true,\"skipFlags\":true,\"savedContinuation\":true,\"replayFrames\":360}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
