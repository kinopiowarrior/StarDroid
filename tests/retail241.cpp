// Host-only 241 tests. See compare241/README.md.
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
#include "compare241/states.inc"
#include "compare241/release.inc"
#include "compare241/actions.inc"
#include "compare241/alerts.inc"
int main(int argc,char**argv) {
 if(argc==4 && std::string(argv[3])=="dat")return extract_data(argc,argv);
 if(argc!=3 && !(argc==4 && std::string(argv[3])=="eud"))return 1;
 const std::string mode=argv[2];
 if(mode=="release")return release241(argc,argv);
 if(mode=="alerts" || mode=="prior")return alerts241(argc,argv);
 if(mode=="actions" || mode=="old-actions")return actions241(argc,argv);
 if(mode=="states" || mode=="legacy")return states241(argc,argv);
 return 1;
}
