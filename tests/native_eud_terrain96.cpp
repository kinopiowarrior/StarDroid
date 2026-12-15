#define main terrain96_retained_main
#include "native_ums_integration89.cpp"
#undef main
#include <functional>
static unsigned checks96=0;
static void check96(bool value,const char* why){++checks96;need89(value,why);}
static void load96(const std::string& path){
 close_game();open_archive(3,path);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true);
 check96(g_campaign&&g_ui->game_st.eud_enabled95,"EUD fixture failed to launch");g_campaign->eud95_initialize();
}
static void reject96(const std::function<void()>& action,const char* why){
 bool rejected=false;try{action();}catch(const std::exception& e){rejected=std::string(e.what()).find("EUD compatibility:")!=std::string::npos;}
 check96(rejected,why);
}

int main(int argc,char** argv){try{
 check96(argc==3,"Usage native-eud-terrain96 CORE_DIR FIXTURE_DIR");core89(argv[1]);
 load96(std::string(argv[2])+"/eud95-arithmetic.scx");
 const auto& raw=g_campaign->eud96_terrain_assets96();
 const a_vector<uint8_t>* files[]={&g_ui->global_st.tileset_cv5.at(g_ui->game_st.tileset_index),&raw[0],&raw[1]};
 const uint32_t pointers[]={0x6d5ec8u,0x628458u,0x628444u};
 const uint32_t bases[]={0x72000000u,0x72100000u,0x72400000u};
 uint64_t words=0;
 for(unsigned kind=0;kind<3;++kind){
  const auto& bytes=*files[kind];check96(!bytes.empty()&&bytes.size()%4==0,"Invalid original terrain fixture");
  check96(g_campaign->eud95_read(pointers[kind])==bases[kind],"Terrain pointer differs");
  for(size_t i=0;i<bytes.size();i+=4){
   uint32_t expected=uint32_t(bytes[i])|(uint32_t(bytes[i+1])<<8)|(uint32_t(bytes[i+2])<<16)|(uint32_t(bytes[i+3])<<24);
   check96(g_campaign->eud95_read(bases[kind]+uint32_t(i))==expected,"Terrain mapping differs from imported bytes");++words;
  }
  reject96([&]{g_campaign->eud95_read(bases[kind]+uint32_t(bytes.size()));},"Terrain read crossed asset boundary");
  for(uint32_t address:{pointers[kind],bases[kind]}){
   const uint32_t original=g_campaign->eud95_read(address);
   g_campaign->eud95_write(address,original^1u);
   check96(g_campaign->eud95_read(address)==(original^1u),"Terrain subtract/restore shadow not readable");
   g_campaign->eud95_write(address,original);
   check96(g_campaign->eud95_read_shadow.empty(),"Restored terrain read left temporary state");
  }
 }
 // The read-only view must not change collision or graphics data, and a
 // lasting write is rejected at the trigger-pass boundary.
 const auto before=g_ui->game_st.cv5.front().mega_tile_index;
 const uint32_t original=g_campaign->eud95_read(bases[0]);g_campaign->eud95_write(bases[0],original^1u);
 state_functions::execute_trigger_struct ets{};
 reject96([&]{g_campaign->scenario_eud_triggers95(0,ets);},"Persistent terrain-data mutation accepted");
 check96(before==g_ui->game_st.cv5.front().mega_tile_index,"Terrain shadow mutated native tiles");
 // Retry after a malformed import must reject the cached bytes again.
 auto loader=g_campaign->load_data_file;unsigned loads=0;
 g_campaign->eud96_terrain_raw96={};
 g_campaign->load_data_file=[&](a_vector<uint8_t>& bytes,a_string){bytes.assign(3,1);++loads;};
 reject96([&]{g_campaign->eud96_terrain_assets96();},"Malformed terrain import accepted");
 reject96([&]{g_campaign->eud96_terrain_assets96();},"Retry accepted malformed terrain cache");
 check96(loads==2,"Malformed terrain retry did not exercise cached bytes");
 g_campaign->load_data_file=loader;g_campaign->eud96_terrain_raw96={};
 close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"importedTerrainWords\":"<<words<<",\"files\":3,\"boundedReads\":true,\"persistentWritesRejected\":true}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
