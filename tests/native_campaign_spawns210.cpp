// Stock ending triggers and new-game spawn regression. Requires the owner's original game data.
#include "../native/runtime.cpp"
#include <iostream>
using namespace bwgame;

static void require210(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

static void check_team(const char* map, bool observer) {
    close_game();
    open_archive(3, map);
    int race[8] = {0,0,1,2,1,0,0,0};
    int control[8] = {observer ? 2 : 1,2,2,2,2,2,0,0};
    int teams[8] = {1,1,1,2,2,2,7,8};
    configured_init(640,480,0,race,control,2,true,false,false,teams,true,
        false,false,nullptr,nullptr,-1,0,24,0,0,observer);
    for (int i=0;i<300;++i) native_step();
    for (int p=0;p<6;++p) {
        int depots=0, workers=0;
        for (auto* unit : ptr(g_ui->st.player_units[p])) if (!g_ui->unit_dying(unit)) {
            depots+=g_ui->ut_resource_depot(unit);
            workers+=g_ui->ut_worker(unit);
        }
        require210(depots && workers>=4 && !g_ui->player_defeated(p) && !g_ui->outcome,
                   "Team participant missing its starting economy");
    }
    std::cout << "Six players retained their starts after 300 frames: " << map << ", observer=" << observer << '\n';
}

static void check_tarsonis(const char* cd) {
    close_game();
    open_archive(3,cd);
    openbw_init_campaign(640,480,403);
    // Stage the two authored win triggers at the beacon. The opening normally
    // introduces Duran much later. Keep every ending action and wait intact.
    auto& copies=g_ui->st.running_triggers[g_ui->my_player];
    auto& triggers=g_ui->game_st.triggers;
    copies.erase(std::remove_if(copies.begin(),copies.end(),[&](const auto& rt) {
        return rt.t!=&triggers.at(22) && rt.t!=&triggers.at(26);
    }),copies.end());
    require210(copies.size()==2,"Missing Ruins of Tarsonis ending triggers");
    std::vector<unit_t*> hives;
    for (int p=0;p<8;++p) for (auto* unit : ptr(g_ui->st.player_units[p])) {
        if (unit->unit_type->id==UnitTypes::Zerg_Hive) hives.push_back(unit);
    }
    for (auto* hive:hives) g_ui->kill_unit(hive);
    auto* duran=g_ui->trigger_create_unit(g_ui->get_unit_type(UnitTypes(99)),{1360,256},g_ui->my_player);
    require210(duran,"Could not stage Duran at the authored beacon");
    int peak=0;
    for (int frame=0;frame<3000 && !g_ui->outcome;++frame) {
        native_step();
        int ghosts=0;
        for (auto* unit:ptr(g_ui->st.player_units[1]))
            if (!g_ui->unit_dying(unit) && unit->unit_type->id==UnitTypes::Terran_Ghost) ++ghosts;
        peak=std::max(peak,ghosts);
    }
    std::cout << "Ruins of Tarsonis peak Ghosts=" << peak << " victory=" << g_ui->outcome << '\n';
    require210(peak==5 && g_ui->outcome==1,"Ghosts or victory missing at the Psi Disrupter");
}

static void check_tassadar(const char* cd) {
    close_game();
    open_archive(3,cd);
    openbw_init_campaign(640,480,208);
    for (int i=0;i<96;++i) native_step();
    for (int p=0;p<8;++p) for (auto* unit:ptr(g_ui->st.player_units[p]))
        if (unit->unit_type->id==UnitTypes(168)) g_ui->kill_unit(unit);
    for (int i=0;i<480;++i) native_step();
    std::vector<unit_t*> cast;
    for (int p:{1,2}) for (auto* unit:ptr(g_ui->st.player_units[p])) {
        if (unit->unit_type->id!=UnitTypes(74) && unit->unit_type->id!=UnitTypes(75)) continue;
        require210(g_ui->unit_has_cloak_shimmer(unit),"Undetected cast lost its visible silhouette");
        const auto* body=unit->sprite->main_image;
        require210(body->modifier==2 && body->modifier_data1==0,"Ending should pause on the first cloaking frame");
        cast.push_back(unit);
    }
    require210(cast.size()==10,"Trial of Tassadar requires Zeratul and nine Dark Templar");
    auto* zeratul=cast.back();
    auto* image=zeratul->sprite->main_image;
    auto render_body=[&](bool unseen) {
        std::vector<uint8_t> frame(640*480);
        for(size_t i=0;i<frame.size();++i) frame[i]=uint8_t(i*17+i/640);
        g_ui->draw_image(image,frame.data(),640,g_ui->st.players[zeratul->owner].color,unseen);
        return frame;
    };
    const auto first=render_body(true);
    image->modifier=0;
    require210(first==render_body(false), "Zeratul's first cloak frame lost the original solid body");
    image->modifier=3;
    require210(first!=render_body(true), "Fully cloaked Zeratul still looks solid");
    image->modifier=2; image->modifier_data1=4;
    require210(first!=render_body(true), "Intermediate cloak frame lost its brightness threshold");
    image->modifier_data1=0;
    auto* observer=g_ui->trigger_create_unit(g_ui->get_unit_type(UnitTypes::Protoss_Observer),
                                              {2500,3110},g_ui->my_player);
    require210(observer,"Could not stage a detector at the Stasis Cell");
    for (int i=0;i<64;++i) native_step();
    unsigned detected=0;
    for (auto* unit:cast)
        if (!g_ui->unit_hidden_by_fog(unit) && !g_ui->unit_has_cloak_shimmer(unit)) ++detected;
    std::cout << "Trial of Tassadar: ten undetected silhouettes; visible with player's Observer=" << detected << '\n';
    require210(detected>=5,"A nearby detector failed to reveal the cutscene actors");
}

int main(int argc,char** argv) {
    try {
        require210(argc==6,"Required: core directory, StarCraft.mpq, BroodWar.mpq, six-seat map, sparse-seat map");
        const char* core[]={"StarDat.mpq","BrooDat.mpq","patch_rt.mpq"};
        for (int i=0;i<3;++i) open_archive(i,std::string(argv[1])+"/"+core[i]);
        open_archive(7,argv[2]);open_archive(8,argv[3]);
        for (auto name:{"rez/epilog.txt","glue/palta/Blank.pcx","glue/palta/tfont.pcx"})
            require210(!read_asset(7,name).empty(),"Original campaign ending script or artwork missing");
        require210(!read_asset(8,"rez/epilogx.txt").empty(),"Expansion ending script missing");
        for (bool observer:{false,true}) for (int map:{4,5}) check_team(argv[map],observer);
        check_tarsonis(argv[3]);
        check_tassadar(argv[2]);
        close_game();
    } catch (const std::exception& e) {std::cerr << e.what() << '\n';return 1;}
}
