// Shared-vision/lights regressions against production trigger, UI and build code.
// With no argument, run the synthetic production-state dispatch matrix only.
// With caller-owned classic MPQs, also test real sprites, hotkeys and stacking.
#define main native_ums_trigger_baseline_main
#include "native_ums_triggers89.cpp"
#undef main

static uint32_t vision_id(bool on, int source) {
    return (on?0x0069562bu:0x0069562du) | (uint32_t('0'+source)<<24);
}
static void dispatch_matrix() {
    auto global=std::make_unique<global_state>();auto game=std::make_unique<game_state>();
    auto state=std::make_unique<bwgame::state>();state->global=global.get();state->game=game.get();
    struct Probe : state_functions {
        using state_functions::state_functions;int fallback=0;
        int on_scenario_action(int,const trigger::action&) override {++fallback;return 0;}
    } f(*state);
    for(int type:{15,16})for(int owner=0;owner<8;++owner)for(int source=0;source<8;++source) {
        for(int p=0;p<12;++p)state->shared_vision[p]=1u<<p;
        auto action=act(type);action.group2_n=bits(vision_id(true,source));
        state_functions::execute_trigger_struct ets{};running_trigger rt{};
        check(f.execute_trigger_action(ets,owner,rt,rt.actions[0],action),"ON vision action unexpectedly waits");
        for(int p=0;p<12;++p)check(state->shared_vision[p]==((1u<<p)|(p==source?1u<<owner:0u)),"Shared vision direction/source changed");
        action.group2_n=bits(vision_id(false,source));
        check(f.execute_trigger_action(ets,owner,rt,rt.actions[0],action),"OFF vision action unexpectedly waits");
        for(int p=0;p<12;++p)check(state->shared_vision[p]==((1u<<p)&~(p==source?1u<<owner:0u)),"OFF vision changed another viewer");
        check(!state->trigger_waiting[owner],"Vision toggle occupied Wait slot");
    }
    check(f.fallback==0,"Stock OFF script fell through to external bytecode");
    check(!f.trigger_shared_vision_script(-1,vision_id(false,0)),"Negative viewer accepted");
    check(!f.trigger_shared_vision_script(12,vision_id(false,0)),"Invalid viewer accepted");
    check(!f.trigger_shared_vision_script(0,vision_id(false,8)),"Invalid script source accepted");
    check(!f.trigger_shared_vision_script(0,0x3069572d),"Malformed script accepted");
    std::cout<<"PASS all 128 trigger/source/viewer combinations, ON/OFF direction, self vision, bounds and no Wait/external-thread fallback\n";
}
static void toggle(bool on,int source=0,int owner=0,int type=15) {
    auto a=act(type);a.group2_n=bits(vision_id(on,source));execute(a,owner);
}
static void steps(int n){for(int i=0;i<n;++i)native_step();}
static void visibility_and_stacking() {
    setup();g_campaign->use_map_settings=true;g_ui->fog_player=0;
    for(int p=0;p<12;++p)g_ui->st.shared_vision[p]=1u<<p;
    const auto* turret=g_ui->get_unit_type(U::Terran_Missile_Turret);xy site{};bool found=false;
    for(auto& tile:g_ui->st.tiles){tile.explored=0;tile.visible=0;}
    for(int y=8;y<int(g_ui->game_st.map_tile_height)-8&&!found;++y)for(int x=8;x<int(g_ui->game_st.map_tile_width)-8;++x){
        xy pos(x*32,y*32);if(g_ui->can_place_building(nullptr,0,turret,pos,true,true)){site=pos;found=true;break;}
    }
    check(found,"No dry turret fixture site");
    auto* existing=g_ui->create_initial_unit(turret,site,0);check(existing!=nullptr,"Cannot create existing turret");
    auto* worker=make(U::Terran_SCV,0,site+xy(90,0));
    auto* ghost=make(U::Terran_Ghost,0,site+xy(130,80));
    g_ui->cloak_unit(ghost);
    g_ui->st.current_minerals[0]=g_ui->st.current_gas[0]=10000;
    g_ui->current_selection={g_ui->get_unit_id(worker)};g_ui->assign_group(2);
    g_ui->refresh_unit_vision(worker);g_ui->update_unit_sprite(worker);
    check(!g_ui->unit_hidden_by_fog(worker),"Normal own worker hidden");
    check(!g_ui->unit_hidden_by_fog(ghost),"Normal own cloaked ghost hidden");
    check(!g_ui->can_place_building(worker,0,turret,site,false,false),"Lit placement ignored occupied building");
    g_ui->center_on(site);openbw_render(0);
    check(g_ui->fog_snapshots.at(existing->sprite->index).valid,"Own structure missing lights-off snapshot");
    // Saturating the imported AI pool must not stop stock vision switches.
    g_campaign->threads.resize(128);for(auto& t:g_campaign->threads){t.done=false;t.wake=1000000;}
    toggle(false);check(!(g_ui->st.shared_vision[0]&1),"Lights OFF did not clear self bit");
    check(g_campaign->threads.size()==128,"Lights OFF consumed an AI thread");
    g_campaign->threads.clear();steps(101);
    check(!g_ui->player_position_is_visible(0,site),"Lights OFF retained own terrain vision");
    check(g_ui->unit_hidden_by_fog(worker),"Own worker remains visible with lights OFF");
    check(!g_ui->unit_can_be_selected(worker),"Invisible own worker still clickable");
    check(g_ui->unit_frozen_by_fog(existing),"Dark own building not frozen");
    g_ui->current_selection.clear();g_ui->recall_group(2);
    check(g_ui->current_selection.size()==1&&g_ui->current_selection[0]==g_ui->get_unit_id(worker),"Lights OFF broke hotkey recall");
    check(g_ui->can_place_building(worker,0,turret,site,false,false),"Dark preview blocked stacked turret");
    check(g_ui->can_place_building(worker,0,turret,site,true,false),"Dark construction blocked stacked turret");
    auto worker_id=g_ui->get_unit_id(worker);auto existing_id=g_ui->get_unit_id(existing);auto ghost_id=g_ui->get_unit_id(ghost);
    auto save=save_game();restore_game(save);worker=g_ui->get_unit(worker_id);existing=g_ui->get_unit(existing_id);ghost=g_ui->get_unit(ghost_id);
    check(!(g_ui->st.shared_vision[0]&1)&&g_ui->unit_hidden_by_fog(worker),"Save/load lost lights OFF state");
    // Use the same command stream as a normal build button, not trigger creation.
    auto* bay=make(U::Terran_Engineering_Bay,0,site+xy(240,160));(void)bay;
    uint32_t raw=worker_id.raw_value;g_ui->cmds.select(&raw,1);
    xy tile=(site-turret->placement_size/2)/32;
    g_ui->cmds.build(Orders::PlaceBuilding,U::Terran_Missile_Turret,tile.x,tile.y);
    steps(400);
    int stacked=0;for(auto* u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,U::Terran_Missile_Turret)&&u->sprite->position==site)++stacked;
    check(stacked==2,"Normal SCV command failed to stack second turret");
    toggle(true,0,0,16);steps(101);
    check(g_ui->st.shared_vision[0]&1,"Lights ON did not restore self bit");
    check(!g_ui->unit_hidden_by_fog(worker)&&!g_ui->unit_hidden_by_fog(ghost),"Lights ON did not restore own units");
    check(!g_ui->can_place_building(worker,0,turret,site,false,false),"Lights ON permits another occupied placement");
    toggle(false);steps(101);g_ui->fog_player=-1;
    check(!g_ui->unit_hidden_by_fog(worker),"Reveal-map viewer should show dark own worker");g_ui->fog_player=0;
    // Sharing P2's revealer restores this area even with P1 self vision disabled.
    auto* revealer=make(U::Special_Map_Revealer,1,site+xy(64,64));(void)revealer;
    toggle(true,1);steps(101);
    check(!g_ui->unit_hidden_by_fog(worker),"Another source cannot reveal dark own worker");
    toggle(false,1);steps(101);check(g_ui->unit_hidden_by_fog(worker),"Directional OFF left borrowed vision on");
    g_campaign->ai_start(0,vision_id(true,0),0);check(g_ui->st.shared_vision[0]&1,"Direct AI entry did not share built-in handling");
    std::cout<<"PASS real lights OFF/ON, own cloak, frozen building, hotkey recall, preview, normal SCV stacked construction, borrowed vision and save/load\n";
}
int main(int argc,char** argv){try{
    dispatch_matrix();
    if(argc>1){std::string p=argv[1];open_archive(0,p+"/STARDAT.MPQ");open_archive(1,p+"/BROODAT.MPQ");open_archive(2,p+"/patch_rt.mpq");visibility_and_stacking();close_game();}
    std::cout<<"PASS "<<checks<<" UMS vision checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
