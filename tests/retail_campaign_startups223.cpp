// Exercise the original mission starts through the normal Android simulation.
// The caller supplies all game archives; this fixture contains no game data.
#include "../native/runtime.cpp"
#include <iostream>
#include <stdexcept>
#include <string>

static void play_start(const web_campaign_entry& mission, const char* original_cd,
                       const char* expansion_cd, int frames) {
    close_game();
    open_archive(3,mission.expansion ? expansion_cd : original_cd);
    openbw_init_campaign(640,480,mission.code);
    openbw_set_external_cursor(1);
    if(!g_campaign || g_campaign->presentation_mission!=mission.code)
        throw std::runtime_error("Wrong mission loaded");
    for(int elapsed=0;elapsed<frames;++elapsed) {
        native_step();
        if(!g_campaign->ai_error.empty())throw std::runtime_error(g_campaign->ai_error);
        if(g_ui->outcome)throw std::runtime_error("Unexpected mission outcome "+std::to_string(g_ui->outcome));
    }
    if(g_ui->st.current_frame!=frames)
        throw std::runtime_error("Mission stopped at frame "+std::to_string(g_ui->st.current_frame));
    // The AI clock can pause during a scripted introduction. The requested
    // checkpoint is the simulation's frame, independent of this counter.
    std::cout<<"CHECKPOINT\t"<<mission.code<<"\t"<<frames<<"\t"<<g_ui->st.current_frame
             <<"\t"<<g_campaign->ai_clock<<"\t"<<g_ui->outcome<<'\n';
}

int main(int argc,char** argv) {
    if(argc!=6) {
        std::cerr<<"Usage: retail_campaign_startups223 StarDat.mpq BrooDat.mpq patch_rt.mpq StarCraft.mpq BroodWar.mpq\n";
        return 2;
    }
    int code=0,frames=0,starts=0,extended=0;
    try {
        for(int i=0;i<3;++i)open_archive(i,argv[i+1]);
        for(const auto& mission:web_campaigns) {
            code=mission.code;
            frames=600;
            play_start(mission,argv[4],argv[5],frames);
            ++starts;
            // Start a fresh copy for each extended check so it is independently reproducible.
            if(code==8 || code==503) {
                frames=1600;
                play_start(mission,argv[4],argv[5],frames);
                ++extended;
            }
        }
        close_game();
        if(starts!=64 || extended!=2)throw std::runtime_error("Unexpected campaign catalog size");
        std::cout<<"PASS "<<starts<<" mission starts at 600 frames and "<<extended<<" at 1600 frames\n";
    } catch(const std::exception& e) {
        std::cerr<<"Mission "<<code<<", requested frame "<<frames<<": "<<e.what()<<'\n';
        return 1;
    }
}
