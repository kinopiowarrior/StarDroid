#define EUD_CAMERA95_NO_MAIN
#include "native_eud_camera95.cpp"
#undef EUD_CAMERA95_NO_MAIN
#include <functional>
static void reject105(const std::function<void()>& fn,const char* why){bool rejected=false;try{fn();}catch(const std::exception&){rejected=true;}require95(rejected,why);}
static void open105(const std::string& map,unsigned timing){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};local95=0;
 configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
 require95(g_campaign&&g_ui->game_st.eud_enabled95,"Current-camera fixture lacks EUD runtime");
}
static void tick105(){
 if(native_replay::is_active()){native_step();return;}
 if(g_ui->st.current_frame%4==0){collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;batch[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);}net_step();
}
static std::vector<uint8_t> pixels105(){render89();const auto* p=openbw_framebuffer();return {p,p+openbw_framebuffer_width()*openbw_framebuffer_height()*4};}
static void direct105(const std::string& map){
 open105(map,1);for(unsigned n=0;n<4;++n)tick105();auto& c=*g_campaign;
 auto begin=[&](unsigned owner,xy pos){c.eud95_camera_dirty[owner]=false;c.eud_camera_active105[owner]=false;c.eud105_set_camera105(owner,pos);c.st.eud95.owner=int(owner);c.eud105_begin_camera105(owner);};
 for(unsigned owner=0;owner<8;++owner)for(bool reverse:{false,true}){
  const auto other=c.st.eud_cameras95[(owner+1)%8];begin(owner,{111,222});
  if(reverse)c.eud95_write(0x6284a8,555);
  c.eud95_write(0x628448,444);require95(c.eud95_read(0x62848c)==111&&c.eud95_read(0x628448)==444,"Previous/current X aliased during pass");
  if(!reverse)c.eud95_write(0x6284a8,555);
  require95(c.eud95_read(0x628470)==222&&c.eud95_read(0x6284a8)==555,"Current Y changed previous Y before commit");
  c.eud95_finish_camera95(owner);require95(c.st.eud_cameras95[owner]==xy(111,555)&&c.st.eud_cameras95[(owner+1)%8]==other,"Owner transaction commit contaminated another camera");
  require95(c.eud95_read(0x62848c)==111&&c.eud95_read(0x6284a8)==555&&!c.eud_camera_active105[owner],"Stable camera views did not converge");
 }
 begin(0,{111,222});c.eud95_write(0x628448,444);c.eud95_write(0x62848c,0xffffffffu);c.eud95_write(0x62848c,111);c.eud95_finish_camera95(0);require95(c.st.eud_cameras95[0]==xy(444,222),"Restored current bit-reader clobbered old-only camera edit");
 begin(0,{0x127b,222});c.eud95_write(0x62848c,0x3400,0xff00);require95(c.eud95_read(0x62848c)==0x347b&&c.eud95_read(0x628448)==0x127b,"Masked current write changed unselected bits or old origin");c.eud95_finish_camera95(0);
 begin(0,{111,222});c.eud95_write(0x62848c,0xffffffffu);reject105([&]{c.eud95_finish_camera95(0);},"Invalid current origin committed");require95(c.st.eud_cameras95[0]==xy(111,222),"Rejected current origin changed canonical state");c.eud95_write(0x62848c,111);c.eud95_finish_camera95(0);
 begin(0,{111,222});reject105([&]{net_save();},"Pending current-origin transaction was saved");c.eud95_finish_camera95(0);
 trigger::action center{};center.type=10;center.location=2;const auto expected=c.eud95_classic_camera95({1000,900});
 begin(0,{111,222});c.eud95_write(0x62848c,800);c.on_scenario_action(0,center);require95(c.eud105_current_camera105(0)==expected,"CenterView did not replace prior current-origin edit");c.eud95_finish_camera95(0);require95(c.st.eud_cameras95[0]==expected,"Pending origin overwrote later CenterView");
 begin(0,{111,222});c.on_scenario_action(0,center);c.eud95_write(0x6284a8,760);c.eud95_finish_camera95(0);require95(c.st.eud_cameras95[0]==xy(expected.x,760),"Current edit after CenterView lost ordered result");
 begin(0,{111,222});c.eud95_write(0x62848c,800);a_vector<uint8_t> bytes;bw_cmd command(bytes);command.eud_camera95({250,300});c.apply_commands(0,bytes.data(),bytes.size());require95(c.eud105_current_camera105(0)==xy(250,300),"Recorded camera command did not reset current candidate");c.eud95_finish_camera95(0);require95(c.st.eud_cameras95[0]==xy(250,300),"Pending raw origin overwrote later camera command");
 c.eud105_set_camera105(0,{0,0});c.eud95_project_camera95(0);auto before=pixels105();begin(0,{0,0});c.eud95_write(0x62848c,128);c.eud95_finish_camera95(0);auto after=pixels105();size_t changed=0;for(size_t i=0;i<before.size();i+=4)if(!std::equal(before.begin()+i,before.begin()+i+3,after.begin()+i))++changed;require95(changed>20,"Current origin did not move real rendered pixels");
 auto save=net_save();const auto world=world_bytes89();begin(0,{128,0});c.eud95_write(0x6284a8,500);net_restore(save);compare_world89(world,"Current camera save restore differs");require95(!g_campaign->eud_camera_active105[0]&&g_campaign->eud95_read(0x6284a8)==0,"Restore retained transient current-origin state");
 reject105([&]{g_campaign->eud95_read(0x628488);},"Unrelated camera-layout word fabricated");std::cout<<"CAMERA_PIXELS changed="<<changed<<"\n";
}
static void recorded105(const std::string& map,unsigned timing){
 open105(map,timing);std::vector<uint64_t> hashes;std::vector<xy> cameras;std::vector<uint8_t> save,world;
 auto input=[](unsigned frame){for(auto pair:{std::pair<unsigned,unsigned>{32,65},{80,66},{128,67}}){if(frame==pair.first)g_ui->cmds.eud_key95(pair.second,true);if(frame==pair.first+32)g_ui->cmds.eud_key95(pair.second,false);}};
 for(unsigned frame=0;frame<220;++frame){input(frame);tick105();hashes.push_back(sync89());cameras.push_back(g_ui->st.eud_cameras95[0]);require95(!g_campaign->eud_camera_active105[0],"Current transaction escaped a simulation step");if(frame==95){save=net_save();world=world_bytes89();}}
 require95(g_campaign->deaths[0][127]==3,"Authored current/CenterView controls did not all execute");const auto final=world_bytes89(),replay=native_replay::save();net_restore(save);compare_world89(world,"Authored camera checkpoint differs");
 for(unsigned frame=96;frame<220;++frame){input(frame);tick105();require95(sync89()==hashes[frame]&&g_ui->st.eud_cameras95[0]==cameras[frame],"Current camera saved continuation differs");}compare_world89(final,"Authored camera final world differs");
 for(int viewer:{-1,0,1}){open105(map,timing);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);for(unsigned frame=0;frame<220;++frame){native_step();if(frame%11==0)render89();require95(sync89()==hashes[frame]&&g_ui->st.eud_cameras95[0]==cameras[frame],"Current camera replay differs by viewer/render cadence");}}
}
int main(int argc,char** argv){try{std::cout<<std::unitbuf;require95(argc==3,"Usage native-eud-camera105 CORE FIXTURES");core89(argv[1]);const auto map=std::string(argv[2])+"/eud-camera-origin105.scx";camera95(map);const auto retained=checks95;direct105(map);for(unsigned timing:{1u,2u})recorded105(map,timing);close_game();std::cout<<"RESULT {\"checks\":"<<checks95<<",\"retainedCamera95Checks\":"<<retained<<",\"engineVersion\":"<<native_replay::ENGINE<<",\"savedContinuationFrames\":248,\"replayFrames\":1320,\"renderedCameraPixels\":true}\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL after "<<checks95<<" checks: "<<e.what()<<'\n';return 1;}}
