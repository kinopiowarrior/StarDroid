// Compile exclusively against the byte-verified delivered117 runtime.
// Old replay/save bytes and per-frame traces come from that real executable.
#include STARDROID_BASELINE_RUNTIME
#include "save_contexts118.h"
int main(int argc,char** argv){try{
 require118(argc==5,"Usage: export117 CORE MELEE UMS OUTPUT");
 require118(native_replay::ENGINE==117,"Requires genuine delivered117 engine117");
 core118(argv[1]);std::filesystem::path out=argv[4];std::filesystem::create_directories(out);
 std::ofstream manifest(out/"manifest.tsv");
 for(unsigned context=0;context<6;context++){
  setup118(context,argv[2],argv[3]);unsigned frames=context==5?120:2400;
  std::string label=label118(context);std::ofstream trace(out/(label+".trace"));
  trace<<0<<'\t'<<hash118()<<'\n';
  for(unsigned n=1;n<=frames;n++){native_step();trace<<n<<'\t'<<hash118()<<'\n';}
  require118(g_ui->st.current_frame==int(frames),"Baseline stopped before save point");
  auto saved=save_game();require118(saved.size()>16&&saved[8]==22,"Expected genuine schema22 snapshot");
  auto replay=native_replay::save();auto parsed=native_replay::parse(replay.data(),replay.size());
  require118(parsed.rules.present&&parsed.frames==int(frames),"Genuine replay failed its own engine");
  write118(out/(label+".sav"),saved);write118(out/(label+".rep"),replay);
  const auto before_score=hash118();
  std::ofstream score(out/(label+".stats"));score<<g_ui->stats_text();
  require118(bool(score)&&hash118()==before_score,"Baseline score export changed the world");
  manifest<<context<<'\t'<<frames<<'\t'<<hash118()<<'\n';
  std::ofstream future(out/(label+".future"));
  for(unsigned n=1;n<=240;n++){native_step();future<<frames+n<<'\t'<<hash118()<<'\n';}
  require118(bool(trace)&&bool(future),"Could not write baseline traces");
  std::cout<<"EXPORTED "<<label<<" frame="<<frames<<" save="<<saved.size()<<" replay="<<replay.size()<<'\n';
 }
 require118(bool(manifest),"Cannot write baseline manifest");close_game();
 std::cout<<"RESULT {\"passed\":true,\"sourceAppBuild\":117,\"sourceEngine\":117,\"schema\":22,\"contexts\":6,\"checks\":"<<compat_checks118<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
