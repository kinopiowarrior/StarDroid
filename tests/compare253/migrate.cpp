// Save while the old campaign is stalled. Load those same worlds in the new engine.
#include "../native/runtime.cpp"
#ifndef COMBINED253
#include "checkpoint.h"
#endif
#include <iostream>
#include <fstream>
#include <filesystem>
using namespace bwgame;
namespace fs=std::filesystem;
static void require(bool ok,const char* text){if(!ok)throw std::runtime_error(text);}
int main(int argc,char** argv)try{
    require(argc==4,"migrate DATA DIRECTORY capture|load");
    std::string data=argv[1];fs::path dir=argv[2];
    bool capture=std::string(argv[3])=="capture";
    require(capture||std::string(argv[3])=="load","invalid mode");
    fs::create_directories(dir);
    open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");open_archive(2,data+"/patch_rt.mpq");
    struct mission { int code, tick; std::vector<std::pair<int,int>> stuck; };
    const mission cases[]={
        {9,65700,{{4,9372}}},{101,23700,{{5,15942}}},{110,14550,{{7,19416}}},
        {205,18950,{{4,25529}}},{401,16900,{{0,4982}}},{506,12200,{{5,17641}}},
        {508,14400,{{4,20608}}},{514,6600,{{1,14926}}},{524,12500,{{1,14964}}},
        {102,24500,{{1,16111}}},{109,24500,{{2,18239}}},{208,15000,{{0,27272},{3,26891}}},
        {306,12000,{{5,2575}}},{307,60000,{{5,3232}}},{509,12000,{{6,21734}}},
        {510,6000,{{0,22377},{1,23361},{6,24530}}}
    };
    for(const auto& m:cases) {
        const char* select=std::getenv("SD_CASE253");
        if(select && m.code!=std::atoi(select))continue;
        close_game();open_archive(3,data+(m.code>=300?"/BroodWar.mpq":"/StarCraft.mpq"));
        openbw_init_campaign(640,480,m.code);openbw_set_external_cursor(1);
        auto& g=*g_campaign;g.set_volume(0);
        auto path=dir/(std::to_string(m.code)+".bin");
        if(capture) {
            for(int i=0;g.ai_clock<m.tick && !g_ui->outcome && i<m.tick+5000;++i)native_step();
            auto bytes=save_game();std::ofstream out(path,std::ios::binary);
            out.write((const char*)bytes.data(),bytes.size());out.close();require(out.good(),"save failed");
        } else {
            std::ifstream in(path,std::ios::binary);
            require(in.good(),"snapshot missing");std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
            restore_game(bytes);
        }
        require(g.ai_clock==m.tick && !g_ui->outcome && g.ai_error.empty(),"wrong capture tick");
        auto waiting=[&](int owner,int pc){
            for(const auto& t:g.threads)if(!t.done&&t.owner==owner&&t.pc==pc&&g.scripts[t.file][pc]==14)return true;
            return false;
        };
        std::vector<int> delays(m.stuck.size(),-1);
        for(auto [owner,pc]:m.stuck)require(waiting(owner,pc),"expected blocked instruction");
        if(capture){std::cout<<"captured "<<m.code<<" "<<g.ai_clock<<std::endl;continue;}
        for(int i=1;i<=150&&!g_ui->outcome;++i) {
            native_step();require(g.ai_error.empty(),"interpreter error");
            size_t k=0;
            for(auto [owner,pc]:m.stuck) {
                if(delays[k]<0&&!waiting(owner,pc))delays[k]=i;
                ++k;
            }
        }
        size_t k=0;
        for(auto [owner,pc]:m.stuck) {
            std::cout<<m.code<<","<<m.tick<<","<<owner<<","<<pc<<","<<delays[k]<<std::endl;
            require(delays[k++]>0,"old attack still waiting");
        }
        auto snapshot=stable_save253();restore_game(snapshot);
        auto round=save_game();
        if(round!=snapshot) {
            for(size_t i=0;i<std::min(round.size(),snapshot.size());++i)if(round[i]!=snapshot[i]){
                std::cerr<<"differing byte "<<i<<" of "<<snapshot.size()<<"\n";break;
            }
            throw std::runtime_error("restored campaign changed in roundtrip");
        }
    }
    close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
