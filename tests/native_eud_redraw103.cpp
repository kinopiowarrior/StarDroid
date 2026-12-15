// Production memory dispatcher, full-canvas renderer, save/hash and replay.
#define main redraw103_retained_integration_main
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
static void raw103(const std::string& map) {
 load102(map);g_campaign->eud95_initialize();auto& e=g_ui->st.eud95;
 constexpr uint32_t base=eud_redraw103::base;
 for(unsigned i=0;i<1200;++i) {
  uint8_t value=uint8_t(i*73u+19u);g_campaign->eud95_write_bytes(base+i,value,1);
  need102(g_campaign->eud95_read_bytes(base+i,1)==value,"Redraw byte roundtrip differs");
 }
 for(unsigned i=0;i<1200;i+=4) {
  const uint32_t old=g_campaign->eud95_read(base+i),mask=0x005580aau;
  g_campaign->eud95_write(base+i,0xdeadbeefu,mask);
  need102(g_campaign->eud95_read(base+i)==((old&~mask)|(0xdeadbeefu&mask)),"Masked redraw write changed neighbors");
 }
 const auto before=world_bytes89();const auto sync=sync89();auto saved=save102();
 need102(g_ui->eud103_redraw_pending103,"Redraw memory did not request a native refresh");
 // Repaint at differing display rates/viewpoints without clearing canonical bytes.
 for(unsigned i=0;i<3;++i) {
  g_campaign->scenario_view_player=int(i);g_ui->eud103_redraw_pending103=true;
  const auto original=g_ui->all_tileset_img.at(g_ui->game_st.tileset_index).vr4.at(0).bitmap;
  g_ui->tileset_img.vr4.at(0).bitmap[0]^=0xffu;
  g_ui->eud103_prepare_redraw103();need102(g_ui->terrain_images_dirty97,"Redraw failed to invalidate terrain pixels");
  render89();need102(!g_ui->eud103_redraw_pending103,"Completed full draw did not acknowledge request");
  need102(!g_ui->terrain_images_dirty97,"Full draw left invalidated terrain unrefreshed");
  need102(g_ui->tileset_img.vr4.at(0).bitmap==original,"Dirty request did not rebuild actual terrain pixels");
  compare_world89(before,"Host draw/viewpoint changed EUD screen memory");need102(sync89()==sync,"Host draw/viewpoint changed lockstep hash");
 }
 // Restore exact authored mask, independent of pending host cache state.
 g_campaign->eud103_advance_redraw103();need102(!eud_redraw103::dirty(e.screen_redraw_tiles103),"Presentation boundary did not clear mask");
 need102(sync89()!=sync,"Pending authored redraw memory missing from hash");
 restore102(saved);compare_world89(before,"Save restore did not preserve exact redraw bytes");
 g_campaign->eud103_advance_redraw103();
 for(unsigned i=0;i<1200;i+=4)need102(g_campaign->eud95_read(base+i)==0,"Cleared dirty mask remained readable");
 for(uint32_t at:{base-4,base+1200,base+1}) {
  reject102([&]{g_campaign->eud95_read(at);},"Out-of-range screen read accepted");
  reject102([&]{g_campaign->eud95_write(at,1);},"Out-of-range screen write accepted");
 }
 e.screen_redraw_tiles103[1199]=255;e.initialized=false;
 reject102([&]{g_campaign->eud103_validate_redraw103();},"Unexpected uninitialized redraw state accepted");
 reject102([&]{save102();},"Public save accepted unexpected redraw bytes");
 auto forged=unchecked102(16);e.initialized=true;const auto validWorld=world_bytes89();
 reject102([&]{restore102(forged);},"Restore accepted unexpected redraw bytes");
 compare_world89(validWorld,"Rejected redraw save mutated the live world");
 auto old=unchecked102(15);restore102(old);
 need102(!eud_redraw103::dirty(g_ui->st.eud95.screen_redraw_tiles103),"Schema15 migration retained future redraw bytes");
 std::cout<<"PASS screen dirty bytes/masks/bounds, actual renderer refresh, display-rate/viewpoint isolation, save/hash/migration\n";
}
static void authored103(const std::string& map) {
 for(unsigned timing:{1u,2u})for(int viewer:{0,1}) {
  load102(map,timing,true,viewer);std::vector<uint64_t> hashes;std::vector<uint8_t> saved;
  for(unsigned f=0;f<120;++f){step102();hashes.push_back(sync89());if(f==19)saved=save102();if(f%17==0)render89();}
  need102(g_campaign->deaths[0][105]==0,"Earlier dirty screen request leaked into later simulation frame");
  need102(g_campaign->deaths[0][106]>0,"Authored screen write/read actions did not execute");
  const auto final=world_bytes89(), replay=native_replay::save();restore102(saved);
  for(unsigned f=20;f<120;++f){step102();++saveFrames102;}compare_world89(final,"Screen redraw saved continuation diverged");
  native_replay::open(replay.data(),replay.size());for(unsigned f=0;f<120;++f){step102();need102(sync89()==hashes[f],"Screen redraw replay hash diverged");++replayFrames102;}compare_world89(final,"Screen redraw final replay diverged");
 }
 std::cout<<"PASS authored dirty-mask lifecycle, classic/modern, two viewers, exact save continuation and replay\n";
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need102(argc==3,"Usage: native-eud-redraw103 DATA FIXTURES");core89(argv[1]);std::string dir=argv[2];
 raw103(dir+"/eud103-redraw-inert.scx");authored103(dir+"/eud103-redraw-cycle.scx");
 std::cout<<"RESULT {\"checks\":"<<checks102<<",\"savedFrames\":"<<saveFrames102<<",\"replayFrames\":"<<replayFrames102<<",\"passed\":true}\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<"\n";return 1;}}
