// Compile exclusively against the byte-verified delivered115 runtime.
// Old replay/save bytes and per-frame traces come from that real executable.
#include STARDROID_BASELINE_RUNTIME
#include "save_contexts116.h"
int main(int argc,char** argv){try{
 require116(argc==5,"Usage: export115 CORE MELEE UMS OUTPUT");
 require116(native_replay::ENGINE==115,"Requires genuine delivered115 engine115");
 core116(argv[1]);std::filesystem::path out=argv[4];std::filesystem::create_directories(out);
 std::ofstream manifest(out/"manifest.tsv");
 for(unsigned context=0;context<6;context++){
  setup116(context,argv[2],argv[3]);unsigned frames=context==5?120:2400;
  std::string label=label116(context);std::ofstream trace(out/(label+".trace"));
  trace<<0<<'\t'<<hash116()<<'\n';
  for(unsigned n=1;n<=frames;n++){native_step();trace<<n<<'\t'<<hash116()<<'\n';}
  require116(g_ui->st.current_frame==int(frames),"Baseline stopped before save point");
  auto saved=save_game();require116(saved.size()>16&&saved[8]==22,"Expected genuine schema22 snapshot");
  auto replay=native_replay::save();auto parsed=native_replay::parse(replay.data(),replay.size());
  require116(parsed.rules.present&&parsed.frames==int(frames),"Genuine replay failed its own engine");
  write116(out/(label+".sav"),saved);write116(out/(label+".rep"),replay);
  manifest<<context<<'\t'<<frames<<'\t'<<hash116()<<'\n';
  std::ofstream future(out/(label+".future"));
  for(unsigned n=1;n<=240;n++){native_step();future<<frames+n<<'\t'<<hash116()<<'\n';}
  require116(bool(trace)&&bool(future),"Could not write baseline traces");
  std::cout<<"EXPORTED "<<label<<" frame="<<frames<<" save="<<saved.size()<<" replay="<<replay.size()<<'\n';
 }
 require116(bool(manifest),"Cannot write baseline manifest");close_game();
 std::cout<<"RESULT {\"passed\":true,\"sourceAppBuild\":115,\"sourceEngine\":115,\"schema\":22,\"contexts\":6,\"checks\":"<<compat_checks116<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
