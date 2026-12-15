#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN

static void open_owner99(const std::string& map,bool eud,unsigned profile=1,bool network=false,int viewer=0){
    close_game();open_archive(3,map);
    int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
    configured_init(640,480,viewer,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,profile,24);
    check96(g_campaign&&g_ui->game_st.eud_enabled95==eud,"Owner fixture has wrong EUD detection");
    check96(!g_ui->player_slot_active(4)&&!g_ui->player_slot_active(5),"P5/P6 fixture slots are active");
}
static void advance_owner99(){if(net_active&&!native_replay::is_active())tick96();else native_step();}
static void action_owner99(int type,int group,int unit,int destination=0,int owner=0){
    trigger::action a{};a.type=type;a.location=1;a.group_n=group;a.extra_n=unit;a.group2_n=destination;a.num_n=1;
    state_functions::execute_trigger_struct ets{};running_trigger rt{};
    check96(g_ui->execute_trigger_action(ets,owner,rt,rt.actions[0],a),"Direct owner action unexpectedly waited");
}
static bool condition_owner99(int type,int group,int unit,int quantity,int owner=0){
    trigger::condition c{};c.type=type;c.location=1;c.group=group;c.unit_id=unit;c.count_n=quantity;c.num_n=10;
    return g_ui->test_trigger_condition(c,owner);
}
static void direct_owner99(const std::string& map){
    for(int state=0;state<3;++state){
        open_owner99(map,false,1,true);auto& c=*g_campaign;
        if(state){c.st.players[4].controller=state==1?player_t::controller_occupied:player_t::controller_computer_game;c.st.players[4].victory_state=2;}
        check96(!c.player_slot_active(4),"Defeated fixture slot became active");
        action_owner99(11,4,58,1);
        check96(count89(UnitTypes::Terran_Valkyrie,4)==1,"Explicit CreateWithProperties skipped closed/defeated P5");
        for(int type:{2,3}){
            check96(condition_owner99(type,4,58,1),"Explicit Command/Bring ignored closed/defeated owner");
            check96(condition_owner99(type,13,58,1,4),"CurrentPlayer Command/Bring ignored closed/defeated owner");
            for(int group:{12,14,15,16,17,18,19,20,21,26})
                check96(condition_owner99(type,group,58,0),"Group condition included inactive P5");
        }
        action_owner99(48,4,58,10);
        check96(count89(UnitTypes::Terran_Valkyrie,4)==0&&count89(UnitTypes::Terran_Valkyrie,10)==1,"Give skipped explicit closed-source P5 or P11 destination");
        action_owner99(48,10,58,4);
        check96(count89(UnitTypes::Terran_Valkyrie,4)==1,"Give rejected closed/defeated destination");
        action_owner99(48,13,58,10,4);
        check96(count89(UnitTypes::Terran_Valkyrie,10)==1,"Give CurrentPlayer skipped closed/defeated source");
        action_owner99(44,13,8,0,4);
        check96(count89(UnitTypes::Terran_Wraith,4)==1,"Create CurrentPlayer skipped closed/defeated owner");
        action_owner99(44,17,84);
        check96(count89(UnitTypes::Protoss_Observer,0)==1&&count89(UnitTypes::Protoss_Observer,1)==1,"AllPlayers Create omitted active participants");
        check96(count89(UnitTypes::Protoss_Observer,4)==0,"AllPlayers Create expanded inactive P5");
        for(int owner=8;owner<12;++owner){
            action_owner99(44,owner,84);action_owner99(44,13,84,0,owner);
            check96(count89(UnitTypes::Protoss_Observer,owner)==0,"Create expanded beyond retail eight-player gate");
            action_owner99(44,0,8);action_owner99(48,0,8,owner);
            check96(count89(UnitTypes::Terran_Wraith,owner)==1,"Give lost neutral P9-P12 ownership");
            check96(condition_owner99(2,owner,8,1)&&condition_owner99(3,13,8,1,owner),"Direct neutral/CurrentPlayer condition differed");
        }
        check96(condition_owner99(2,17,8,4),"AllPlayers did not include neutral P9-P12 while omitting inactive P5");
        for(int selector:{-1,12,22,23,24,25,27,255,2147483647}){
            check96(range_size(c.trigger_players(0,selector))==0,"Invalid/no-player selector expanded units");
            action_owner99(44,selector,70);
        }
        for(int owner:{-1,12,255,2147483647})
            check96(range_size(c.trigger_players(owner,13))==0,"CurrentPlayer expanded an invalid native owner");
        check96(c.trigger_command_count(0,17,70,true)==0,"Invalid Create selector created a Scout");
    }
    std::cout<<"PASS direct closed/defeated Create, Give, CurrentPlayer, Command/Bring, active groups and P9-P12 contract\n";
}
static void recorded_owner99(const std::string& map,unsigned profile,bool network){
    open_owner99(map,true,profile,network);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,atSave;
    auto* marine=find89(UnitTypes::Terran_Marine,0);check96(marine,"Missing movement unit");const auto start=marine->position;
    bool triggerEffects=false;
    for(int frame=0;frame<240;++frame){
        if(frame==8){marine=find89(UnitTypes::Terran_Marine,0);uint32_t id=g_ui->get_unit_id(marine).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,xy(768,512),0,false);}
        advance_owner99();hashes.push_back(sync89());
        if(!triggerEffects&&g_campaign->deaths[0][126]){
            triggerEffects=true;check96(g_campaign->deaths[0][125]==1,"Direct Command/Bring trigger never fired");
            auto* valk=find89(UnitTypes::Terran_Valkyrie,10);check96(valk&&valk->index==size_t(network?1698:1699),"Closed-player creation did not allocate expected authored CUnit slot");
            check96(valk->move_target.pos==xy(64,64),"Authored live CUnit move-target write did not execute");
            check96(count89(UnitTypes::Terran_Wraith,10)==1,"Authored CurrentPlayer Create/Give failed");
            check96(count89(UnitTypes::Protoss_Observer,0)==1&&count89(UnitTypes::Protoss_Observer,1)==int(network)&&count89(UnitTypes::Protoss_Observer,4)==0,"Authored AllPlayers expansion changed");
        }
        if(frame==39){saved=network?net_save():save_game();atSave=world_bytes89();}
    }
    check96(triggerEffects,"Original explicit-owner trigger chain failed");
    check96(find89(UnitTypes::Terran_Marine,0)->position!=start,"Recorded scenario did not perform ordinary movement");
    const auto final=world_bytes89(),replay=native_replay::save();if(network)net_restore(saved);else restore_game(saved);compare_world89(atSave,"Owner saved state differed");
    while(g_ui->st.current_frame<240){advance_owner99();check96(sync89()==hashes[g_ui->st.current_frame-1],"Owner continuation frame differed");}compare_world89(final,"Owner saved continuation differed");
    const int views=network?2:1;
    for(int viewer=0;viewer<views;++viewer){
        open_owner99(map,true,profile,network,viewer);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);
        for(int frame=0;frame<240;++frame){advance_owner99();check96(sync89()==hashes[frame],"Explicit-owner exact replay/viewpoint diverged");}
    }
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-owners99 CORE FIXTURES");core89(argv[1]);const std::string folder=argv[2];
    direct_owner99(folder+"/owners99-ordinary.scx");
    for(unsigned profile:{1u,2u})for(bool network:{false,true})recorded_owner99(folder+(network?"/owners99-eud-network.scx":"/owners99-eud-solo.scx"),profile,network);
    close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"closedAndDefeatedPlayers\":true,\"explicitCreateGive\":true,\"currentPlayer\":true,\"commandBring\":true,\"groupFilteringPreserved\":true,\"neutralOwnersPreserved\":true,\"authoredCUnitEdit\":true,\"saveContinuation\":true,\"replayFrames\":1440,\"sessionModes\":4}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL after "<<checks96<<" checks: "<<e.what()<<'\n';return 1;}}
