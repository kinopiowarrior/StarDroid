// Offline regressions for normal games and the bounded 13515 replay reader.
// Additional command-line arguments are PC replay paths for seek/restore tests.
#define main replay81_original
#include "native_replay81.cpp"
#undef main

static void start247(){
    int races[]={1,2,0,1,1,1,1,1},controllers[]={1,0,0,0,0,0,0,0};
    configured_init(640,480,0,races,controllers,2,true,false,false);
    g_ui->set_volume(0);
}
static void history247(){
    start247();
    auto& g=*g_ui;
    action_functions commands(g.st,g.current_action_state);
    std::vector<unit_t*> workers;
    for(auto* u:ptr(g.st.player_units[0]))if(g.ut_worker(u))workers.push_back(u);
    check(workers.size()>=3,"Selection fixture");
    auto* a=workers.at(0);auto* b=workers.at(1);auto* c=workers.at(2);
    std::array<unit_t*,2> first{a,b},second{b,c};
    auto& cur=g.current_action_state.selection[0];
    auto& hist=g.current_action_state.history247.players[0];
    check(commands.action_select(0,first),"Normal selection");
    check(hist[7].units.empty()&&!commands.action_control_group(0,17,1),"History leaked into Android input");
    check(!commands.action_control_group(0,18,1),"Upper bound");
    g.st.game->tournament247=true;
    g.st.game->pc_commands246=true;
    check(commands.action_select(0,first),"First selection");
    check(commands.action_control_group(0,1,0),"Ordinary group assignment");
    check(commands.action_select(0,second),"Second selection");
    check(hist[7].units.size()==2&&hist[6].units.size()==2,"Tie ordering");
    check(!commands.action_control_group(0,17,0)&&!commands.action_control_group(0,17,2),"History writes");
    check(!commands.action_control_group(1,17,1),"Other player");
    check(commands.action_control_group(0,17,1)&&cur.size()==2&&cur[0]==a&&cur[1]==b,"Recall order");
    check(hist[5].units.empty(),"History recall consumed a new record");
    check(commands.action_shift_select(0,c)&&hist[5].units.size()==3,"Shift selection");
    check(commands.action_deselect(0,b)&&hist[4].units.size()==2,"Selection removal");
    check(commands.action_control_group(0,1,1)&&hist[3].units.size()==2,"Ordinary recall");
    ++a->unit_id_generation;
    check(commands.action_control_group(0,17,1)&&cur.size()==1&&cur[0]==b,"Stale slot selected");
    check(!commands.action_control_group(0,10,1)&&cur.size()==1&&cur[0]==b,"Empty history changed selection");
    --a->unit_id_generation;
    commands.replay_unit_tags159=2;
    check(!commands.replay_tag159(0x1c98u)&&!commands.replay_tag159(0x2000u),"Stale tag indexed a slot");
    g.st.game->tournament247=false;
    rejected([&](){commands.replay_tag159(0x1c98u);},"Classic limit relaxed");
}
static void versions247(){
    start247();
    check(g_ui->stock_rules247(),"Fresh match");
    auto bytes=save_game();
    g_ui->st.game->retail_parity247=false;
    auto old=save_game();
    restore_game(bytes);check(g_ui->stock_rules247(),"Current rules lost");
    restore_game(old);check(!g_ui->stock_rules247()&&g_ui->stock_rules246(),"Previous rules lost");
    start247();
    auto& g=*g_ui;
    auto* f=g.st.units_container.top();
    check(f!=nullptr,"Unit pool");
    f->next_hit_near_target_position_index=7;
    auto* u=g.create_unit(UnitTypes::Terran_Valkyrie,{900,900},0);
    check(u==f&&u->next_hit_near_target_position_index==7,"Classic offset cleared");
    g.st.game->tournament247=true;
    f=g.st.units_container.top();
    f->next_hit_near_target_position_index=7;
    u=g.create_unit(UnitTypes::Terran_Valkyrie,{950,900},0);
    check(u==f&&u->next_hit_near_target_position_index==0,"Modern offset carried over");
}
static uint64_t observed247(){
    auto& g=*g_ui;
    uint64_t h=sync_hash();
    auto mix=[&](uint64_t v){h=(h^v)*1099511628211ull;};
    for(auto& pl:g.current_action_state.history247.players)for(auto& rec:pl){
        mix(rec.turn);mix(rec.units.size());
        for(auto& id:rec.units)mix(id.raw_value);
    }
    for(int c:g.st.random_counts)mix(c);
    mix(retail_lan200::units(g.st));mix(g.st.current_frame);
    return h;
}
static void seek247(const char* path){
    std::ifstream in(path,std::ios::binary);
    std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(in),{}};
    native_replay::open(bytes.data(),bytes.size());
    check(native_replay::playing.tournament247,"Expected current PC recording");
    const int start=std::min(8640,native_replay::playing.frames-150);
    while(g_ui->st.current_frame<start)native_replay::advance();
    native_replay::remember_checkpoint();
    check(!native_replay::checkpoint_disabled&&!native_replay::checkpoints.empty(),"Snapshot disabled");
    std::vector<uint64_t> trace;
    for(int i=0;i!=144;++i){native_replay::advance();trace.push_back(observed247());}
    native_replay::seek(start);
    for(int i=0;native_replay::seeking&&i<200;++i)native_replay::pump_seek();
    check(g_ui->st.current_frame==start,"Wrong restored frame");
    for(auto expected:trace){
        native_replay::advance();
        check(observed247()==expected,"Seek changed a subsequent frame");
    }
    std::cout<<"seek "<<start<<" + "<<trace.size()<<" OK\n";
}
int main(int argc,char** argv){
 try{
    check(argc>=3,"Expected data and Weave");std::string d=argv[1];
    open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");open_archive(2,d+"/patch_rt.mpq");open_archive(3,argv[2]);
    history247();versions247();close_game();
    for(int i=3;i<argc;++i)seek247(argv[i]);
    close_game();
    std::cout<<"PASS "<<checks<<" checks\n";
 }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<"\n";return 1;}
}
