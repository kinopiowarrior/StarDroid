// Host-only stock spell and transmission comparison. See compare240/README.md.
#define main orig_main
#include "native_ums_triggers89.cpp"
#undef main
int extract_data(int argc,char**argv) {
#include "compare236/init.inc"
for (auto n:{"units","weapons","orders","sprites","images","techdata","upgrades"}) {
    a_vector<uint8_t> data;
    g.load_data_file(data,format("arr/%s.dat",n));
    auto f=fopen((std::string(argv[2])+"/"+n+".dat").c_str(),"wb");
    if (!f || fwrite(data.data(),1,data.size(),f)!=data.size() || fclose(f)) return 1;
}
return 0;}

#include <sys/wait.h>
#include <unistd.h>
#include "compare240/states.inc"
#include "compare240/speaker.inc"
#include "compare240/cast.inc"
#include "compare240/timer.inc"
int main(int argc,char**argv) {
 if(argc==4 && std::string(argv[3])=="dat")return extract_data(argc,argv);
 if(argc!=3)return 1;
 const std::string mode=argv[2];
 if(mode=="speaker")return speaker240(argc,argv);
 if(mode=="cast")return cast240(argc,argv);
 if(mode=="timer")return timer240(argc,argv);
 if(mode=="states")return states240(argc,argv);
 return 1;
}
