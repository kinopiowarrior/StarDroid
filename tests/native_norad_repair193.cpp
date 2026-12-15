// Run with the three core MPQs and the original StarCraft campaign MPQ.
#include "../native/runtime.cpp"
#include "advisor193.h"
#include <iostream>

using namespace bwgame;
static void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
static unit_t* first(UnitTypes type, int player) {
    for (unit_t* u : ptr(g_ui->st.player_units[player]))
        if (g_ui->unit_is(u,type) && !g_ui->unit_dying(u)) return u;
    return nullptr;
}
static void check_mission(const std::string& data, bool explicit_repair, int missing_resource) {
    close_game();
    open_archive(3,data+"/StarCraft.mpq");
    openbw_init_campaign(640,480,6);
    for (int i=0;i<12;++i) native_step();
    const int player=g_ui->my_player;
    auto* wreck=first(UnitTypes::Special_Crashed_Norad_II,2);
    auto* raynor=first(UnitTypes::Hero_Jim_Raynor_Vulture,player);
    const xy rescue_position{400,2600};
    unit_t* base=nullptr;
    for(auto& units:g_ui->st.player_units)
        for(auto* u:ptr(units))
            if(u->owner!=player && g_ui->unit_is(u,UnitTypes::Terran_Command_Center) &&
               g_ui->xy_length(u->position-rescue_position)<160)base=u;
    require(raynor && wreck && base,"Expected authored hero, wreck and rescue base");

    // Preserve the identities and actual locations of the SCVs defending Duke.
    // Approaching the original base with Raynor lets the map transfer ownership.
    unit_t* worker=nullptr;
    for(auto* u : ptr(g_ui->st.player_units[6])){
        if(g_ui->unit_is(u,UnitTypes::Terran_SCV) && g_ui->xy_length(u->position-wreck->position)<192 &&
           (!worker || g_ui->xy_length(u->position-wreck->position)<g_ui->xy_length(worker->position-wreck->position)))worker=u;
    }
    require(worker,"No authored SCV at crash site");
    const auto worker_id=g_ui->get_unit_id(worker);
    const auto wreck_id=g_ui->get_unit_id(wreck);
    openbw_debug_warp(g_ui->get_unit_id(raynor).raw_value,rescue_position.x,rescue_position.y);
    for(int i=0;i<2400 && !g_ui->outcome &&
            (base->owner!=player || worker->owner!=player || wreck->owner!=player);++i)native_step();
    require(!g_ui->outcome && base->owner==player && worker->owner==player && wreck->owner==player,
            "Original rescue did not hand over base, crash-site SCV and Norad");
    require(g_ui->get_unit(worker_id)==worker && g_ui->get_unit(wreck_id)==wreck,
            "Rescue replaced an original mission unit");
    g_ui->center_on(wreck->position);
    openbw_render(g_ui->st.current_frame*42.0);
    // Hold the economy constant across the three resource cases. The authored
    // wreck already has enough damage to show whole HP changes and several fees.
    const int minerals=missing_resource==1?0:1000, gas=missing_resource==2?0:1000;
    g_ui->st.current_minerals[player]=minerals;
    g_ui->st.current_gas[player]=gas;
    g_ui->current_selection_clear();
    g_ui->current_selection_add(worker);
    g_ui->refresh_card();
    g_ui->sync_selection();
    auto pos=wreck->position-g_ui->screen_pos;
    const int x=(fp16::integer(pos.x)*g_ui->view_scale).integer_part();
    const int y=(fp16::integer(pos.y)*g_ui->view_scale).integer_part();
    require(g_ui->select_get_unit_at(g_ui->screen_to_map(x,y))==wreck,"Wreck hit test failed");
    if(explicit_repair) g_ui->start_target(g_ui->T_REPAIR);
    require(openbw_touch_action(x,y)==(explicit_repair?2:1),"SCV touch classified as selection");
    const auto start=wreck->hp;
    const auto previous_error=g_ui->error_seq;
    const auto previous_text=g_ui->error_text;
    const int mineral_voice=g_ui->err_sound(g_ui->E_MINERALS,worker->unit_type);
    const int gas_voice=g_ui->err_sound(g_ui->E_GAS,worker->unit_type);
    require(mineral_voice>=0 && gas_voice>=0,"Missing stock SCV resource advisor voices");
    const auto previous_mineral_voice=g_ui->last_played_sound.at(mineral_voice);
    const auto previous_gas_voice=g_ui->last_played_sound.at(gas_voice);
    command(4,x,y,0,0);
    openbw_render(g_ui->st.current_frame * 42.0);
    bool saw_repair=false;
    for(int i=0;i<800 && !g_ui->outcome;++i){
        if(worker->order_type->id==Orders::Repair) saw_repair=true;
        else if(missing_resource && saw_repair) break;
        if(wreck->hp.integer_part()>=start.integer_part()+5) break;
        native_step();
    }
    require(saw_repair,"Rescued worker never received repair order");
    std::cout<<"Norad "<<(explicit_repair?"Repair":"context")<<" via rescued SCV "<<worker_id.raw_value
             <<" hp="<<start.integer_part()<<" -> "<<wreck->hp.integer_part()<<" minerals="<<minerals<<" -> "
             <<g_ui->st.current_minerals[player]<<" gas="<<gas<<" -> "<<g_ui->st.current_gas[player]
             <<" error="<<g_ui->error_text<<"\n";
    require(!g_ui->outcome,"Mission ended during repair test");
    if(!missing_resource){
        require(wreck->hp.integer_part()>=start.integer_part()+5,"Repair did not restore five whole HP");
        require(g_ui->st.current_minerals[player]<minerals && g_ui->st.current_gas[player]<gas,
                "Repair did not deduct both resources");
    }else{
        require(worker->order_type->id!=Orders::Repair && wreck->hp==start,
                "Unaffordable repair continued or changed HP");
        require(g_ui->error_seq==previous_error && g_ui->error_text==previous_text,
                "Unaffordable repair displayed an error");
        require(g_ui->last_played_sound.at(mineral_voice)==previous_mineral_voice &&
                g_ui->last_played_sound.at(gas_voice)==previous_gas_voice,
                "Unaffordable repair played a resource advisor voice");
        require(g_ui->st.current_minerals[player]==minerals && g_ui->st.current_gas[player]==gas,
                "Unaffordable repair spent resources");
    }
}
int main(int argc,char** argv) {
    try {
        require(argc==2,"Pass the game data directory");
        const std::string d=argv[1];
        open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");open_archive(2,d+"/patch_rt.mpq");
        check_mission(d,false,0);check_mission(d,true,0);
        check_mission(d,false,2);check_mission(d,true,1);
        test_mixed_advisors193();
        return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
