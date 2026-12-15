// Load a schema 66 game, then check the migrated snapshot and its continuation.
#include "../native/runtime.cpp"
#include "compare253/checkpoint.h"
#include <fstream>
#include <iostream>
#include <vector>
static uint64_t legacy_hash256(){bool old=net_active;net_active=true;auto h=net_hash();net_active=old;return h;}
int main(int argc,char** argv)try {
    if(argc!=4)throw std::runtime_error("legacy DATA MISSION UNCOMPRESSED_SAVE");
    std::string data=argv[1];
    const int code=std::stoi(argv[2]);
    std::ifstream in(argv[3],std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
    if(bytes.size()<16 || bytes[8]!=66)throw std::runtime_error("expected schema 66");
    open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");
    open_archive(2,data+"/patch_rt.mpq");open_archive(3,data+(code>=300?"/BroodWar.mpq":"/StarCraft.mpq"));
    openbw_init_campaign(640,480,code);openbw_set_external_cursor(1);
    auto& g=*g_campaign;g.set_volume(0);
    restore_game(bytes);
    auto current=stable_save253();
    if(current[8]!=67)throw std::runtime_error("upgrade failed");
    restore_game(current);
    if(save_game()!=current)throw std::runtime_error("round trip mismatch");
    const int start=g.ai_clock;
    std::vector<uint64_t> trace;
    for(int i=0;i<160&&!g_ui->outcome;++i) {
        native_step();trace.push_back(legacy_hash256());
    }
    restore_game(current);
    for(auto h:trace) {
        native_step();
        if(legacy_hash256()!=h || !g.ai_error.empty())throw std::runtime_error("continuation mismatch");
    }
    if(trace.empty())throw std::runtime_error("empty continuation");
    std::cout<<"MIGRATE "<<code<<" "<<start<<" "<<trace.size()<<"\n";
    close_game();return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
