// Restore real delivered112/schema21 bytes, never a down-versioned candidate save.
#define main migration113_integration_main
#include "native_ums_integration89.cpp"
#undef main
#include <filesystem>
int main(int argc,char** argv){try{
 need89(argc==3,"Usage: migration113 CORE EXPORT_DIR");core89(argv[1]);std::filesystem::path dir=argv[2];std::ifstream manifest(dir/"manifest.tsv");need89(bool(manifest),"Missing genuine112 manifest");
 unsigned imported=0;std::string label,map,file;unsigned frame,profile,melee,level;uint64_t initial,continued;
 while(manifest>>label>>map>>file>>frame>>profile>>melee>>level>>initial>>continued){
  close_game();open_archive(3,map);int races[]={2,0,1,1,1,1,2,1},controllers[]={1,0,0,0,0,0,2,0},teams[]={1,2,3,4,5,6,7,8};
  configured_init(640,480,0,races,controllers,level,true,false,false,teams,false,false,!melee,nullptr,nullptr,0,profile,24);
  std::ifstream in(dir/file,std::ios::binary);std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(in),{}};need89(bytes.size()>16&&bytes[8]==21,"Not genuine schema21 bytes");
  restore_game(bytes);need89(!g_ui->game_st.match_options113,"Legacy save gained match options");need89(g_ui->st.current_frame==int(frame)&&sync89()==initial,"Schema21 restored world/hash differs");
  for(unsigned i=0;i<120;++i)native_step();need89(sync89()==continued,"Schema21 continuation differs from genuine112");
  auto current=save_game();need89(current[8]==22,"Migrated save did not use schema22");restore_game(current);need89(sync89()==continued,"Migrated schema22 roundtrip changed state");
  auto& rules=const_cast<game_state&>(g_ui->game_st);rules.match_options113=8;bool rejected=false;try{restore_game(bytes);}catch(const std::exception&){rejected=true;}need89(rejected,"Legacy save accepted incompatible smart casting");rules.match_options113=0;
  ++imported;std::cout<<"PASS imported genuine112 "<<label<<" with exact120-frame continuation\n";
 }
 need89(imported==6,"Missing genuine112 contexts");close_game();std::cout<<"PASS "<<checks89<<" schema21-to22 checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
