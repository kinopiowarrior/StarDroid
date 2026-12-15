// Compile ONLY against the unmodified delivered157 runtime/native headers.
#include "runtime.cpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <filesystem>
using namespace bwgame;
#define AI158_LEGACY_WRITER
#include "native_ai_migration158.h"
static void write157(const std::string& directory,const std::string& label) {
    auto bytes=save_game();uint64_t schema=0;
    for(unsigned i=0;i<8;++i)schema|=uint64_t(bytes.at(8+i))<<(8*i);
    // Build157 was a presentation release and retained simulation protocol151.
    if(schema!=22||native_replay::ENGINE!=151)throw std::runtime_error("Writer is not delivered157/protocol151/schema22");
    std::ofstream out(directory+"/"+label+".sav",std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
    std::ofstream witness(directory+"/"+label+".txt");witness<<migration_state158();
    if(!out||!witness)throw std::runtime_error("Cannot write genuine157 fixture");
    std::cout<<"WROTE build157 protocol151 schema22 "<<label<<" bytes="<<bytes.size()<<'\n';
}
int main(int argc,char** argv) {try {
    if(argc!=3)throw std::runtime_error("CORE_DIR OUTPUT_DIR required");
    std::cout.setf(std::ios::unitbuf);const std::string core=argv[1],out=argv[2];
    std::filesystem::create_directories(out);
    open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
    migration_init158();for(int i=0;i<240;++i)native_step();g_ui->paused=true;
    write157(out,"original157");
    unit_t* marine=nullptr;auto* type=g_ui->get_unit_type(UnitTypes::Terran_Marine);
    for(int y=96;y<int(g_ui->game_st.map_height)-96&&!marine;y+=64)
        for(int x=96;x<int(g_ui->game_st.map_width)-96&&!marine;x+=64) {
            xy p{x,y};if(!g_ui->unit_type_can_fit_at(type,p))continue;
            bool free=true;for(auto* u:g_ui->find_units(g_ui->square_at(p,80)))if(!g_ui->unit_dying(u))free=false;
            if(free)marine=g_ui->create_initial_unit(type,p,1);
        }
    if(!marine)throw std::runtime_error("Cannot create legacy wave fixture");
    auto& town=g_campaign->towns[1];town.center=marine->position;town.wave.fill(0);town.wave[0]=1;
    if(!g_campaign->ai_attack112(1)||g_campaign->region_policy112s[1].attack_phase!=1)
        throw std::runtime_error("Legacy active-wave fixture failed");
    write157(out,"active-wave157");close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
