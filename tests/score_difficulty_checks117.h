// Included after native_ums_integration89.cpp by the test117 compatibility harness.
// Uses the real score bridge, configured launch, serialized save and native replay.
#ifndef STARDROID_SCORE_DIFFICULTY117_TEST_H
#define STARDROID_SCORE_DIFFICULTY117_TEST_H
static std::vector<std::vector<std::string>> score_rows117(const std::string& raw){
    std::istringstream lines(raw);std::string line;std::getline(lines,line);
    std::vector<std::vector<std::string>> result;
    while(std::getline(lines,line)){
        std::vector<std::string> fields;size_t start=0;
        for(size_t p=0;p<=line.size();p++)if(p==line.size()||line[p]=='\t'){fields.push_back(line.substr(start,p-start));start=p+1;}
        need89(fields.size()==21,"Score117 bridge must preserve20 columns and append difficulty");result.push_back(std::move(fields));
    }
    return result;
}
static void score_expect117(int difficulty){
    auto before=world_bytes89();auto hash=sync89();
    auto rows=score_rows117(g_ui->stats_text());need89(rows.size()==4,"Score117 starting roster lost participants");
    for(const auto& row:rows){int slot=std::stoi(row[16]);need89(slot>=0&&slot<4,"Score117 unexpected roster slot");
        need89(std::stoi(row[20])==(slot?difficulty:-1),"Score117 difficulty attached to wrong initial participant");
        need89(row[19].empty(),"Score117 melee leaked editor faction");
    }
    compare_world89(before,"Score117 stats query changed world");need89(sync89()==hash,"Score117 stats query changed synchronized state");
}
static void score_difficulty_checks117(const std::string& core,const std::string& fixtures,const std::string& output){
    (void)core; // Parent opened the caller-owned archives once using core89.
    const int firstCheck=checks89;
    for(int difficulty=0;difficulty<4;difficulty++)for(bool network:{false,true}){
        close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
        int races[]={1,0,1,2,1,1,1,1},controllers[]={1,2,2,2,0,0,0,0};
        configured_init(640,480,0,races,controllers,difficulty,true,false,network);
        need89(g_campaign&&g_campaign->melee_ai,"Score117 launch did not create skirmish policy");score_expect117(difficulty);
        if(!network){
            std::ofstream file(output+"/score-difficulty-"+std::to_string(difficulty)+".stats",std::ios::binary);
            file<<g_ui->stats_text();need89(file.good(),"Score117 cannot write native stats fixture");
            for(int f=0;f<24;f++)native_step();
            auto saved=save_game(),replay=native_replay::save();
            auto startingHuman=g_ui->st.players[0].controller,startingBot=g_ui->st.players[1].controller;
            g_ui->st.players[0].controller=player_t::controller_user_left;
            g_ui->st.players[1].controller=player_t::controller_open;
            score_expect117(difficulty);
            // Live defeat state must never replace the authoritative initial roster.
            g_ui->st.players[1].controller=player_t::controller_computer_defeated;score_expect117(difficulty);
            g_ui->st.players[0].controller=startingHuman;g_ui->st.players[1].controller=startingBot;
            int menuDifficulty=g_terran_ai_level;g_terran_ai_level=(difficulty+1)%4;
            restore_game(saved);score_expect117(difficulty);
            native_replay::open(replay.data(),replay.size());score_expect117(difficulty);
            need89(g_ui->rep.players[1].controller==player_t::controller_computer_game,"Score117 replay lost initial CPU roster");
            g_terran_ai_level=menuDifficulty;
        }
        // Spectator/local-view changes affect highlight, not whether a row is a CPU.
        auto local=g_ui->my_player;g_ui->my_player=1;score_expect117(difficulty);g_ui->my_player=local;
        need89(g_ui->play_ui::score_cpu_difficulty117(1)==-1,"Score117 plain replay guesses a CPU policy");
        for(int invalid:{-1,8})need89(g_ui->score_cpu_difficulty117(invalid)==-1,"Score117 invalid owner indexed");
        auto level=g_campaign->melee_ai_level;
        for(int invalid:{-1,4}){g_campaign->melee_ai_level=invalid;need89(g_ui->score_cpu_difficulty117(1)==-1,"Score117 invalid policy shown");}
        g_campaign->melee_ai_level=level;
        g_campaign->presentation_mission=1;need89(g_ui->score_cpu_difficulty117(1)==-1,"Score117 campaign controller mislabeled");g_campaign->presentation_mission=0;
        std::cout<<"PASS score117 policy="<<difficulty<<" network="<<network<<" initial roster/save/replay/presentation guards\n";
    }
    map89(fixtures+"/ums89-settings.scx");for(const auto& row:score_rows117(g_ui->stats_text()))need89(std::stoi(row[20])==-1,"Score117 UMS map-authored controller mislabeled");
    // Even if a caller combines incompatible context flags, scenario identity wins.
    g_campaign->melee_ai=true;need89(g_ui->score_cpu_difficulty117(6)==-1,"Score117 UMS guard lost to melee flag");g_campaign->melee_ai=false;
    close_game();std::cout<<"PASS score117 real UMS exclusion; no score reads mutate simulation\n";
    std::cout<<"SCORE_RESULT {\"testedBuild\":117,\"checks\":"<<(checks89-firstCheck)<<",\"passed\":true}\n";
}
#endif
