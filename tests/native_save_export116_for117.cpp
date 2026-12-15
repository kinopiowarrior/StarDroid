// Compile exclusively against the byte-verified delivered116 runtime.
// Old replay/save bytes and per-frame traces come from that real executable.
#include STARDROID_BASELINE_RUNTIME
#include "save_contexts117.h"
int main(int argc,char** argv){try{
 require117(argc==5,"Usage: export116 CORE MELEE UMS OUTPUT");
 require117(native_replay::ENGINE==116,"Requires genuine delivered116 engine116");
 core117(argv[1]);std::filesystem::path out=argv[4];std::filesystem::create_directories(out);
 std::ofstream manifest(out/"manifest.tsv");
 for(unsigned context=0;context<6;context++){
  setup117(context,argv[2],argv[3]);unsigned frames=context==5?120:2400;
  std::string label=label117(context);std::ofstream trace(out/(label+".trace"));
  trace<<0<<'\t'<<hash117()<<'\n';
  for(unsigned n=1;n<=frames;n++){native_step();trace<<n<<'\t'<<hash117()<<'\n';}
  require117(g_ui->st.current_frame==int(frames),"Baseline stopped before save point");
  auto saved=save_game();require117(saved.size()>16&&saved[8]==22,"Expected genuine schema22 snapshot");
  auto replay=native_replay::save();auto parsed=native_replay::parse(replay.data(),replay.size());
  require117(parsed.rules.present&&parsed.frames==int(frames),"Genuine replay failed its own engine");
  write117(out/(label+".sav"),saved);write117(out/(label+".rep"),replay);
  const auto before_score=hash117();
  std::ofstream score(out/(label+".stats"));score<<g_ui->stats_text();
  require117(bool(score)&&hash117()==before_score,"Baseline score export changed the world");
  manifest<<context<<'\t'<<frames<<'\t'<<hash117()<<'\n';
  std::ofstream future(out/(label+".future"));
  for(unsigned n=1;n<=240;n++){native_step();future<<frames+n<<'\t'<<hash117()<<'\n';}
  require117(bool(trace)&&bool(future),"Could not write baseline traces");
  std::cout<<"EXPORTED "<<label<<" frame="<<frames<<" save="<<saved.size()<<" replay="<<replay.size()<<'\n';
 }
 require117(bool(manifest),"Cannot write baseline manifest");close_game();
 std::cout<<"RESULT {\"passed\":true,\"sourceAppBuild\":116,\"sourceEngine\":116,\"schema\":22,\"contexts\":6,\"checks\":"<<compat_checks117<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
