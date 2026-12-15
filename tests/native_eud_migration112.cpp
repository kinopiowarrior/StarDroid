// Import genuine delivered111/schema20 snapshots; candidate never creates old inputs.
#define main migration112_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
#include <filesystem>

struct fixture112 {
 std::string label,map,file;unsigned frame=0,profile=0,damage=0,redraw=0;
 int image_index=-1,image_id=-1;unsigned remap=0;size_t free_index=0;unsigned free_rate=0,options=0;
 bool melee=false;unsigned level=0,kill=0;xy target{};
 bool center_active=false,center_pending=false;int center_owner=-1;xy center_target{};unsigned center_accel=0,center_phase=0;
};
static unsigned imports112=0,frames112=0;
static std::vector<uint8_t> read112(const std::filesystem::path& path){
 std::ifstream f(path,std::ios::binary);need89(bool(f),"Missing genuine111 save");return {std::istreambuf_iterator<char>(f),{}};
}
static uint64_t schema112(const std::vector<uint8_t>& bytes){
 need89(bytes.size()>=16,"Truncated save header");uint64_t n=0;for(unsigned i=0;i<8;++i)n|=uint64_t(bytes[8+i])<<(8*i);return n;
}
static void load112(const fixture112& f){
 close_game();open_archive(3,f.map);
 int races[]={2,0,1,1,1,1,2,1},controllers[]={1,0,0,0,0,0,2,0},teams[]={1,2,3,4,5,6,7,8};
 configured_init(640,480,0,races,controllers,f.level,true,false,false,teams,false,false,!f.melee,nullptr,nullptr,0,f.profile,24);
 need89(g_campaign&&g_ui->game_st.eud_enabled95==(f.profile!=0),"Genuine111 fixture mode differs");
}
static std::vector<uint8_t> world112(){
 auto bytes=world_bytes89();native_save::Codec c(false,bytes,g_ui->st);auto& a=*g_campaign;
 c.fields(a.extra_towns,a.generic_targets111,a.request_policies112,a.pending_spending112,a.region_policy112s,a.regions112,
  a.scenario_center_active111,a.scenario_center_pending111,a.scenario_center_owner111,a.scenario_center_target111,a.scenario_center_accel111,a.scenario_center_phase111,
  a.scenario_center_node112,a.scenario_center_list_owner112,a.scenario_center_action112,a.melee_ai,a.melee_ai_level);return bytes;
}
static void dirty112(){
 // Contaminate every new21 field before importing a real20 snapshot.
 for(auto& t:g_campaign->towns)t.player_needs112={{0,3,4}};
 for(auto& list:g_campaign->extra_towns)for(auto& t:list)t.player_needs112={{0,3,4}};
 for(auto& list:g_campaign->pending_spending112)list={{0,1,67},{1,1,31}};
 for(auto& p:g_campaign->request_policies112){p.wanted_unit=7;p.default_build=false;p.farms_timing=false;}
 for(auto& p:g_campaign->region_policy112s){p.repeat_attacks=7;p.difficulty=4;p.default_min=9;p.max_force=73;p.target_expansion=true;p.attack_phase=2;p.attack_town=1;p.target_region=2;p.staging_region=3;p.started=11;p.last_progress=12;p.target={333,444};p.staging={555,666};p.target_unit=bwgame::unit_id(1,1);}
 for(auto& list:g_campaign->regions112){campaign_ai::region_state112 r;r.region=1;r.state=7;r.flags=2;r.last_scouted=18;r.detector=bwgame::unit_id(1,1);list={r};}
 g_campaign->scenario_center_node112=0x12345678;g_campaign->scenario_center_action112=17;g_campaign->scenario_center_list_owner112=3;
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
static void verify112(const fixture112& f){
 need89(!g_campaign->threads.empty(),"Genuine111 snapshot lost its populated stock AI thread");
 need89(g_campaign->scenario_center_active111==f.center_active&&g_campaign->scenario_center_pending111==f.center_pending&&g_campaign->scenario_center_owner111==f.center_owner&&g_campaign->scenario_center_target111==f.center_target&&g_campaign->scenario_center_accel111==f.center_accel&&g_campaign->scenario_center_phase111==f.center_phase,"Schema20 Center View state was not preserved");
 need89(g_campaign->generic_targets111[0]==f.target,"Schema20 populated generic AI target changed");
 for(size_t owner=1;owner<8;++owner)need89(g_campaign->generic_targets111[owner]==xy{},"Schema20 idle generic AI target changed");
 need89(g_campaign->threads.back().kill_state111==f.kill,"Schema20 AI thread kill state changed");
 need89(!g_campaign->scenario_center_node112&&!g_campaign->scenario_center_action112&&g_campaign->scenario_center_list_owner112==-1,"Schema20 import retained new EUD presentation bindings");
 for(const auto& t:g_campaign->towns)need89(t.player_needs112.empty(),"Schema20 import retained new town player needs");
 for(const auto& list:g_campaign->extra_towns)for(const auto& t:list)need89(t.player_needs112.empty(),"Schema20 import retained new expansion player needs");
 for(const auto& list:g_campaign->pending_spending112)need89(list.empty(),"Schema20 import retained new spending requests");
 for(const auto& p:g_campaign->request_policies112)need89(p.wanted_unit==-1&&p.default_build&&p.farms_timing,"Schema20 import retained new request policies");
 for(unsigned owner=0;owner<8;++owner){
  bool campaign=g_campaign->towns[owner].campaign;for(const auto& t:g_campaign->extra_towns[owner])campaign=campaign||t.campaign;
  const auto& p=g_campaign->region_policy112s[owner];
  need89(!p.repeat_attacks&&p.difficulty==unsigned(campaign)&&!p.default_min&&!p.max_force&&!p.target_expansion&&!p.attack_phase&&!p.attack_town&&p.target_region==-1&&p.staging_region==-1&&!p.started&&!p.last_progress&&p.target==xy{}&&p.staging==xy{}&&!p.target_unit.raw_value,"Schema20 import retained new region policy or lost legacy campaign flag");
  need89(g_campaign->regions112[owner].empty(),"Schema20 import retained new region/scouting state");
 }
 need89(g_campaign->melee_ai==f.melee&&(!f.melee||g_campaign->melee_ai_level==int(f.level)),"Schema20 setup policy changed");
 auto& e=g_ui->st.eud95;
 need89(g_ui->st.current_frame==int(f.frame)&&!g_ui->outcome,"Restored111 snapshot is not active recorded frame");
 need89(e.timing_profile99==f.profile&&e.options109==f.options,"Saved timing/options changed");
 need89(e.recovered109==(f.profile?9+f.profile:0)&&e.last_recovery_kind109==(f.profile?7:0)&&e.last_recovery_address109==(f.profile?0x12340000u+f.profile:0),"Schema20 recovery diagnostics changed");
 need89(e.repulse_layout109==1,"Schema20 repulsion layout changed");
 auto* free=g_ui->st.units_container.try_get(f.free_index);need89(free&&unsigned(free->shield_construction_rate.raw_value)==f.free_rate,"Dormant free-unit shield rate lost");
 bool is_free=false;for(auto& unit:g_ui->st.units_container.free_list)if(unit.index==f.free_index)is_free=true;
 need89(is_free,"Saved free slot became allocated");
 need89(e.damage_factors103[6]==f.damage&&e.screen_redraw_tiles103[17]==f.redraw,"Schema20 damage/redraw state changed");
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
 std::cout.setf(std::ios::unitbuf);need89(argc==3,"Usage: migration112 CORE GENUINE111_SAVES");need89(native_replay::ENGINE==112,"Migration candidate must be112");core89(argv[1]);
 std::filesystem::path dir=argv[2];std::ifstream manifest(dir/"manifest.tsv");need89(bool(manifest),"Missing genuine111 manifest");std::string line;
 while(std::getline(manifest,line)){
  std::vector<std::string> columns;std::istringstream row(line);std::string value;while(std::getline(row,value,'\t'))columns.push_back(value);
  need89(columns.size()==25,"Unexpected genuine111 manifest columns");fixture112 f;
  f.label=columns[0];f.map=columns[1];f.file=columns[2];f.frame=std::stoul(columns[3]);f.profile=std::stoul(columns[4]);f.damage=std::stoul(columns[5]);f.redraw=std::stoul(columns[6]);f.image_index=std::stoi(columns[7]);f.image_id=std::stoi(columns[8]);f.remap=std::stoul(columns[9]);f.free_index=std::stoull(columns[10]);f.free_rate=std::stoul(columns[11]);f.options=std::stoul(columns[12]);
  f.melee=std::stoul(columns[13]);f.level=std::stoul(columns[14]);f.target={std::stoi(columns[15]),std::stoi(columns[16])};f.kill=std::stoul(columns[17]);f.center_active=std::stoul(columns[18]);f.center_pending=std::stoul(columns[19]);f.center_owner=std::stoi(columns[20]);f.center_target={std::stoi(columns[21]),std::stoi(columns[22])};f.center_accel=std::stoul(columns[23]);f.center_phase=std::stoul(columns[24]);
  auto old=read112(dir/f.file);need89(schema112(old)==20,"Genuine111 input must be schema20");load112(f);dirty112();restore_game(old);verify112(f);
  auto current=save_game();need89(schema112(current)==21,"Candidate save schema changed unexpectedly");auto initial=world112();std::vector<uint64_t> hashes;
  for(unsigned i=0;i<120;++i){auto before=g_ui->st.current_frame;native_step();need89(g_ui->st.current_frame==before+1&&!g_ui->outcome,"Imported111 continuation stopped");hashes.push_back(sync89());++frames112;}
  const auto final=world112();
  for(unsigned branch=0;branch<2;++branch){
   dirty112();restore_game(branch?current:old);verify112(f);need89(world112()==initial,"Repeated111 import changed canonical initial world");
   for(unsigned i=0;i<120;++i){auto before=g_ui->st.current_frame;native_step();need89(g_ui->st.current_frame==before+1&&!g_ui->outcome,"Restored111 continuation stopped");need89(sync89()==hashes[i],"Imported/current continuation diverged");++frames112;}
   need89(world112()==final,"Imported/current continuation worlds differ");
  }
  ++imports112;std::cout<<"PASS genuine111 "<<f.label<<" schema20 with3x120 actual continuation frames\n";
 }
 need89(imports112==5,"Expected ordinary, Classic, Modern, active Center View and Hard melee111 saves");close_game();
 std::cout<<"RESULT {\"testedBuild\":112,\"targetSchema\":21,\"genuine111Saves\":"<<imports112<<",\"actualContinuationFrames\":"<<frames112<<",\"checks\":"<<checks89<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
