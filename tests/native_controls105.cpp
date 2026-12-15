#define main controls105_retained_main
#include "native_controls80.cpp"
#undef main
static_assert(native_replay::ENGINE==105,"Retained controls evidence requires ENGINE105");
int main(int argc,char**argv){try{std::cout.setf(std::ios::unitbuf);require(argc==3,"Usage CORE_DIR STARCRAFT_MPQ");std::string data=argv[1];open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");open_archive(2,data+"/patch_rt.mpq");drone(argv[2]);invincibility(argv[2]);close_game();std::cout<<"RESULT {\"engineVersion\":105,\"retainedControls80\":true,\"passed\":true}\n";return 0;}catch(const std::exception&ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}}
