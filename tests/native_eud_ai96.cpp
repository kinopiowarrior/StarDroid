#define main ai96_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
#include <functional>
static unsigned checks96=0;
static void check96(bool value,const char* why){++checks96;need89(value,why);}
static void load96(const std::string& map){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true);
 check96(g_campaign&&g_ui->game_st.eud_enabled95,"AI fixture failed to launch");
}
static void tick96(){
 if(native_replay::is_active()){native_step();return;}
 if(g_ui->st.current_frame%4==0){collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;
  batch[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);}
 net_step();
}
static void reject96(const std::function<void()>& fn,const char* why){bool rejected=false;try{fn();}catch(const std::runtime_error&){rejected=true;}check96(rejected,why);}
#ifndef EUD_AI96_NO_MAIN
int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);check96(argc==3,"Usage native-eud-ai96 CORE FIXTURE_DIR");core89(argv[1]);
 const std::string map=std::string(argv[2])+"/eud96-ai-payload.scx";load96(map);g_campaign->eud95_initialize();auto& c=*g_campaign;
 c.eud96_validate_ai96();const auto originals=c.scripts;
 for(unsigned file=0;file<2;++file){
  const uint32_t pointer=c.eud95_read(0x68c104+file*4),base=0x74000000u+file*0x100000u;
  check96(pointer==base,"AI pointer is not its virtual imported source");
  for(size_t at=0;at<originals[file].size();at+=4){uint32_t expected=0;for(unsigned i=0;i<4&&at+i<originals[file].size();++i)expected|=uint32_t(originals[file][at+i])<<(8*i);
   check96(c.eud95_read(base+uint32_t(at))==expected,"AI virtual source differs from imported bytecode");}
  const uint32_t old=c.eud95_read(base+4);c.eud95_write(base+4,0xa1b2c3d4u);
  campaign_ai::thread thread;thread.file=int(file);thread.pc=4;
  check96(uint32_t(c.ai_read(thread,4))==0xa1b2c3d4u,"Native AI did not consume the edited bytecode");
  c.eud95_write(base+4,0x5500u,0xff00u);check96(c.eud95_read(base+4)==0xa1b255d4u,"Masked AI write changed other bytes");
  auto save=net_save();c.eud95_write(base+4,old);net_restore(save);
  check96(g_campaign->eud95_read(base+4)==0xa1b255d4u,"Restored AI overlay differs");
  g_campaign->eud95_write(base+4,old);
  reject96([&]{g_campaign->eud95_read(base+uint32_t((originals[file].size()+3)&~size_t(3)));},"AI read beyond imported source was accepted");
 }
 // net_restore retains the campaign object, but always take current state.
 auto& live=*g_campaign;check96(live.scripts==originals,"AI overlay mutated imported originals");
 live.eud95_write(0x68c104,0x191943c8+512);live.eud95_write(0x68c108,0x191943c8+768);live.eud96_finish_ai96();
 for(uint32_t id:{0x3069562bu,0x6b426e45u}){
  live.ai_error.clear();const size_t before=std::count_if(live.threads.begin(),live.threads.end(),[](const campaign_ai::thread& t){return !t.done;});live.st.current_minerals[0]=0;
  check96(!live.scenario_ai_builtin96(id),"Custom builtin script was bypassed");
  live.ai_start(0,id,1);check96(live.threads.size()==before+1,"Custom builtin did not start native bytecode");
  auto& t=live.threads.back();live.ai_run(t);check96(live.st.current_minerals[0]==2000&&t.done&&live.ai_error.empty(),"Custom builtin did not execute give_money/stop");
 }
 live.eud95_write(0x68c104,0x12345678);reject96([&]{live.eud96_finish_ai96();},"Invalid AI pointer was accepted");
 live.eud95_write(0x68c104,0x191943c8+512);live.eud96_finish_ai96();
 live.eud95_write_bytes(0x191943c8+512+12,255,1);live.ai_error.clear();live.ai_start(0,0x3069562bu,1);live.ai_run(live.threads.back());
 check96(!live.ai_error.empty(),"Unsupported AI opcode did not report an error");
 load96(map);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,atSave;
 for(int i=0;i<120;++i){tick96();hashes.push_back(sync89());if(i==19){saved=net_save();atSave=world_bytes89();}}
 check96(g_campaign->ai_error.empty()&&g_ui->st.current_minerals[0]>=2000,"Replacement AI failed during real trigger execution");
 const auto final=world_bytes89(),replay=native_replay::save();net_restore(saved);compare_world89(atSave,"AI save restore differs");
 while(g_ui->st.current_frame<120)tick96();compare_world89(final,"AI save continuation differs");
 native_replay::open(replay.data(),replay.size());for(int i=0;i<120;++i){tick96();check96(sync89()==hashes[i],"AI replay differs");}
 close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"rawSources\":2,\"nativeEditedOperands\":true,\"payloadReplacement\":true,\"builtinReplacement\":true,\"saveContinuation\":true,\"replayFrames\":120}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
#endif
