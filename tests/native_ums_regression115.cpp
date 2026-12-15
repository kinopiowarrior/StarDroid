// Re-run unchanged authored UMS scenarios using the actual test115 runtime.
#define main regression115_retained_main89
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==115,"Requires engine115");
int main(int argc,char** argv){try {
 std::cout<<std::unitbuf;need89(argc==3,"Usage: ums-regression115 CORE FIXTURES");
 core89(argv[1]);const std::string dir=argv[2];
 settings89(dir+"/ums89-settings.scx");defense89(dir+"/ums89-defense.scx");
 cooperative89(dir+"/ums89-settings.scx");reuse89(dir+"/ums89-settings.scx");
 close_game();std::cout<<"RESULT {\"testedBuild\":"<<native_replay::ENGINE<<",\"checks\":"<<checks89<<",\"passed\":true}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
