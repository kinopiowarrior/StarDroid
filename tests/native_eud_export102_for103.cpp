// Compile ONLY against the pristine uploaded test102 runtime.
#include STARDROID_BASELINE_RUNTIME
#include <fstream>
#include <iostream>
#include <filesystem>
int main(int argc,char** argv) { try {
    if(argc!=5)throw std::runtime_error("Usage: export102 CORE ORDINARY_MAP EUD_MAP OUT");
    if(native_replay::ENGINE!=102)throw std::runtime_error("Exporter requires genuine test102");
    const std::string core=argv[1];
    open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
    std::filesystem::path out=argv[4];std::filesystem::create_directories(out);
    std::ofstream manifest(out/"manifest.tsv");
    for(unsigned profile=0;profile<3;++profile) {
        close_game();const std::string map=argv[profile?3:2];open_archive(3,map);
        int races[]={2,0,1,1,1,1,2,1},controllers[]={1,0,0,0,0,0,2,0},teams[]={1,2,3,4,5,6,7,8};
        configured_init(640,480,0,races,controllers,0,true,false,false,teams,false,false,true,nullptr,nullptr,0,profile,24);
        std::vector<uint8_t> check;native_save::Codec codec(false,check,g_ui->st);
        if(codec.version!=15)throw std::runtime_error("Exporter requires genuine schema15");
        if(g_ui->game_st.eud_enabled95!=(profile!=0))throw std::runtime_error("Fixture mode differs");
        for(int i=0;i<120;++i)native_step();
        if(g_ui->st.current_frame!=120)throw std::runtime_error("Baseline fixture did not advance");
        auto saved=save_game();std::string label=profile==0?"ordinary_ums":profile==1?"classic":"modern";
        std::ofstream bytes(out/(label+".sav"),std::ios::binary);
        bytes.write(reinterpret_cast<const char*>(saved.data()),saved.size());
        if(!bytes)throw std::runtime_error("Save write failed");
        manifest<<label<<'\t'<<map<<'\t'<<label<<".sav\t120\t"<<profile<<'\n';
        std::cout<<"PASS genuine102 "<<label<<" schema15 frame120 bytes="<<saved.size()<<'\n';
    }
    if(!manifest)throw std::runtime_error("Manifest write failed");close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
