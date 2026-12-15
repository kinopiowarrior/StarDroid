// Compile against unchanged build95, never against the candidate serializer.
#include STARDROID_BASELINE_RUNTIME
#include <fstream>
#include <iostream>

int main(int argc,char** argv){try{
    if(argc!=4)return 2;
    const std::string data=argv[1];
    open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");open_archive(2,data+"/patch_rt.mpq");
    open_archive(3,argv[2]);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,0,0,0,0,0,0,0};
    auto chk=read_asset(3,"staredit/scenario.chk");
    for(size_t at=0;at+8<=chk.size();){uint32_t n=native_replay::u32(chk.data()+at+4);if(n>chk.size()-at-8)break;
        if(n>=8&&!memcmp(chk.data()+at,"OWNR",4))for(int p=1;p<8;++p)if(chk[at+8+p]==1||chk[at+8+p]==5)controllers[p]=2;
        at+=8+n;
    }
    configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true);
    for(int i=0;i<120;++i)native_step();
    // Deliberate legacy flat target: build95 cannot encode its category.
    g_campaign->towns[0].defence[37]=4;
    auto bytes=save_game();if(bytes.size()<16||bytes[8]!=8)throw std::runtime_error("Baseline did not export schema8");
    std::ofstream save(argv[3],std::ios::binary);save.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
    if(!save)throw std::runtime_error("Cannot write independent schema8 fixture");
    std::ofstream next(std::string(argv[3])+".continuation");
    for(int i=0;i<241;++i){const auto& e=g_ui->st.eud95;
        next<<g_ui->st.current_frame<<' '<<bwgame::sim_checksum(g_ui->st)<<' '
            <<g_ui->st.current_minerals[0]<<' '<<g_ui->st.current_gas[0]<<' '<<g_campaign->countdown_ms<<' '
            <<e.cp<<' '<<e.memory_hash<<' '<<e.reads<<' '<<e.writes<<' '<<e.executed<<' '<<e.payload_executed<<'\n';
        if(i<240)native_step();
    }
    if(!next)throw std::runtime_error("Cannot write schema8 continuation proof");
    close_game();std::cout<<"PASS independent unchanged95 schema8 save and240-frame continuation\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
