// Import genuine delivered110/schema19 snapshots; candidate never creates old inputs.
#define main migration111_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
#include <filesystem>

struct fixture111 {
 std::string label,map,file;unsigned frame=0,profile=0,damage=0,redraw=0;
 int image_index=-1,image_id=-1;unsigned remap=0;size_t free_index=0;unsigned free_rate=0,options=0;
};
static unsigned imports111=0,frames111=0;
static std::vector<uint8_t> read111(const std::filesystem::path& path){
 std::ifstream f(path,std::ios::binary);need89(bool(f),"Missing genuine110 save");return {std::istreambuf_iterator<char>(f),{}};
}
static uint64_t schema111(const std::vector<uint8_t>& bytes){
 need89(bytes.size()>=16,"Truncated save header");uint64_t n=0;for(unsigned i=0;i<8;++i)n|=uint64_t(bytes[8+i])<<(8*i);return n;
}
static void load111(const fixture111& f){
 close_game();open_archive(3,f.map);
 int races[]={2,0,1,1,1,1,2,1},controllers[]={1,0,0,0,0,0,2,0},teams[]={1,2,3,4,5,6,7,8};
 configured_init(640,480,0,races,controllers,0,true,false,false,teams,false,false,true,nullptr,nullptr,0,f.profile,24);
 need89(g_campaign&&g_ui->game_st.eud_enabled95==(f.profile!=0),"Genuine110 fixture mode differs");
}
static void dirty111(){
 g_campaign->scenario_center_active111=true;g_campaign->scenario_center_pending111=false;
 g_campaign->scenario_center_owner111=0;g_campaign->scenario_center_target111={432,320};
 g_campaign->scenario_center_accel111=8;g_campaign->scenario_center_phase111=1;
 for(auto& p:g_campaign->generic_targets111)p={777,888};
 for(auto* list:{&g_campaign->threads,&g_campaign->spawned})for(auto& thread:*list)thread.kill_state111=2;
 auto& e=g_ui->st.eud95;e.options109=0;e.recovered109=0;e.last_recovery_kind109=0;e.last_recovery_address109=0;e.repulse_layout109=0;
 e.pause_remaining104.fill(3);e.damage_factors103[6]=999;e.screen_redraw_tiles103[17]=255;
 for(auto& unit:g_ui->st.units_container.free_list)unit.shield_construction_rate=fp8::from_raw(0x2468);
 for(auto& pointer:g_ui->st.eud_pointer105){pointer.flags=2;pointer.x=222;pointer.y=111;}
 for(auto* unit:ptr(g_ui->st.visible_units))unit->unused_0x08c105=0x5678;
}
static void verify111(const fixture111& f){
 need89(!g_campaign->threads.empty(),"Genuine110 snapshot lost its populated stock AI thread");
 need89(!g_campaign->scenario_center_active111&&!g_campaign->scenario_center_pending111&&g_campaign->scenario_center_owner111==-1&&g_campaign->scenario_center_target111==xy{}&&g_campaign->scenario_center_accel111==0&&g_campaign->scenario_center_phase111==0,"Old schema19 did not clear Center View state");
 for(auto p:g_campaign->generic_targets111)need89(p==xy{},"Old schema19 did not clear generic AI target");
 for(auto* list:{&g_campaign->threads,&g_campaign->spawned})for(auto& thread:*list)need89(thread.kill_state111==0,"Old schema19 did not clear AI thread kill state");
 auto& e=g_ui->st.eud95;
 need89(g_ui->st.current_frame==int(f.frame)&&!g_ui->outcome,"Restored110 snapshot is not active frame120");
 need89(e.timing_profile99==f.profile&&e.options109==f.options,"Saved timing/options changed");
 need89(e.recovered109==(f.profile?9+f.profile:0)&&e.last_recovery_kind109==(f.profile?7:0)&&e.last_recovery_address109==(f.profile?0x12340000u+f.profile:0),"Schema19 recovery diagnostics changed");
 need89(e.repulse_layout109==1,"Schema19 repulsion layout changed");
 auto* free=g_ui->st.units_container.try_get(f.free_index);need89(free&&unsigned(free->shield_construction_rate.raw_value)==f.free_rate,"Dormant free-unit shield rate lost");
 bool is_free=false;for(auto& unit:g_ui->st.units_container.free_list)if(unit.index==f.free_index)is_free=true;
 need89(is_free,"Saved free slot became allocated");
 need89(e.damage_factors103[6]==f.damage&&e.screen_redraw_tiles103[17]==f.redraw,"Schema19 damage/redraw state changed");
 if(f.profile){
  const eud_pause104::table quotas{{0,1,2,3,4,5,254,255}};
  need89(e.pause_remaining104==quotas&&!e.game_paused104,"Saved pause quota/state changed");
  auto pointer=g_ui->st.eud_pointer105[0];need89(pointer.flags==8&&pointer.x==321&&pointer.y==123,"Saved synchronized pointer changed");
  need89(e.drop_last_closed105==f.frame*42u&&e.drop_remaining105==7,"Saved disconnect countdown changed");
  need89(g_ui->st.eud_chat_recipients105[0]==3,"Saved chat recipient changed");
  auto& queue=g_ui->st.eud_command_buffers105[0];need89(queue.used==0,"Saved queue length changed");for(auto b:queue.bytes)need89(b==0xa5,"Saved queue backing changed");
  for(auto* unit:ptr(g_ui->st.visible_units))need89(unit->unused_0x08c105==0x1234,"Saved per-unit word changed");
 }
 if(f.image_index>=0){
  auto* image=g_ui->st.images_container.try_get(size_t(f.image_index));
  need89(image&&image->image_type&&int(image->image_type->id)==f.image_id,"Saved image identity changed");
  need89(image->modifier==9&&image->remap_palette104==f.remap&&image->image_type->color_shift==5,"Saved image capture recomputed from later DAT edit");
 }
}
int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);need89(argc==3,"Usage: migration111 CORE GENUINE110_SAVES");need89(native_replay::ENGINE==111,"Migration candidate must be111");core89(argv[1]);
 std::filesystem::path dir=argv[2];std::ifstream manifest(dir/"manifest.tsv");need89(bool(manifest),"Missing genuine110 manifest");std::string line;
 while(std::getline(manifest,line)){
  std::vector<std::string> columns;std::istringstream row(line);std::string value;while(std::getline(row,value,'\t'))columns.push_back(value);
  need89(columns.size()==13,"Unexpected genuine110 manifest columns");fixture111 f;
  f.label=columns[0];f.map=columns[1];f.file=columns[2];f.frame=std::stoul(columns[3]);f.profile=std::stoul(columns[4]);f.damage=std::stoul(columns[5]);f.redraw=std::stoul(columns[6]);f.image_index=std::stoi(columns[7]);f.image_id=std::stoi(columns[8]);f.remap=std::stoul(columns[9]);f.free_index=std::stoull(columns[10]);f.free_rate=std::stoul(columns[11]);f.options=std::stoul(columns[12]);
  auto old=read111(dir/f.file);need89(schema111(old)==19,"Genuine110 input must be schema19");load111(f);dirty111();restore_game(old);verify111(f);
  auto current=save_game();need89(schema111(current)==20,"Candidate save schema changed unexpectedly");auto initial=world_bytes89();std::vector<uint64_t> hashes;
  for(unsigned i=0;i<120;++i){auto before=g_ui->st.current_frame;native_step();need89(g_ui->st.current_frame==before+1&&!g_ui->outcome,"Imported110 continuation stopped");hashes.push_back(sync89());++frames111;}
  const auto final=world_bytes89();
  for(unsigned branch=0;branch<2;++branch){
   dirty111();restore_game(branch?current:old);verify111(f);compare_world89(initial,"Repeated110 import changed canonical initial world");
   for(unsigned i=0;i<120;++i){auto before=g_ui->st.current_frame;native_step();need89(g_ui->st.current_frame==before+1&&!g_ui->outcome,"Restored110 continuation stopped");need89(sync89()==hashes[i],"Imported/current continuation diverged");++frames111;}
   compare_world89(final,"Imported/current continuation worlds differ");
  }
  ++imports111;std::cout<<"PASS genuine110 "<<f.label<<" schema19 with3x120 actual continuation frames\n";
 }
 need89(imports111==3,"Expected ordinary, Classic and Modern110 saves");close_game();
 std::cout<<"RESULT {\"testedBuild\":111,\"targetSchema\":20,\"genuine110Saves\":"<<imports111<<",\"actualContinuationFrames\":"<<frames111<<",\"checks\":"<<checks89<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
