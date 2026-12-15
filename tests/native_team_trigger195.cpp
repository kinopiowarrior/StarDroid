// A replay is a local session even if the recorded game used shared teams.
#include <fstream>
#include <iterator>

#define main presentation195_main
#include "native_replay_presentation195.cpp"
#undef main

int main(int argc,char** argv) {
    try {
        require(argc==3,"Expected a Classic data directory and the generated ums89-settings-human-only.scx map");
        const std::string core=argv[1];
        open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");
        open_archive(2,core+"/patch_rt.mpq");open_archive(3,argv[2]);
        int races[8]={1,2}, controllers[8]={1,1};
        configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true);
        for(int i=0;i<128;++i) {if(i%4==0)net_apply_all({});net_step();}
        require(g_campaign->deaths[0][227]==10 && g_campaign->deaths[1][227]==10,
            "Live allied UMS lost a player's force trigger");
        auto owned=native_replay::save();
        native_replay::open(owned.data(),owned.size());
        require(native_replay::playing.rules.engine==native_replay::ENGINE,"Incorrect recorded engine");
        require(g_ui->st.updated_opponents196,"Current recording selected legacy opponent rules");
        for(int i=0;i<128;++i) native_replay::advance();
        require(g_campaign->deaths[0][227]==10 && g_campaign->deaths[1][227]==10,
            "StarDroid replay lost a player's force trigger");
        auto src=native_replay::parse(owned.data(),owned.size());
        require(src.use_map_settings,"Fixture needs a UMS header");
        require(src.header[171]==1 && src.header[207]==1,"Expected two human players in force 1");
        for (int shared:{0,1,2,3,4}) {
            src.header[145]=uint8_t(shared);
            auto bytes=classic(src);
            native_replay::open(bytes.data(),bytes.size());
            require(g_campaign && g_campaign->use_map_settings && !native_replay::playing.rules.present,
                "Expected a footerless external UMS replay");
            auto& st=g_ui->st;
            require(st.updated_opponents196,"Classic replay selected legacy opponent rules");
            require(st.players[0].initially_active && st.players[1].initially_active,
                "Replay incorrectly applied the live shared-army leader roster");
            for(int i=0;i<128;++i) native_replay::advance();
            require(g_campaign->deaths[0][227]==10,"The leader missed its force trigger");
            require(g_campaign->deaths[1][227]==10,"Wrong number of force trigger executions");
            std::cout<<"PASS footerless UMS sharedTeams="<<shared<<" counters "<<g_campaign->deaths[0][227]
                     <<","<<g_campaign->deaths[1][227]<<'\n';
        }
        // This recording was written by the original build 195 runtime using
        // the two-human fixture from create_ums_fixtures89.py.
        std::ifstream input("tests/fixtures/ums-same-force-build195.rep",std::ios::binary);
        require(input.is_open(),"Cannot open the build 195 replay fixture");
        std::vector<uint8_t> stored{std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
        native_replay::open(stored.data(),stored.size());
        require(native_replay::playing.rules.engine==195,"Expected the original build 195 footer");
        require(!g_ui->st.updated_opponents196,"Old recording lost its original Opponents rules");
        for(int i=0;i<128;++i) native_replay::advance();
        require(g_campaign->deaths[0][227]==10 && g_campaign->deaths[1][227]==10,
            "Build 195 recording changed its force triggers");
        std::cout<<"PASS build 195 recording keeps both trigger owners, counters 10,10\n";
        close_game();
    } catch(const std::exception& ex) {
        std::cerr<<ex.what()<<'\n';return 1;
    }
}
