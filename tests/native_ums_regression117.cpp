// Re-run unchanged authored UMS scenarios using the actual test117 runtime.
#define main regression117_retained_main89
#include "native_ums_integration89.cpp"
#undef main
#include "score_difficulty_checks117.h"
static_assert(native_replay::ENGINE==117,"Requires engine117");
int main(int argc,char** argv){try {
 std::cout<<std::unitbuf;need89(argc==4,"Usage: ums-regression117 CORE FIXTURES SCORE_OUTPUT");
 core89(argv[1]);const std::string dir=argv[2];
 score_difficulty_checks117(argv[1],dir,argv[3]);
 settings89(dir+"/ums89-settings.scx");defense89(dir+"/ums89-defense.scx");
 cooperative89(dir+"/ums89-settings.scx");reuse89(dir+"/ums89-settings.scx");
 close_game();std::cout<<"RESULT {\"testedBuild\":117,\"engineVersion\":"<<native_replay::ENGINE<<",\"checks\":"<<checks89<<",\"passed\":true}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
