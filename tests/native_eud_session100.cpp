#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN

static void open_session100(const std::string& map,unsigned profile,bool network,unsigned humans=3,int viewer=0){
    close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={};
    for(unsigned p=0;p<(network?humans:1);++p)controllers[p]=1;
    configured_init(640,480,viewer,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,profile,24);
    check96(g_campaign&&g_ui->game_st.eud_enabled95,"Session fixture is not EUD");
}
static uint32_t word_session100(int owner){
    const int previous=g_ui->st.eud95.owner;g_ui->st.eud95.owner=owner;uint32_t result=0;
    check96(g_campaign->eud100_readonly_session100(0x57f1e0u,result),"Packed session word unavailable");
    g_ui->st.eud95.owner=previous;return result;
}
static void advance_session100(bool leave=false){
    if(!net_active||native_replay::is_active()){native_step();return;}
    if(g_ui->st.current_frame%4==0){
        collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;
        batch[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();
        if(leave){bwgame::a_vector<uint8_t> bytes;bwgame::bw_cmd cmd(bytes);cmd.player_leave(1);batch[2].assign(bytes.begin(),bytes.end());}
        net_apply_all(batch);
    }
    net_step();
}
static void direct_session100(const std::string& map){
    for(unsigned profile:{1u,2u})for(bool network:{false,true})for(unsigned humans:{1u,3u,8u}){
        if(!network&&humans!=1)continue;
        open_session100(map,profile,network,humans);auto& c=*g_campaign;c.eud95_initialize();
        for(unsigned p=0;p<8;++p){
            const auto original=c.rep.players[p].race;
            for(unsigned race=0;race<3;++race){
                c.rep.players[p].race=race_t(race);
                const uint32_t expected=(humans<<8)|(race<<16)|(network?0u:0x1000000u);
                check96(word_session100(p)==expected,"Session byte packing or owner-local console race differs");
                const auto current=c.st.players[p].race;c.st.players[p].race=race_t((race+1)%3);
                check96(word_session100(p)==expected,"Current race mutation changed initial console");c.st.players[p].race=current;
                const int viewer=c.my_player;c.my_player=(int(p)+3)%8;c.scenario_view_player=int(p);
                check96(word_session100(p)==expected,"UI viewpoint changed owner-local session");c.my_player=viewer;c.scenario_view_player=-1;
            }
            c.rep.players[p].race=original;
        }
        c.st.eud95.owner=0;const uint32_t original=c.eud95_read(0x57f1e0u);
        for(uint32_t mask:{1u,0xffu,0xff00u,0xff0000u,0xff000000u,0xffffffffu}){
            c.eud95_write(0x57f1e0u,~original,mask);
            check96(c.eud95_read(0x57f1e0u)==((original&~mask)|(~original&mask)),"Packed session mask shadow differs");
            check96(word_session100(0)==original,"Read shadow changed canonical session metadata");
            c.eud95_write(0x57f1e0u,original);check96(c.eud95_read_shadow.empty(),"Session read shadow did not restore");
        }
        for(unsigned bit=0;bit<32;++bit){
            c.eud95_write(0x57f1e0u,original-(1u<<bit));
            check96(c.eud95_read(0x57f1e0u)==original-(1u<<bit),"Session subtractive reader differs");
            c.eud95_write(0x57f1e0u,original);check96(c.eud95_read_shadow.empty(),"Session subtractive reader did not restore");
        }
        uint32_t ignored=123;for(uint32_t address:{0x57f1dcu,0x57f1e1u,0x57f1e4u,0x57f1e8u})
            check96(!c.eud100_readonly_session100(address,ignored)&&ignored==123,"Packed session helper escaped its word");
        if(network&&humans>1){
            const auto original_controller=c.st.players[1].controller;
            for(int controller:{player_t::controller_user_left,player_t::controller_computer_game,player_t::controller_neutral,player_t::controller_closed}){
                c.st.players[1].controller=controller;
                check96(((word_session100(0)>>8)&255)==humans-1,"Nonparticipating or departed controller counted as human");
            }
            c.st.players[1].controller=original_controller;
            const auto initial_controller=c.rep.players[1].controller;c.rep.players[1].controller=player_t::controller_computer_game;
            check96(((word_session100(0)>>8)&255)==humans-1,"Original computer became a network participant");c.rep.players[1].controller=initial_controller;
        }
        auto saved=network?net_save():save_game();const auto world=world_bytes89();
        c.rep.players[0].race=race_t(2);c.network_scenario=!network;c.use_map_settings=false;
        reject96([&]{if(network)net_restore(saved);else restore_game(saved);},"Save admitted a different scenario/network mode");
        c.network_scenario=network;c.use_map_settings=true;
        if(network)net_restore(saved);else restore_game(saved);
        check96(word_session100(0)==original,"Saved session metadata did not rewind");compare_world89(world,"Session save changed canonical world");
    }
    open_session100(map,1,true,3);auto& c=*g_campaign;c.eud95_initialize();c.st.eud95.owner=7;const uint32_t original=c.eud95_read(0x57f1e0u);
    c.eud95_write(0x57f1e0u,original^1u);
    reject96([&]{state_functions::execute_trigger_struct ets{};c.scenario_eud_triggers95(7,ets);},"Persistent packed-session write survived trigger boundary");
    c.eud95_write(0x57f1e0u,original);check96(c.eud95_read_shadow.empty(),"Repairing packed-session shadow failed");
}
static void recorded_session100(const std::string& map,unsigned profile,bool network){
    open_session100(map,profile,network);std::vector<uint64_t> hashes;std::vector<std::array<uint32_t,3>> words;
    std::vector<uint8_t> saved,at_save;const int humans=network?3:1;
    for(int frame=0;frame<360;++frame){
        if(frame==8){auto* marine=find89(UnitTypes::Terran_Marine,0);check96(marine,"No ordinary movement unit");uint32_t id=g_ui->get_unit_id(marine).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,xy(768,512),0,false);}
        advance_session100(network&&frame==120);std::array<uint32_t,3> view{};for(int owner=0;owner<3;++owner)view[owner]=word_session100(owner);
        words.push_back(view);hashes.push_back(sync89());
        check96(((view[0]>>8)&255u)==unsigned(network&&frame>=120?2:humans),"Live participant count missed recorded departure");
        if(frame==79){saved=network?net_save():save_game();at_save=world_bytes89();}
    }
    for(int owner=0;owner<(network?2:1);++owner){
        check96(g_campaign->deaths[owner][125]>1,"Authored owner-race/subtractive-read trigger failed");
        check96(g_campaign->deaths[owner][126]==(network?2:1),"Authored participant-count condition failed");
        check96(g_campaign->deaths[owner][127]==(network?1:2),"Authored singleplayer condition failed");
    }
    const auto final=world_bytes89(),replay=native_replay::save();if(network)net_restore(saved);else restore_game(saved);compare_world89(at_save,"Session saved state differs");
    while(g_ui->st.current_frame<360){const int frame=g_ui->st.current_frame;advance_session100(network&&frame==120);check96(sync89()==hashes[frame],"Session saved continuation differs");}compare_world89(final,"Session saved final world differs");
    for(int viewer:{-1,0,1}){
        if(!network&&viewer==1)continue;
        open_session100(map,profile,network);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);
        for(int frame=0;frame<360;++frame){
            advance_session100();for(int owner=0;owner<3;++owner)check96(word_session100(owner)==words[frame][owner],"Session replay data differs by viewpoint");
            check96(sync89()==hashes[frame],"Session replay synchronization differs");
        }
    }
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-session100 CORE FIXTURES");core89(argv[1]);const std::string map=std::string(argv[2])+"/session100-eud.scx";
    direct_session100(map);for(unsigned profile:{1u,2u})for(bool network:{false,true})recorded_session100(map,profile,network);
    close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"packedSessionBytes\":4,\"triggerOwnerConsole\":true,\"initialRacePreserved\":true,\"participantDeparture\":true,\"maskedAndSubtractiveReads\":true,\"saveContinuationFrames\":1120,\"replayFrames\":3600,\"sessionModes\":4}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL after "<<checks96<<" checks: "<<e.what()<<'\n';return 1;}}
