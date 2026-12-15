// Run against the real StarDroid engine, caller-supplied core MPQs and bundled Weave map.
#define main original_integration_main217
#include "native_ums_integration89.cpp"
#undef main
#include "native_ai_attack158.h"

using U217 = UnitTypes;
static void zerg217(int level) {
    attack_init158();
    auto& ai=*g_campaign;
    ai.melee_ai_level=level;
    ai.st.players[1].race=race_t::zerg;
    ai.ai_clock=22001;
}
static int requested217(const a_vector<campaign_ai::request>& goals, U217 type) {
    for(const auto& goal:goals)if(goal.type==int(type))return goal.amount;
    return 0;
}
static void production217() {
    for(int level:{0,1,2}){
        zerg217(level);auto& ai=*g_campaign;
        a_vector<unit_t*> fleet;
        for(int i=0;i<12;++i) fleet.push_back(attack_unit158(int(U217::Terran_Battlecruiser),6,960));
        const auto goals=[&]{
            a_vector<campaign_ai::request> result;
            ai.ai_zerg_army_requests217(1,result,2,true);return result;
        };
        for(auto* ship:fleet)ship->sprite->visibility_flags=0;
        auto hidden=goals();
        need89(requested217(hidden,U217::Zerg_Devourer)==1,"Unscouted fleet changed production");
        need89(requested217(hidden,U217::Zerg_Guardian)==4+level,"Small unopposed Guardian air wing");
        for(auto* ship:fleet)ship->sprite->visibility_flags=2;
        ai.st.alliances[1][6]=1;
        need89(requested217(goals(),U217::Zerg_Devourer)==1,"Allied fleet changed production");
        ai.st.alliances[1][6]=0;auto visible=goals();int desired=requested217(visible,U217::Zerg_Devourer);
        need89(desired==std::min(4+3*level,9),"Fleet did not scale to visible ships and difficulty");
        need89(requested217(visible,U217::Zerg_Hydralisk)>requested217(hidden,U217::Zerg_Hydralisk)
            &&requested217(visible,U217::Zerg_Scourge)>requested217(hidden,U217::Zerg_Scourge),"Missing anti-air support");
        if(level!=2)continue;
        // With the Greater Spire and a paid economy, real management morphs multiple
        // available Mutalisks into cocoons; the native simulation completes them.
        auto* spire=attack_unit158(int(U217::Zerg_Greater_Spire));
        attack_unit158(int(U217::Zerg_Hive)); attack_unit158(int(U217::Zerg_Extractor));
        for(int i=0;i<4;++i)attack_unit158(int(U217::Zerg_Overlord));
        for(int i=0;i<12;++i)attack_unit158(int(U217::Zerg_Mutalisk));
        ai.st.current_minerals[1]=10000;ai.st.current_gas[1]=10000;
        const int before=ai.st.current_minerals[1];
        for(size_t i=0;i<fleet.size();++i){
            const xy position(1600+int(i%4)*56,1650+int(i/4)*56);
            openbw_debug_warp(ai.get_unit_id(fleet[i]).raw_value,position.x,position.y);
            ai.issue_order(fleet[i],false,ai.get_order_type(Orders::HoldPosition),{});
        }
        int at=0;
        for(auto* u:ptr(ai.st.player_units[1]))if(ai.unit_is(u,U217::Zerg_Mutalisk)){
            const xy position(240+(at%4)*45,320+(at/4)*45);++at;
            openbw_debug_warp(ai.get_unit_id(u).raw_value,position.x,position.y);
        }
        // Keep the test fleet observed throughout the town manager sample window.
        for(int i=0;i<50;++i){
            for(auto* ship:fleet)ship->sprite->visibility_flags|=2;
            ai.ai_manage(1);
            for(int j=0;j<3;++j)native_step();
        }
        std::cout<<"Production: "<<ai.ai_count(1,int(U217::Zerg_Devourer))<<" Devourers built or morphing for twelve Battlecruisers\n";
        need89(ai.ai_count(1,int(U217::Zerg_Devourer))>=6 && ai.st.current_minerals[1]<before && spire,
            "Greater Spire goals failed to produce multiple paid Devourer morphs");
        // Remove the simulated raid before the fixed morph-completion check.
        for(auto* ship:fleet)ai.kill_unit(ship);
        for(int i=0;i<900;++i)native_step();
        need89(ai.ai_count(1,int(U217::Zerg_Devourer),true)>=6,"Devourer cocoons failed to complete");
        // Bring a new visible raid to the Spire. Use the flyers grown by the AI.
        for(int i=0;i<12;++i){
            auto* ship=attack_unit158(int(U217::Terran_Battlecruiser),6,1100);
            const xy raid=spire->position+xy(240+(i%4)*48,80+(i/4)*48);
            openbw_debug_warp(ai.get_unit_id(ship).raw_value,raid.x,raid.y);
            ship->sprite->visibility_flags|=2;
        }
        ai.base_defence_enabled=true;
        ai.ai_defend(1);
        int assigned=0;
        for(const auto& region:ai.defence_regions97[1])for(auto id:region.defenders){
            auto* defender=ai.get_unit(id);
            if(defender && ai.unit_is(defender,U217::Zerg_Devourer)
                && defender->order_type->id==Orders::AttackMove)++assigned;
        }
        std::cout<<"Base defense dispatched "<<assigned<<" completed Devourers against twelve Battlecruisers\n";
        need89(assigned>=3,"Regional defense failed to deploy multiple completed Devourers against the fleet");
    }
}
static void waves217() {
    zerg217(1); auto& ai=*g_campaign;
    attack_unit158(int(U217::Terran_Command_Center),6,1500);
    attack_unit158(int(U217::Zerg_Hatchery));attack_unit158(int(U217::Zerg_Spawning_Pool));
    ai.st.current_minerals[1]=1000;
    auto* guardian=attack_unit158(int(U217::Zerg_Guardian));
    ai.towns[1].wave[int(U217::Zerg_Guardian)]=1;
    ai.ai_attack(1);
    need89(ai.towns[1].attackers.empty(),"Lone replacement launched without a viable wave");
    for(int i=0;i<6;++i)attack_unit158(int(U217::Zerg_Hydralisk));
    ai.towns[1].defence[int(U217::Zerg_Hydralisk)]=1;
    ai.ai_attack(1);
    need89(ai.towns[1].attackers.size()==6 && ai.ai_attacking(ai.towns[1],guardian),
        "Guardian and idle escorts failed to launch as one wave with one home defender");
    // In a live Greater Spire economy a lone siege flyer and a morph partner
    // stay at home; a full ground group can attack without consuming them.
    zerg217(2);auto& attack=*g_campaign;
    attack_unit158(int(U217::Terran_Command_Center),6,1600);
    attack_unit158(int(U217::Zerg_Greater_Spire));
    auto* guard=attack_unit158(int(U217::Zerg_Guardian));
    auto* source=attack_unit158(int(U217::Zerg_Mutalisk));
    attack.st.current_minerals[1]=300;attack.st.current_gas[1]=400;
    for(int i=0;i<8;++i)attack_unit158(int(U217::Zerg_Hydralisk));
    attack.ai_attack(1,true);
    need89(attack.towns[1].attackers.size()==8 && !attack.ai_attacking_any115(1,guard)
        && !attack.ai_attacking_any115(1,source),"Guardian and its available morph partner left singly");
    attack_unit158(int(U217::Zerg_Guardian));for(int i=0;i<5;++i)attack_unit158(int(U217::Zerg_Hydralisk));
    attack.ai_attack(1,true);
    need89(attack.ai_attacking_any115(1,guard) && attack.ai_attacking_any115(1,source),"Reinforced Guardian wing failed to deploy");
    zerg217(1);auto& old=*g_campaign;old.st.combat_ai217=false;
    attack_unit158(int(U217::Terran_Command_Center),6,1500);
    auto* single=attack_unit158(int(U217::Zerg_Guardian));
    old.towns[1].wave[int(U217::Zerg_Guardian)]=1;old.ai_attack(1);
    need89(old.ai_attacking(old.towns[1],single),"Legacy rule changed imported wave");
}
static void lurker217() {
    zerg217(2);auto& ai=*g_campaign;
    auto* lurker=attack_unit158(int(U217::Zerg_Lurker),1,640);
    auto* zealot=attack_unit158(int(U217::Protoss_Zealot),6,1600);
    const xy start=lurker->position;
    xy close=start+xy(56,0);
    openbw_debug_warp(ai.get_unit_id(zealot).raw_value,close.x,close.y);
    ai.issue_order(zealot,false,ai.get_order_type(Orders::HoldPosition),{});
    ai.issue_order(lurker,false,ai.get_order_type(Orders::Burrowing),{});
    for(int i=0;i<64 && !ai.u_burrowed(lurker);++i)native_step();
    for(int i=0;i<64 && (lurker->order_type->id==Orders::Burrowing||ai.u_iscript_nobrk(lurker));++i)native_step();
    need89(ai.u_burrowed(lurker),"Lurker never burrowed");
    lurker->sprite->visibility_flags|=64;zealot->sprite->visibility_flags|=2;
    ai.st.combat_ai217=false;
    int shot=0;
    for(int i=0;i<180;++i){
        if(lurker->ground_weapon_cooldown>0){shot=lurker->ground_weapon_cooldown;break;}
        zealot->sprite->visibility_flags|=2;
        native_step();
    }
    need89(shot>0,"Lurker never fired a real spine attack before kiting");
    ai.st.combat_ai217=true;
    lurker->detected_flags&=~64u;
    ai.ai_lurkers(1);
    need89(lurker->order_type->id!=Orders::Unburrowing,"Concealed Lurker abandoned ambush");
    for(int i=0;i<48 && lurker->order_type->id!=Orders::Unburrowing;++i){
        lurker->detected_flags|=64; lurker->sprite->visibility_flags|=64; zealot->sprite->visibility_flags|=2;
        ai.ai_lurkers(1);
        if(lurker->order_type->id!=Orders::Unburrowing)native_step();
    }
    if(lurker->order_type->id!=Orders::Unburrowing)
        std::cerr<<"retreat blocked cooldown="<<lurker->ground_weapon_cooldown<<" nobrk="<<ai.u_iscript_nobrk(lurker)<<" distance="<<ai.units_distance(lurker,zealot)<<" order="<<int(lurker->order_type->id)<<" queue="<<std::distance(lurker->order_queue.begin(),lurker->order_queue.end())<<" alive="<<!ai.unit_dying(zealot)<<"\n";
    need89(lurker->order_type->id==Orders::Unburrowing,"Exposed Lurker failed to withdraw after a shot");
    for(int i=0;i<220;++i){native_step();if(i%8==0)ai.ai_lurkers(1);}
    need89(ai.xy_length(lurker->position-start)>=80,"Lurker failed to finish its retreat");
    need89(ai.u_burrowed(lurker),"Lurker never redeployed after withdrawing");
    std::cout<<"Lurker fired then repositioned "<<ai.xy_length(lurker->position-start)<<" pixels\n";
}
int main(int argc,char** argv) {
    try { need89(argc==2,"Pass the core MPQ directory");core89(argv[1]);
        production217();waves217();lurker217();close_game();
        std::cout<<"PASS "<<checks89<<" Zerg production, selection, wave and tactical checks\n";
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
