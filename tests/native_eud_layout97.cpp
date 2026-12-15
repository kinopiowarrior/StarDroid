// Regression: decode conditional unit payloads from the saved DAT layout,
// independently of flags in the live future being discarded.
#define main retained_layout97_main
#include "native_eud_save97_base.cpp"
#undef main
#include "eud_layout97_checks.h"
int main(int argc,char** argv){try{
    if(argc<3)return 2;const bool expect_failure=argc==4;
    const std::string data=argv[1];for(int i=0;i<3;++i)open_archive(i,data+(i==0?"/StarDat.mpq":i==1?"/BrooDat.mpq":"/patch_rt.mpq"));
    layout97(argv[2],expect_failure);
    std::cout<<"PASS "<<checks95<<" candidate DAT layout checks\n";close_game();return 0;
}catch(const std::exception& error){std::cerr<<"FAIL: "<<error.what()<<'\n';return 1;}}
