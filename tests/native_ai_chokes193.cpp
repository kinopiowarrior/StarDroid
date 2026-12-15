// Native regressions for blocked movement, nearby campaign defense and an
// Original skirmish whose imported build script is waiting indefinitely.
#define main integration_main
#include "native_ums_integration89.cpp"
#undef main
#include "native_ai_attack158.h"

static void reserve_wave() {
    attack_init158();
    auto& ai=*g_campaign;
    attack_unit158(106,6,1500);
    for(int i=0;i<8;++i)attack_unit158(int(UnitTypes::Terran_Marine));
    ai.towns[1].wave[0]=2;
    ai.towns[1].defence_floor96[0]=ai.towns[1].defence[0]=1;
    ai.ai_clock=24*60*6;
    ai.st.game->updated_ai193=false;
    ai.ai_assault_tick158(1);
    need89(ai.assaults158[1].empty(),"Legacy replay launched a reserve wave");
    ai.st.game->updated_ai193=true;
    ai.ai_assault_tick158(1);
    need89(ai.assaults158[1].size()==1&&ai.assaults158[1][0].units.size()==5,"Original failed to launch available surplus or took reserved units");
    for(auto id:ai.assaults158[1][0].units)
        need89(ai.get_unit(id)->order_type->id==Orders::AttackMove,"Reserve was not ordered to attack");
    auto saved=save_game(); auto h=sync89(); restore_game(saved);
    need89(h==sync89()&&g_campaign->assaults158[1][0].units.size()==5,"Reserve changed on save/load");
}
static void choke(UnitTypes type,bool released_path=false) {
    attack_init158(); auto& ai=*g_campaign;
    auto* blocker=attack_unit158(int(type),1,512);
    auto* mover=attack_unit158(int(UnitTypes::Terran_Marine),1,512);
    xy next=blocker->position+xy(-48,0);
    openbw_debug_warp(ai.get_unit_id(mover).raw_value,next.x,next.y);
    if(type==UnitTypes::Zerg_Lurker){
        ai.issue_order(blocker,false,ai.get_order_type(Orders::Burrowing),{});
        for(int i=0;i<100&&!ai.u_burrowed(blocker);++i)ai.state_functions::next_frame();
        for(int i=0;i<48;++i)ai.state_functions::next_frame();
        need89(ai.u_burrowed(blocker),"Lurker did not burrow");
    }else ai.issue_order(blocker,false,ai.get_order_type(Orders::PlayerGuard),{});
    ai.st.tech_researched[1][TechTypes::Tank_Siege_Mode]=true;
    xy dest=blocker->position+xy(240,0);
    ai.issue_order(mover,false,ai.get_order_type(Orders::AttackMove),{dest,nullptr});
    // Feed the path solver's exact contact record into the policy. All mode
    // changes, queued orders, collision footprints and movement run in OpenBW.
    ai.free_path(mover);
    mover->path=ai.create_single_step_path(mover->position,dest);
    mover->path->last_collision_unit=ai.get_unit_id(blocker);
    mover->pathing_collision_counter=12;
    if(released_path){
        ai.free_path(mover);ai.u_set_status_flag(mover,unit_t::status_flag_immovable);
        mover->move_target.pos=mover->position;
    }
    auto before=blocker->position;
    ai.ai_clear_friendly_choke(1);
    bool move=blocker->order_type->id==Orders::Move;
    for(const auto* o:ptr(blocker->order_queue))move|=o->order_type->id==Orders::Move;
    if(!move)std::cerr<<"type "<<int(type)<<" ord "<<int(blocker->order_type->id)<<" dist "<<ai.units_distance(mover,blocker)<<" hidden "<<ai.us_hidden(blocker)<<" iscript "<<ai.u_iscript_nobrk(blocker)<<"\n";
    need89(move,"Blocker did not receive a reachable sidestep");
    for(int i=0;i<220;++i)ai.state_functions::next_frame();
    need89(ai.xy_length(blocker->position-before)>=32,"Ordered blocker did not clear the path");
    need89(!ai.unit_is_sieged_tank(blocker)&&!ai.u_burrowed(blocker),"Blocker remained deployed");
}
static void nearby_defense(bool enabled){
    attack_init158(); auto& ai=*g_campaign;ai.melee_ai=false;ai.presentation_mission=301;
    ai.base_defence_enabled=enabled;
    auto* victim=attack_unit158(109,1,512);auto* attacker=attack_unit158(0,6,512);
    openbw_debug_warp(ai.get_unit_id(attacker).raw_value,victim->position.x+80,victim->position.y);
    attacker->sprite->visibility_flags=255;
    std::vector<unit_t*> near;
    for(int i=0;i<6;++i){
        auto* u=attack_unit158(0,1,512);
        openbw_debug_warp(ai.get_unit_id(u).raw_value,victim->position.x+64+(i/3)*32,victim->position.y+64+(i%3)*32);
        ai.issue_order(u,false,ai.get_order_type(Orders::PlayerGuard),{});near.push_back(u);
    }
    auto* far=attack_unit158(0,1,1600);
    for(int i=0;i<8;++i){ai.on_scenario_attack(victim,attacker);ai.ai_clock+=48;ai.ai_defend(1);}
    int sent=0;for(auto* u:near)sent+=u->order_type->id==Orders::AttackMove;
    need89(sent==(enabled?4:0),"Campaign nearby defenders failed to respect setting and persistent-attack cap");
    need89(far->order_type->id!=Orders::AttackMove,"Campaign drafted a remote defender");
}
static void escape_from_aiur(const std::string& data) {
    close_game();open_archive(3,data+"/BroodWar.mpq");openbw_init_campaign(640,480,301);
    for(int i=0;i<120;++i)native_step();
    auto& ai=*g_campaign;const int owner=4;
    unit_t* lair=find89(UnitTypes::Zerg_Lair,owner);
    unit_t* attacker=find89(UnitTypes::Protoss_Dragoon,ai.my_player);
    need89(lair&&attacker&&!ai.defence_scripted97[owner],"Missing Escape from Aiur garrison");

    // Put two real idle Zerglings at the attacked base and leave the rest
    // of the stock mission's dispersed garrison untouched.
    for(auto offset:{xy(64,32),xy(64,64)}) {
        auto* guard=ai.trigger_create_unit(ai.get_unit_type(UnitTypes::Zerg_Zergling),lair->position+offset,owner);
        need89(guard,"Could not add local mission defender");
        ai.issue_order(guard,false,ai.get_order_type(Orders::PlayerGuard),{});
    }
    xy nearby=lair->position+xy(120,64);
    openbw_debug_warp(ai.get_unit_id(attacker).raw_value,nearby.x,nearby.y);
    attacker->sprite->visibility_flags=255;
    auto saved=save_game();
    for(bool enabled:{false,true}){
        restore_game(saved);
        auto& a=*g_campaign;
        lair=find89(UnitTypes::Zerg_Lair,owner);attacker=find89(UnitTypes::Protoss_Dragoon,a.my_player);
        command(23,enabled,0,0,0);
        std::vector<unit_id> guards;
        for(auto* u:ptr(a.st.player_units[owner]))if(a.ai_idle(u)&&!a.ut_building(u)&&!a.ut_worker(u))
            guards.push_back(a.get_unit_id(u));
        for(int i=0;i<8;++i){a.unit_deal_damage(lair,1_fp8,attacker,attacker->owner);a.ai_clock+=48;a.ai_defend(owner);}
        int local=0;for(auto id:guards)if(auto* u=a.get_unit(id))if(u->order_type->id==Orders::AttackMove){
            need89(a.units_distance(u,lair)<=320,"Escape from Aiur recruited a distant guard");++local;
        }
        if(enabled&&local<2){
            std::cerr<<"No local response. setting="<<a.base_defence_enabled<<" source distance="<<a.units_distance(lair,attacker)<<" active="<<a.towns[owner].active<<" controller="<<int(a.st.players[owner].controller)<<" allied="<<a.st.alliances[owner][attacker->owner]<<" alert="<<a.defence_alerts[owner].until<<" now="<<a.ai_clock<<" wake="<<a.defence_alerts[owner].wake<<" guards="<<guards.size()<<"\n";
            for(auto id:guards)if(auto* g=a.get_unit(id))if(a.units_distance(g,lair)<320)std::cerr<<"guard dist="<<a.units_distance(g,lair)<<" visible="<<a.unit_can_see_target(g,attacker)<<" attackable="<<a.unit_can_attack_target(g,attacker)<<" reserved="<<a.ai_defence_reserved97(owner,g)<<" order="<<int(g->order_type->id)<<" reachable="<<a.is_reachable(g,attacker->position)<<" nobrk="<<a.u_iscript_nobrk(g)<<"\n";
        }
        need89(enabled?(local>=2&&local<=4):local==0,"Escape from Aiur accumulated responses to continuous attacks");
        std::cout<<"Escape from Aiur setting="<<enabled<<" nearby responders="<<local<<"\n";
    }
}
int main(int argc,char** argv){try{
    need89(argc==2,"Usage: ai_chokes193 CORE (three imported MPQs)");
    core89(argv[1]);if(std::getenv("MISSION_ONLY")){escape_from_aiur(argv[1]);return 0;}reserve_wave();nearby_defense(false);nearby_defense(true);
    choke(UnitTypes::Terran_Marine,true);choke(UnitTypes::Terran_Siege_Tank_Siege_Mode);choke(UnitTypes::Zerg_Lurker);escape_from_aiur(argv[1]);
    std::cout<<"PASS Original reserves and save/load, campaign on/off, infantry/tank/lurker choke recovery\n";
    close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
