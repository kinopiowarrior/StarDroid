// This executable is built exclusively against the byte-verified delivered114
// runtime. Never manufacture "old" snapshots by changing the candidate header.
#include STARDROID_BASELINE_RUNTIME
#include "save_contexts115.h"
int main(int argc,char** argv){try{
 require115(argc==5,"Usage: export114 CORE MELEE UMS OUTPUT");
 require115(native_replay::ENGINE==113,"Requires delivered114's actual replay113 runtime");
 core115(argv[1]);std::filesystem::path out=argv[4];std::filesystem::create_directories(out);
 std::ofstream manifest(out/"manifest.tsv");
 for(unsigned context=0;context<6;context++){
  setup115(context,argv[2],argv[3]);unsigned frames=context==5?120:2400;
  for(unsigned n=0;n<frames;n++)native_step();
  require115(g_ui->st.current_frame==int(frames),"Baseline stopped before save point");
  auto saved=save_game();require115(saved.size()>16&&saved[8]==22,"Expected genuine schema22 snapshot");
  auto replay=native_replay::save();auto parsed=native_replay::parse(replay.data(),replay.size());
  require115(parsed.rules.present&&parsed.frames==int(frames),"Baseline replay did not validate in its own engine");
  std::string label=label115(context);write115(out/(label+".sav"),saved);write115(out/(label+".rep"),replay);
  manifest<<context<<'\t'<<frames<<'\t'<<hash115()<<'\n';
  std::cout<<"EXPORTED "<<label<<" frame="<<frames<<" save="<<saved.size()<<" replay="<<replay.size()<<'\n';
 }
 require115(bool(manifest),"Cannot write baseline manifest");close_game();
 std::cout<<"RESULT {\"passed\":true,\"sourceAppBuild\":114,\"sourceEngine\":113,\"schema\":22,\"contexts\":6,\"checks\":"<<compat_checks115<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
