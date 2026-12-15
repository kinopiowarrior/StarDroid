// Original presentation ABI, save/hash/replay and local-camera separation tests.
#define main presentation102_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
static unsigned checks102=0,saveFrames102=0,replayFrames102=0;
static void need102(bool okay,const char* why){++checks102;need89(okay,why);}
template<class F>static void reject102(F fn,const char* why){bool rejected=false;try{fn();}catch(const std::exception&){rejected=true;}need102(rejected,why);}
static void load102(const std::string& file,unsigned timing=1,bool network=false,int viewer=0){
 close_game();open_archive(3,file);int races[8]={1,1,1,1,1,1,1,1};int controllers[8]={1,network?1:0,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
 need102(g_campaign&&g_ui->game_st.eud_enabled95,"Presentation fixture did not start EUD");
}
static void step102(){
 if(native_replay::is_active()||!net_active){native_step();return;}
 if(g_ui->st.current_frame%4==0){collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;batch[g_ui->my_player].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);}
 net_step();
}
static std::vector<uint8_t> save102(){return net_active?net_save():save_game();}
static void restore102(std::vector<uint8_t>& bytes){if(net_active)net_restore(bytes);else restore_game(bytes);}
static std::vector<uint8_t> unchecked102(unsigned version=15){
 std::vector<uint8_t> bytes;native_save::Codec c(false,bytes,g_ui->st);c.version=version;native_save::header(c,*g_ui,g_campaign);
 native_save::HostState host;c.io(host);c.world();c.presentation(*g_ui,g_campaign);auto checksum=native_save::hash(bytes);c.io(checksum);return bytes;
}
static void memory102(const std::string& file){
 load102(file);g_campaign->eud95_initialize();auto& e=g_ui->st.eud95;
 const auto initial=g_ui->eud102_scroll_defaults102;
 for(unsigned i=0;i<49;++i)need102(g_campaign->eud95_read_bytes(0x513b68+i,1)==initial[i],"Classic initial scroll byte differs");
 need102(!value_query(51,0)&&value_query(52,0)==0&&value_query(53,0)==0,"Default presentation changed ordinary HUD/camera");
 for(unsigned i=0;i<49;++i){
  const uint32_t address=0x513b68+i;
  for(unsigned value=0;value<256;++value){
   g_campaign->eud95_write_bytes(address,value,1);
   need102(g_campaign->eud95_read_bytes(address,1)==value,"Raw scroll byte lost precision");
   need102(value_query(50,int(i))==int(value),"Actual Android value bridge ignored scroll byte");
   for(unsigned other=0;other<4;++other){uint32_t at=(address&~3u)+other;if(at!=address)need102(g_campaign->eud95_read_bytes(at,1)==initial[at-0x513b68],"Byte edit changed its neighbor");}
  }
  g_campaign->eud95_write_bytes(address,initial[i],1);
 }
 for(unsigned i=0;i<49;++i)for(unsigned bit=0;bit<8;++bit){
  uint32_t at=0x513b68+i,shift=(at&3)*8,word=g_campaign->eud95_read(at&~3u),mask=1u<<(shift+bit);
  g_campaign->eud95_write(at&~3u,word^mask,mask);need102(g_campaign->eud95_read(at&~3u)==(word^mask),"Masked scroll edit changed other bits");
  g_campaign->eud95_write(at&~3u,word,mask);
 }
 need102(e.presentation_words102.empty(),"Restored defaults retained redundant words");
 uint64_t hash=sync89();g_ui->eud102_write_presentation102(0x513b68,0,0xffffffffu);
 need102(sync89()!=hash&&value_query(51,0),"Authored camera table absent from hash/consumer state");
 g_ui->eud102_write_presentation102(0x513b68,g_ui->eud102_presentation_original102(0x513b68),0xffffffffu);
 need102(sync89()==hash,"Restoring scroll baseline changed sync state");
 const uint32_t root=g_campaign->eud95_read(0x68c234);need102(root==0x77000000,"Resource HUD has no stable virtual identity");
 need102(g_campaign->eud95_read(root+4)==g_ui->eud102_resource_base102(),"Resource position was not imported from BIN");
 g_campaign->eud95_write(0x68c234,0);need102(g_campaign->eud95_read(0x68c234)==0,"Resource pointer bit reader lost transient value");
 g_campaign->eud95_write(0x68c234,root);need102(g_campaign->eud95_read_shadow.empty(),"Resource pointer reader failed to restore");
 const uint32_t original=g_ui->eud102_resource_base102();
 for(uint32_t raw:{0u,0x00400000u,0xffffffffu,0x7fff8000u,0x80007fffu,0x12345678u}){
  g_campaign->eud95_write(root+4,raw);need102(g_campaign->eud95_read(root+4)==raw,"Packed resource position changed raw bits");
  need102(value_query(52,0)==int(int16_t(raw))-int(int16_t(original)),"Resource X consumer lost signed coordinate");
  need102(value_query(53,0)==int(int16_t(raw>>16))-int(int16_t(original>>16)),"Resource Y consumer lost signed coordinate");
 }
 g_campaign->eud95_write(root+4,original);need102(e.presentation_words102.empty(),"Resource reset retained overlay");
 for(uint32_t at:{0x513b64u,0x513b9cu,root,root+8,root+0x42}){
  reject102([&]{g_campaign->eud95_read(at);},"Unsupported adjacent/UI field read accepted");
  reject102([&]{g_campaign->eud95_write(at,0);},"Unsupported adjacent/UI field write accepted");
 }
 // Local drawing/camera changes must never mutate the authored table or hash.
 const auto before=world_bytes89();const auto sync=sync89();command(3,128,64,0,0);g_ui->resize(800,600);
 for(unsigned i=0;i<49;++i)value_query(50,i);value_query(52,0);value_query(53,0);
 compare_world89(before,"Local camera/UI reads changed simulation state");need102(sync89()==sync,"Local camera/UI reads changed shared hash");
 std::cout<<"PASS presentation rawbytes/masks/neighbors, actual bridge, imported BIN origin, pointer bitreader, bounds and local camera separation\n";
}
static void malformed102(const std::string& file){
 load102(file);g_campaign->eud95_initialize();auto& e=g_ui->st.eud95;auto valid=e.presentation_words102;
 for(const auto& bad:std::vector<std::unordered_map<uint32_t,uint32_t>>{
   {{0x513b64u,0}},{{0x513b69u,0}},{{0x513b98u,0x100}},{{0x77000008u,0}},{{0x513b68u,0x08080000u}}}){
  e.presentation_words102=bad;reject102([&]{save102();},"Public save accepted invalid presentation word");
  auto forged=unchecked102();e.presentation_words102=valid;const auto live=world_bytes89();
  reject102([&]{restore102(forged);},"Restore accepted invalid presentation word");compare_world89(live,"Rejected presentation save changed live world");
 }
 e.presentation_words102={{0x513b68u,0},{0x77000004u,0}};e.initialized=false;
 reject102([&]{g_ui->eud102_validate_presentation102();},"Uninitialized state accepted presentation overlay");e.initialized=true;
 auto old=unchecked102(14);restore102(old);need102(g_ui->st.eud95.presentation_words102.empty(),"Schema14 migration retained new fields");
 // Caching represents the dialog loaded at session start. A later archive
 // priority change must not reinterpret the existing root or restore baseline.
 load102(file);g_campaign->eud95_initialize();const auto base=g_ui->eud102_resource_base102();
 g_campaign->eud95_write(0x77000004u,0x00400000u);auto saved=save102();const auto world=world_bytes89();
 auto loader=g_ui->load_data_file;g_ui->load_data_file=[loader](a_vector<uint8_t>& bytes,a_string name){loader(bytes,name);if(name=="rez\\statres.bin"&&bytes.size()>=8){bytes[4]=0x11;bytes[5]=0x11;}};
 restore102(saved);need102(g_ui->eud102_resource_base102()==base,"Restored resource root rebound to a later implicit lookup");compare_world89(world,"Immutable resource baseline restore changed world");g_ui->load_data_file=loader;
 std::cout<<"PASS malformed presentation state/publicsave/atomicrestore, schema14 migration and immutable root baseline\n";
}
static void authored102(const std::string& file,bool scroll,unsigned timing,bool network,int viewer){
 load102(file,timing,network,viewer);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,savedWorld;
 for(unsigned f=0;f<120;++f){step102();hashes.push_back(sync89());if(f==19){saved=save102();savedWorld=world_bytes89();}}
 if(scroll){for(unsigned i=0;i<49;++i)need102(value_query(50,i)==0,"Authored zero table ignored by camera bridge");need102(value_query(51,0),"Authored scroll lock did not activate");}
 else{need102(value_query(52,0)==-int(int16_t(g_ui->eud102_resource_base102()))&&value_query(53,0)==64-int(int16_t(g_ui->eud102_resource_base102()>>16)),"Authored HUD position ignored by drawing bridge");need102(g_campaign->deaths[0][105]==0,"HUD pointer reader did not restore accumulator");}
 const auto final=world_bytes89(),replay=native_replay::save();restore102(saved);compare_world89(savedWorld,"Presentation save restore diverged");
 for(unsigned f=20;f<120;++f){step102();++saveFrames102;}compare_world89(final,"Presentation saved continuation diverged");
 native_replay::open(replay.data(),replay.size());for(unsigned f=0;f<120;++f){step102();need102(sync89()==hashes[f],"Presentation exact replay diverged");++replayFrames102;}compare_world89(final,"Presentation replay final state diverged");
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need102(argc==3,"Usage native-eud-presentation102 DATA FIXTURES");core89(argv[1]);const std::string dir=argv[2];
 memory102(dir+"/eud102-presentation-inert.scx");malformed102(dir+"/eud102-presentation-inert.scx");
 for(unsigned timing:{1u,2u})for(bool network:{false,true})for(bool scroll:{false,true})authored102(dir+(scroll?"/eud102-presentation-scroll.scx":"/eud102-presentation-hud.scx"),scroll,timing,network,0);
 for(bool scroll:{false,true})authored102(dir+(scroll?"/eud102-presentation-scroll.scx":"/eud102-presentation-hud.scx"),scroll,1,true,1);
 for(const char* name:{"bad-padding","bad-dialog"}){load102(dir+"/eud102-presentation-"+name+".scx");reject102([&]{for(unsigned f=0;f<4;++f)step102();},"Authored invalid presentation access survived trigger pass");}
 close_game();std::cout<<"RESULT {\"checks\":"<<checks102<<",\"rawByteValues\":12544,\"maskedBits\":392,\"saveFrames\":"<<saveFrames102<<",\"replayFrames\":"<<replayFrames102<<",\"classicModernSoloNetwork\":true,\"localCameraSeparation\":true,\"immutableResourceBaseline\":true,\"malformedState\":true}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
