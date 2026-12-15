// Run the actual scenario loader, AI manager, save codec, and Android settings bridge.
#include "../native/runtime.cpp"
#include <filesystem>
#include <iostream>
using namespace bwgame;
namespace fs = std::filesystem;
static unsigned checks;

static void require(bool ok,const char* message) {
    ++checks;
    if (!ok) throw std::runtime_error(message);
}
static void open_mission(const fs::path& disc) {
    close_game();
    open_archive(3,disc.string());
    openbw_init_campaign(640,480,308);
    for (int i=0;i<96;++i) native_step();
    require(value_query(75,0)==0,"Fresh official campaign was not Normal");
}
static std::vector<uint8_t> legacy_save() {
    native_save::HostState host;host.bot_slot=custom_bot_slot;
    std::vector<uint8_t> bytes;
    native_save::Codec out(false,bytes,g_ui->st);
    out.version=34;native_save::header(out,*g_ui,g_campaign);
    out.io(host);out.world();out.presentation(*g_ui,g_campaign);
    auto sum=native_save::hash(bytes);out.io(sum);
    return bytes;
}
static void save_cases(const fs::path& disc) {
    open_mission(disc);
    auto normal=save_game(),legacy=legacy_save();
    command(52,1,0,0,0);
    require(value_query(75,0)==1,"Live campaign setting did not enable");
    auto hard=save_game();
    restore_game(normal);require(value_query(75,0)==0,"Normal save inherited Hard preference");
    restore_game(hard);require(value_query(75,0)==1,"Hard difficulty was lost on reload");
    require(hard==save_game(),"Hard save changed in a load/save roundtrip");
    restore_game(legacy);require(value_query(75,0)==0,"Legacy save inherited Hard preference");
    require(!g_ui->rep_on,"Retail campaign unexpectedly allows replay recording");
    g_campaign->network_scenario=true;
    command(52,1,0,0,0);require(value_query(75,0)==-1&&!g_campaign->hard_campaign_ai217,"Network accepted Hard mode");
    g_campaign->network_scenario=false;
    native_replay::active=true;
    command(52,1,0,0,0);require(value_query(75,0)==-1&&!g_campaign->hard_campaign_ai217,"Replay accepted Hard mode");
    native_replay::active=false;
    std::cout<<"PASS save schema 35, migration from 34, fresh missions and mode guards\n";
}
static void tactical_cases(const fs::path& disc) {
    open_mission(disc);
    auto& ui=*g_campaign;
    int owner=4;
    auto depots=ui.ai_depots(owner);
    require(!depots.empty() && ui.towns[owner].active,"Countdown enemy base is not running its original script");
    auto* base=depots.front();
    auto& home=ui.ai_town(owner,ui.ai_unit_town(owner,base));
    require(!ui.st.alliances[owner][ui.my_player] && !ui.st.alliances[ui.my_player][owner],"Countdown enemy became an ally");
    for (auto* u:ptr(ui.st.player_units[owner])) if (ui.hard_campaign_troop217(owner,u))
        ui.set_unit_order(u,ui.get_order_type(Orders::HoldPosition));
    for (auto* u:ptr(ui.st.player_units[ui.my_player]))u->sprite->visibility_flags=0;
    const xy target_pos=base->position+xy(160,32);
    auto* target=ui.create_initial_unit(ui.get_unit_type(UnitTypes::Protoss_Scout),target_pos,ui.my_player);
    require(target,"Cannot place controlled human target at the actual campaign base");
    target->sprite->visibility_flags=0xff;
    auto spawn=[&](UnitTypes type) {
        auto* u=ui.create_initial_unit(ui.get_unit_type(type),base->position+xy(160,128),owner);
        require(u,"Cannot place controlled campaign reserve");
        ui.set_unit_order(u,ui.get_order_type(Orders::Guard));
        return u;
    };
    a_vector<unit_t*> reserve;
    for(int i=0;i<12;++i)reserve.push_back(spawn(UnitTypes::Zerg_Mutalisk));
    auto* hero=spawn(UnitTypes::Hero_Kukulza_Mutalisk);
    auto* ordered=reserve.back();ui.set_unit_order(ordered,ui.get_order_type(Orders::HoldPosition));
    auto* assigned=reserve[10];home.attackers.push_back(ui.get_unit_id(assigned));
    home.wave[int(UnitTypes::Zerg_Mutalisk)]=2;
    // One nearby depot exercises an independent authored town. Other depots
    // in Countdown are kept intact but do not change this controlled case.
    auto orders=[&] {
        return std::count_if(reserve.begin(),reserve.end(),[](auto* u){return u->order_type->id==Orders::AttackMove;});
    };
    ui.ai_clock=96*(22+owner*2);
    ui.hard_campaign_tick217();require(orders()==0,"Normal mode issued an extra order");
    command(52,1,0,0,0);
    ui.campaign_control_lock=true;ui.hard_campaign_tick217();ui.campaign_control_lock=false;
    require(orders()==0,"Hard mode issued an order in a cutscene");
    ui.st.alliances[owner][ui.my_player]=1;ui.hard_campaign_tick217();ui.st.alliances[owner][ui.my_player]=0;
    require(orders()==0,"An allied controller attacked the player");
    target->sprite->visibility_flags=0;
    const auto start=ui.game_st.start_locations[ui.my_player];
    auto& start_tile=ui.st.tiles[ui.tile_index(start)];
    start_tile.explored &= uint8_t(~(1u<<owner));
    ui.hard_campaign_tick217();require(orders()==0,"Hard mode used an invisible unit as a target");
    target->sprite->visibility_flags=0xff;
    ui.hard_campaign_tick217();
    const int raiders=orders();
    require(raiders>=3&&raiders<=5,"Hard raid did not send a bounded squad and retain a reserve");
    require(hero->order_type->id==Orders::Guard && assigned->order_type->id==Orders::Guard &&
        ordered->order_type->id==Orders::HoldPosition,"Hard wave reassigned a hero, scripted attacker or hold order");
    ui.ai_clock+=96;ui.base_defence_enabled=false;ui.hard_campaign_tick217();
    require(orders()==raiders,"Disabling nearby defenders still recruited a Hard garrison");
    ui.base_defence_enabled=true;ui.hard_campaign_tick217();
    require(orders()>raiders,"Hard garrison did not intercept a visible attacker");
    require(ui.outcome==0 && !ui.threads.empty(),"Campaign objectives or AI threads were interrupted");
    std::cout<<"PASS Countdown spare raid="<<raiders<<" local reinforcements="<<orders()-raiders<<"\n";
}
int main(int argc,char** argv) {
    try {
        require(argc==5,"Pass core data directory, BroodWar.mpq, Weave melee map and gameplay113-stopped.scx");
        fs::path root=argv[1];
        open_archive(0,(root/"StarDat.mpq").string());open_archive(1,(root/"BrooDat.mpq").string());
        open_archive(2,(root/"patch_rt.mpq").string());
        save_cases(argv[2]);tactical_cases(argv[2]);
        close_game();int races[8]={1,1},slots[8]={1,2};
        for(bool ums:{false,true}) {
            open_archive(3,ums?argv[4]:argv[3]);
            configured_init(640,480,0,races,slots,2,true,false,false,nullptr,false,false,ums);
            command(52,1,0,0,0);require(value_query(75,0)==-1 && (!g_campaign||!g_campaign->hard_campaign_ai217),"Custom game accepted campaign difficulty");
            close_game();
        }
        require(value_query(75,0)==-1,"Main menu exposed campaign difficulty");
        std::cout<<"PASS "<<checks<<" Hard campaign checks\n";
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
