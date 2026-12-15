// Host-only stock AI and voice comparison. See compare239/README.md.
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
#include "compare239/area.inc"
#include "compare239/medics.inc"
#include "compare239/roles.inc"
int main(int argc,char**argv) {
    if(argc==4 && std::string(argv[3])=="dat")return extract_data(argc,argv);
    if(argc!=3)return 1;
    const std::string mode=argv[2];
    if(mode=="roles")return roles239(argc,argv);
    if(mode=="area")return area239(argc,argv);
    if(mode=="medic" || mode=="disabled")return disabled_target(argc,argv);
    return 1;
}
