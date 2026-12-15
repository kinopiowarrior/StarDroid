#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN

static void open_chat101(const std::string& map,unsigned profile,bool network,bool expect_eud=true){
    close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,0,0,0,0,0,0,0};
    if(network)controllers[1]=controllers[2]=1;
    configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,profile,24);
    check96(g_campaign&&g_ui->game_st.eud_enabled95==expect_eud,"Chat fixture EUD admission differs");
}
static uint32_t word_chat101(int owner){
    uint32_t result=0;check96(g_campaign->eud101_readonly_chat101(0x68c144u,result,owner),"Chat state view unavailable");return result;
}
static void apply_chat101(int owner,const bwgame::a_vector<uint8_t>& input){
    net_validate(input.data(),input.size());g_ui->apply_commands(owner,input.data(),input.size());
}
static void direct_chat101(const std::string& map){
    for(unsigned profile:{1u,2u})for(bool network:{false,true}){
        open_chat101(map,profile,network);auto& c=*g_campaign;c.eud95_initialize();const unsigned mode=network?2:1;
        const bool old_transport=net_active;net_active=!old_transport;command(42,1,0,0,0);net_active=old_transport;check96(word_chat101(0)==0,"Editor changed before ordered command consumption");
        auto pending=std::move(c.outgoing);c.outgoing.clear();apply_chat101(0,pending);check96(word_chat101(0)==mode,"Bridge mode did not use recorded scenario");
        const auto hash_open=sync89();c.st.eud_chat_mode101[0]=0;check96(sync89()!=hash_open,"Chat mode missing from sync hash");c.st.eud_chat_mode101[0]=mode;
        for(int viewer:{-1,0,1,7}){c.my_player=viewer;c.scenario_view_player=viewer;check96(word_chat101(0)==mode&&word_chat101(1)==0,"Viewer changed owner-local editor state");}c.my_player=0;c.scenario_view_player=-1;
        for(uint32_t mask:{1u,0xffu,0xff00u,0xff0000u,0xff000000u,0xffffffffu}){
            c.st.eud95.owner=0;c.eud95_write(0x68c144u,~mode,mask);check96(c.eud95_read(0x68c144u)==((mode&~mask)|(~mode&mask)),"Chat shadow mask differs");
            check96(c.st.eud_chat_mode101[0]==mode,"Chat read shadow wrote editor input");c.eud95_write(0x68c144u,mode);check96(c.eud95_read_shadow.empty(),"Chat shadow did not restore");
        }
        for(unsigned bit=0;bit<32;++bit){c.eud95_write(0x68c144u,mode-(1u<<bit));c.eud95_write(0x68c144u,mode);check96(c.eud95_read_shadow.empty(),"Chat subtractive reader did not restore");}
        uint32_t untouched=77;for(uint32_t address:{0x68c140u,0x68c145u,0x68c148u})check96(!c.eud101_readonly_chat101(address,untouched,0)&&untouched==77,"Chat view escaped its word");
        bwgame::a_vector<uint8_t> input;bwgame::bw_cmd cmd(input);cmd.eud_chat_mode101(mode);cmd.eud_clear95();apply_chat101(0,input);check96(word_chat101(0)==0,"Queued open then reset did not close");
        input.clear();cmd.eud_clear95();cmd.eud_chat_mode101(mode);apply_chat101(0,input);check96(word_chat101(0)==mode,"Queued reset then open did not preserve order");
        input.clear();cmd.eud_chat96(reinterpret_cast<const uint8_t*>("test"),4);apply_chat101(0,input);check96(word_chat101(0)==0,"Submitted chat did not close editor");
        input.clear();cmd.eud_chat_mode101(mode);apply_chat101(7,input);check96(word_chat101(7)==0,"Inactive player editor reopened");
        input.clear();cmd.eud_chat_mode101(3);reject96([&]{net_validate(input.data(),input.size());},"Unsupported recipient mode admitted");
        const uint8_t invalid[]={212,255};reject96([&]{c.read_action(0,invalid,sizeof invalid);},"Engine admitted invalid editor mode");
        const uint8_t wrong_scenario[]={212,uint8_t(mode==1?2:1)};reject96([&]{c.read_action(0,wrong_scenario,sizeof wrong_scenario);},"Engine admitted the other scenario editor mode");
        input.clear();cmd.eud_chat_mode101(mode==1?2:1);reject96([&]{net_validate(input.data(),input.size());},"Network validator admitted scenario mismatch");
        c.st.eud_chat_mode101[0]=mode;auto saved=network?net_save():save_game();const auto world=world_bytes89();c.st.eud_chat_mode101[0]=0;if(network)net_restore(saved);else restore_game(saved);check96(word_chat101(0)==mode,"Save lost open editor");compare_world89(world,"Chat save changed canonical world");
        saved=network?net_save():save_game(); // Restore intentionally disables fresh replay recording.
        c.st.eud_chat_mode101[0]=0;auto closed_save=network?net_save():save_game();c.st.eud_chat_mode101[0]=mode;
        size_t mode_offset=saved.size();unsigned differences=0;check96(closed_save.size()==saved.size(),"Chat changed save size");
        for(size_t i=0;i+8<saved.size();++i)if(saved[i]!=closed_save[i]){mode_offset=i;++differences;}
        check96(differences==1&&saved[mode_offset]==mode,"Cannot locate exact saved chat byte");
        for(auto change:std::array<std::pair<size_t,uint8_t>,4>{{{mode_offset,3},{mode_offset,255},{mode_offset,uint8_t(mode==1?2:1)},{mode_offset+7*8,uint8_t(mode)}}}){
            auto bad=saved;bad[change.first]=change.second;const auto checksum=native_save::hash_bytes(bad.data(),bad.size()-8);
            for(unsigned k=0;k<8;++k)bad[bad.size()-8+k]=uint8_t(checksum>>(k*8));
            reject96([&]{if(network)net_restore(bad);else restore_game(bad);},"Malformed saved chat mode/owner admitted");compare_world89(world,"Rejected chat save changed live world");
        }
        c.st.eud95.owner=7;const auto old_head=c.st.eud95.heads[7];c.st.eud95.heads[7]=0;c.eud95_write(0x68c144u,1);reject96([&]{state_functions::execute_trigger_struct ets{};c.scenario_eud_triggers95(7,ets);},"Persistent chat-state write survived pass boundary");c.eud95_write(0x68c144u,0);c.st.eud95.heads[7]=old_head;c.st.eud95.owner=0;
        c.st.eud_chat_mode101[0]=mode;c.remove_player(0);check96(word_chat101(0)==0,"Direct removal did not close editor");c.st.players[0].controller=player_t::controller_occupied;
        for(bool dropped:{false,true}){
            c.st.players[0].victory_state=2;c.st.eud_chat_mode101[0]=mode;
            if(dropped)c.player_dropped(0);else c.player_left(0);
            check96(word_chat101(0)==0,"Post-outcome leave/drop did not close editor");
            input.clear();cmd.eud_chat_mode101(mode);apply_chat101(0,input);check96(word_chat101(0)==0,"Queued input reopened settled player");
            c.st.eud_chat_mode101[0]=mode;input.clear();cmd.eud_clear95();apply_chat101(0,input);check96(word_chat101(0)==0,"Post-outcome input reset failed");
            c.st.eud_chat_mode101[0]=mode;input.clear();cmd.eud_chat_mode101(0);apply_chat101(0,input);check96(word_chat101(0)==0,"Post-outcome explicit close failed");
        }
    }
}
static void timeline_chat101(int frame,bool network){
    if(frame==0){g_ui->cmds.eud_key95(0x2d,true);g_ui->cmds.eud_key95(0x2e,true);}
    if(frame==32||frame==128||frame==192)command(42,1,0,0,0);
    if(frame==64)command(42,0,0,0,0); // cancel/X/Back/Escape close event
    if(frame==96){command(42,1,0,0,0);command(40,0,0,0,0);} // queued open then focus reset
    if(frame==100){g_ui->cmds.eud_key95(0x2d,true);g_ui->cmds.eud_key95(0x2e,true);}
    if(frame==160)g_ui->cmds.eud_chat96(reinterpret_cast<const uint8_t*>("sent"),4);
    if(frame==208)command(40,0,0,0,0); // pause/menu/input reset
    if(frame==212){g_ui->cmds.eud_key95(0x2d,true);g_ui->cmds.eud_key95(0x2e,true);}
}
static void advance_chat101(bool record){
    const int frame=g_ui->st.current_frame;
    if(!record||!net_active){native_step();return;}
    if(frame%4==0){
        collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;batch[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();
        bwgame::a_vector<uint8_t> input;bwgame::bw_cmd cmd(input);
        if(frame==0){cmd.eud_key95(0x2d,true);cmd.eud_key95(0x2e,true);}
        if(frame==32)cmd.eud_chat_mode101(2);if(frame==128)cmd.eud_chat_mode101(0);
        batch[1].assign(input.begin(),input.end());input.clear();
        if(frame==192)cmd.eud_chat_mode101(2);if(frame==224)cmd.player_leave(1);batch[2].assign(input.begin(),input.end());
        net_apply_all(batch);
    }
    net_step();
}
static void recorded_chat101(const std::string& map,unsigned profile,bool network){
    open_chat101(map,profile,network);std::vector<uint64_t> hashes;std::vector<std::array<uint32_t,3>> words;std::vector<uint8_t> saved,at_save;
    std::array<int,2> before{};unsigned open_frames=0,closed_pulses=0;
    for(int frame=0;frame<360;++frame){
        before={g_campaign->deaths[0][125],g_campaign->deaths[0][126]};timeline_chat101(frame,network);advance_chat101(true);
        const unsigned expected=((frame>=32&&frame<64)||(frame>=128&&frame<160)||(frame>=192&&frame<208))?(network?2:1):0;
        check96(word_chat101(0)==expected,"Recorded editor lifecycle differs");
        if(expected){++open_frames;check96(g_campaign->deaths[0][125]==before[0]&&g_campaign->deaths[0][126]==before[1],"Authored hotkeys fired while editor open");}
        else if(g_campaign->deaths[0][125]>before[0])++closed_pulses;
        std::array<uint32_t,3> word{};for(int p=0;p<3;++p)word[p]=word_chat101(p);words.push_back(word);hashes.push_back(sync89());
        if(network){check96(word[1]==unsigned(frame>=32&&frame<128?2:0),"Remote owner's chat state leaked across players");check96(word[2]==unsigned(frame>=192&&frame<224?2:0),"Remote departure did not close chat state");}
        if(frame==143){saved=network?net_save():save_game();at_save=world_bytes89();}
    }
    check96(open_frames==80&&closed_pulses>2,"Authored open/closed gate coverage missing");
    check96(g_ui->st.current_minerals[0]>=g_campaign->deaths[0][125]*7&&g_ui->st.current_gas[0]>=g_campaign->deaths[0][126]*9,"Fixture resource effects missing");
    const auto final=world_bytes89(),replay=native_replay::save();if(network)net_restore(saved);else restore_game(saved);compare_world89(at_save,"Chat saved state differs");
    while(g_ui->st.current_frame<360){int frame=g_ui->st.current_frame;timeline_chat101(frame,network);advance_chat101(true);check96(sync89()==hashes[frame],"Chat save continuation differs");}compare_world89(final,"Chat saved final world differs");
    for(int viewer:{-1,0,1}){
        if(!network&&viewer==1)continue;open_chat101(map,profile,network);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);
        for(int frame=0;frame<360;++frame){advance_chat101(false);for(int p=0;p<3;++p)check96(word_chat101(p)==words[frame][p],"Chat replay state differs by viewpoint");check96(sync89()==hashes[frame],"Chat replay synchronization differs");}
    }
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-chat101 CORE FIXTURES");core89(argv[1]);const std::string map=std::string(argv[2])+"/chat101-eud.scx";
    direct_chat101(map);for(unsigned profile:{1u,2u})for(bool network:{false,true})recorded_chat101(map,profile,network);
    open_chat101(std::string(argv[2])+"/chat101-ordinary.scx",1,false,false);command(42,1,0,0,0);check96(g_ui->outgoing.empty(),"Non-EUD editor command was queued");
    bwgame::a_vector<uint8_t> ordinary_input;bwgame::bw_cmd ordinary_cmd(ordinary_input);ordinary_cmd.eud_chat_mode101(1);apply_chat101(0,ordinary_input);check96(g_ui->st.eud_chat_mode101[0]==0,"Non-EUD action changed editor state");
    close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"chatModes\":3,\"ownerLocalInput\":true,\"openClosedHotkeys\":true,\"resetSubmitCancelDeparture\":true,\"maskedAndSubtractiveReads\":true,\"saveContinuationFrames\":864,\"replayFrames\":3600,\"sessionModes\":4}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL after "<<checks96<<" checks: "<<e.what()<<'\n';return 1;}}
