// Host regression for the retail campaign script interpreter. Requires game archives.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main

static void start221() {
    close_game();
    open_archive(3,"app/src/main/assets/native/weave.scx");
    g_skirmish_expansion=true;
    mp_slot slot{0,race_t::zerg};
    init_game(640,480,0,&slot,1,false,1);
    need89(g_campaign!=nullptr,"scenario runtime missing");
    g_campaign->melee_ai=false;
    g_campaign->threads.clear();
    g_ui->rep_on=false;
    g_ui->competitive=false;
}

static unit_t* place221(UnitTypes type,int owner) {
    const auto* ut=g_ui->get_unit_type(type);
    for (int y=128;y<int(g_ui->game_st.map_height)-128;y+=96) {
        for (int x=128;x<int(g_ui->game_st.map_width)-128;x+=96) {
            const xy pos{x,y};
            if (!g_ui->unit_type_can_fit_at(ut,pos)) continue;
            bool occupied=false;
            for (auto* u:g_ui->find_units(g_ui->square_at(pos,64))) occupied|=!g_ui->unit_dying(u);
            if (!occupied) if (auto* u=g_ui->create_initial_unit(ut,pos,owner)) return u;
        }
    }
    throw std::runtime_error("could not place fixture unit");
}
static void run221(int owner,std::initializer_list<uint8_t> bytes,rect area,int town=0) {
    auto& script=g_campaign->scripts[0];
    script={uint8_t(5+bytes.size()),0,0,0};
    script.insert(script.end(),bytes.begin(),bytes.end());
    script.push_back(36);
    campaign_ai::thread thread{};
    thread.owner=owner; thread.pc=4; thread.script_area197=area; thread.pos=(area.from+area.to)/2;
    thread.town_index=town;
    g_campaign->ai_run(thread);
    need89(thread.done && g_campaign->ai_error.empty(),"script did not complete");
}
static void stock221(int owner,uint32_t script,rect area) {
    if (g_ui->st.locations.empty()) g_ui->st.locations.resize(1);
    g_ui->st.locations[0].area=area;
    g_campaign->threads.clear();
    g_campaign->ai_start(owner,script,1);
    need89(g_campaign->threads.size()==1,"stock script missing from game archives");
    g_campaign->ai_run(g_campaign->threads.front());
    need89(g_campaign->threads.front().done && g_campaign->ai_error.empty(),"stock script did not finish");
}
static void movement221() {
    start221();
    std::cout<<"Testing loaded MvTe / HaHe scripts and unit wandering"<<std::endl;
    const int owner=6;
    auto* dt=place221(UnitTypes::Protoss_Dark_Templar,owner);
    auto* hero=place221(UnitTypes::Hero_Dark_Templar,owner);
    auto* zeratul=place221(UnitTypes::Hero_Zeratul,owner);
    auto* marine=place221(UnitTypes::Terran_Marine,owner);
    auto* other=place221(UnitTypes::Protoss_Dark_Templar,2);
    auto* worker=place221(UnitTypes::Terran_SCV,owner);
    const rect area=g_ui->square_at(marine->position,8);
    const rect far=g_ui->square_at({int(g_ui->game_st.map_width)-96,int(g_ui->game_st.map_height)-96},8);
    auto old_marine=marine->order_type,old_zeratul=zeratul->order_type,old_other=other->order_type;
    stock221(owner,0x65486148u,area); // HaHe
    need89(marine->order_type==old_marine,"Harass Here moved a Marine");
    const xy center=g_campaign->ai_region_center112(g_ui->get_region_at((far.from+far.to)/2)->index);
    g_campaign->towns[owner].attackers.push_back(g_ui->get_unit_id(dt));
    stock221(owner,0x6554764du,far); // MvTe
    for (auto* chosen:{dt,hero})
        need89(chosen->order_type->id==Orders::AtkMoveEP && chosen->order_target.pos==center,"Dark Templar did not move to region center");
    need89(marine->order_type==old_marine && zeratul->order_type==old_zeratul && other->order_type==old_other,"Dark Templar script touched another unit");
    need89(g_campaign->towns[owner].attackers.empty(),"old assault still owns relocated Dark Templar");
    run221(owner,{101},g_ui->square_at(worker->position,16));
    need89(worker->order_type->id==Orders::JunkYardDog && marine->order_type==old_marine,"wander missed worker or leaked outside rectangle");
    g_ui->order_JunkYardDog221(worker);
    need89(worker->spell_cooldown==255 && g_ui->is_in_map_bounds(worker->order_target.pos),"wander did not select timed in-bounds destination");
    g_ui->st.game->retail_parity221=false;
    run221(owner,{90},area);
    need89(marine->order_type->id==Orders::AttackMove,"older recording lost historical Harass Here");
}
static void spells221() {
    start221();
    std::cout<<"Testing scripted casters and save migration"<<std::endl;
    constexpr int p=3;
    auto* ghost=place221(UnitTypes::Terran_Ghost,p);
    auto* hero=place221(UnitTypes::Hero_Sarah_Kerrigan,p);
    auto* silo=place221(UnitTypes::Terran_Nuclear_Silo,p);
    auto* corsair=place221(UnitTypes::Protoss_Corsair,p);
    auto* arbiter=place221(UnitTypes::Protoss_Arbiter,p);
    const rect area=g_ui->square_at(ghost->position,8);
    auto initial=ghost->order_type;
    g_ui->st.current_frame=16*300;
    g_campaign->scenario_paused_frames=16*30;
    g_campaign->extra_towns[p].emplace_back();
    run221(p,{45,2,102},area,1);
    need89(ghost->order_type==initial && g_campaign->last_nuke_seconds221[p]==271 && !g_campaign->last_nuke_seconds221[2],"Fake Nuke touched Ghost/other player or used simulation ticks");
    need89(g_campaign->towns[p].nuke_rate==2 && !g_campaign->ai_nuke_interval_ready221(p),"fake nuke did not postpone automatic launch");
    g_ui->st.current_frame+=120*16;
    need89(!g_campaign->ai_nuke_interval_ready221(p),"automatic launch allowed one second early");
    g_ui->st.current_frame+=16;
    need89(g_campaign->ai_nuke_interval_ready221(p),"automatic launch blocked at exact interval");
    run221(p,{89,109,64,0,128,0},area);
    need89(ghost->order_type==initial,"nuclear command moved Ghost without ready missile");
    run221(p,{107},area);
    need89(silo->building.silo.nuke && g_campaign->has_ready_nuke(p),"create_nuke failed to stock a real ready missile");
    run221(p,{102},area);
    need89(g_campaign->has_ready_nuke(p) && ghost->order_type==initial,"fake launch spent missile or ordered a Ghost");
    auto before_save=g_campaign->last_nuke_seconds221;
    auto saved=save_game();
    need89(saved.at(8)>=36,"snapshot predates saved nuclear launch timing");
    g_campaign->last_nuke_seconds221={};
    restore_game(saved);
    need89(g_campaign->last_nuke_seconds221==before_save,"reload lost player nuclear timestamps");
    ghost=find89(UnitTypes::Terran_Ghost,p);hero=find89(UnitTypes::Hero_Sarah_Kerrigan,p);
    corsair=find89(UnitTypes::Protoss_Corsair,p);arbiter=find89(UnitTypes::Protoss_Arbiter,p);
    g_ui->set_unit_order(ghost,g_ui->get_order_type(Orders::Move),area.from);
    auto hero_order=hero->order_type;
    run221(p,{109,64,0,128,0},area);
    need89(hero->order_type==hero_order && ghost->order_type->id==Orders::Move,"busy Ghost/hero conscripted by script");
    g_ui->set_unit_order(ghost,g_ui->get_order_type(Orders::Guard));
    run221(p,{109,64,0,128,0},area);
    need89(ghost->order_type->id==Orders::NukePaint && ghost->order_target.pos==xy{64,128},"explicit nuke_pos blocked by fake nuke or ignored its coordinates");
    if (arbiter->order_type->id==Orders::InitializeArbiter) g_ui->execute_main_order(arbiter);
    for(auto* u:{corsair,arbiter}){g_ui->set_unit_order(u,g_ui->get_order_type(Orders::Guard));u->energy=0_fp8;}
    run221(p,{103,104},area);
    need89(corsair->order_type->id==Orders::Guard && arbiter->order_type->id==Orders::Guard,"low-energy scripted caster was moved");
    for(auto* u:{corsair,arbiter})u->energy=fp8::integer(250);
    run221(p,{103,104},area);
    need89(corsair->order_type->id==Orders::CastDisruptionWeb && arbiter->order_type->id==Orders::CastRecall,"eligible spell caster was ignored");
    auto* second_ghost=place221(UnitTypes::Terran_Ghost,p);
    auto second_order=second_ghost->order_type;
    run221(p,{109,22,0,44,0},area);
    need89(second_ghost->order_type==second_order,"two scripted Ghosts reserved one missile");
    auto* enemy=place221(UnitTypes::Terran_Battlecruiser,5);
    g_ui->st.alliances[p][5]=0;
    g_ui->set_unit_order(second_ghost,g_ui->get_order_type(Orders::Move),area.from);
    g_ui->set_unit_order(ghost,g_ui->get_order_type(Orders::Guard));
    run221(p,{89},g_ui->square_at(enemy->position,24));
    need89(ghost->order_type->id==Orders::NukePaint && ghost->order_target.unit==enemy,"nuke_location missed enemy in authored rectangle");
    std::vector<uint8_t> older;
    native_save::Codec writer(false,older,g_ui->st);
    writer.version=35;
    native_save::header(writer,*g_ui,g_campaign);
    native_save::HostState host;
    writer.io(host); writer.world(); writer.presentation(*g_ui,g_campaign);
    uint64_t checksum=native_save::hash(older);
    writer.io(checksum);
    restore_game(older);
    need89(g_campaign->last_nuke_seconds221==std::array<uint32_t,8>{},"older save did not migrate timers to zero");
}
static void reservations221() {
    start221();
    std::cout<<"Testing concurrent missile reservations"<<std::endl;
    constexpr int owner=2;
    const rect area=g_ui->square_at({1024,1024},24);
    auto* first=place221(UnitTypes::Terran_Ghost,owner);
    auto* second=place221(UnitTypes::Terran_Ghost,owner);
    auto* silo=place221(UnitTypes::Terran_Nuclear_Silo,owner);
    g_ui->set_unit_order(second,g_ui->get_order_type(Orders::Move),area.from);
    run221(owner,{107,109,0,4,0,4},area);
    need89(first->order_type->id==Orders::NukePaint && silo->building.silo.nuke->connected_unit==first,"initial scripted reservation missing");
    g_ui->set_unit_order(first,g_ui->get_order_type(Orders::Move),area.to);
    g_ui->set_unit_order(second,g_ui->get_order_type(Orders::Guard));
    run221(owner,{109,0,4,0,4},area);
    need89(silo->building.silo.nuke->connected_unit==second,"interrupted Ghost blocked reassignment");
    g_ui->set_unit_owner(second,6,false);
    g_ui->set_unit_order(first,g_ui->get_order_type(Orders::Guard));
    run221(owner,{109,0,4,0,4},area);
    need89(silo->building.silo.nuke->connected_unit==first,"transferred Ghost blocked its former owner's missile");
    auto* third=place221(UnitTypes::Terran_Ghost,owner);
    g_ui->kill_unit(first);
    run221(owner,{109,0,4,0,4},area);
    need89(silo->building.silo.nuke->connected_unit==third,"dying Ghost blocked reassignment");
    g_ui->order_Die(first);
    auto* next_silo=place221(UnitTypes::Terran_Nuclear_Silo,owner);
    auto* last=place221(UnitTypes::Terran_Ghost,owner);
    run221(owner,{107,109,0,4,0,4},area);
    need89(next_silo->building.silo.nuke->connected_unit==last && silo->building.silo.nuke->connected_unit==third,"independent Ghosts failed to reserve different missiles");
    auto* observer=place221(UnitTypes::Hero_Alexei_Stukov,owner);
    need89(g_campaign->ai_available_silo221(observer)==nullptr,"active spotters did not exclude a competing Ghost hero");
    // The newer silo is first in the owner's list. The older spotter fires
    // first and takes that missile, including when another Ghost reserved it.
    auto* pending=next_silo->building.silo.nuke;
    g_ui->set_unit_order(third,g_ui->get_order_type(Orders::CastNuclearStrike),third->position);
    g_ui->order_CastNuclearStrike(third);
    need89(!next_silo->building.silo.nuke && third->connected_unit==pending && pending->connected_unit==third,"actual launch did not take first ready missile");
    need89(g_campaign->ai_available_silo221(observer)==silo,"already launched Ghost blocked the remaining missile");
}
int main(int argc,char** argv) {
    try {
        if(argc!=2)throw std::runtime_error("usage: native_campaign_parity221 GAME_ARCHIVE_DIRECTORY");
        core89(argv[1]);
        movement221(); spells221(); reservations221(); close_game();
        std::cout<<"PASS campaign AI script parity ("<<checks89<<" checks)\n";
        return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<"\n"; return 1;}
}
