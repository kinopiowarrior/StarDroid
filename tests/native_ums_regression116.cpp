// Re-run unchanged authored UMS scenarios using the actual test116 runtime.
#define main regression116_retained_main89
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==116,"Requires engine116");
int main(int argc,char** argv){try {
 std::cout<<std::unitbuf;need89(argc==3,"Usage: ums-regression116 CORE FIXTURES");
 core89(argv[1]);const std::string dir=argv[2];
 settings89(dir+"/ums89-settings.scx");defense89(dir+"/ums89-defense.scx");
 cooperative89(dir+"/ums89-settings.scx");reuse89(dir+"/ums89-settings.scx");
 close_game();std::cout<<"RESULT {\"testedBuild\":116,\"engineVersion\":"<<native_replay::ENGINE<<",\"checks\":"<<checks89<<",\"passed\":true}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
