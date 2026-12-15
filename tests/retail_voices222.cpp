// Exercise the retail notification, order, click and death paths with the original WAVs.
#define main selection_voice148_main
#include "native_selection_voice148.cpp"
#undef main

static unit_t* find_unit(U type, int owner = 0) {
    for (auto* u : ptr(g_ui->st.player_units[owner]))
        if (g_ui->unit_is(u, type)) return u;
    throw std::runtime_error("Missing fixture unit " + std::to_string(int(type)));
}

static void test_geyser(U worker_type, U building_type) {
    auto& g = *g_ui;
    auto* worker = find_unit(worker_type);
    auto* building = find_unit(building_type);
    for (int initial : {0, 7, 8, 12, 15, 16, 24}) {
        g.set_unit_resources(building, initial);
        silence();
        const auto sequence = g.error_seq;
        g.unit_gather_resources_from(worker, building);
        bool notice = initial >= 8 && initial < 16;
        need(g.error_seq == sequence + int(notice), "Wrong depletion threshold");
        need(active_sound() == (notice ? 20 : -1), "Wrong gas warning in mixer");
        need(building->building.resource.resource_count == std::max(0,initial-8), "Gas amount changed");
        need(worker->worker.resources_carried == (initial < 8 ? 2 : 8), "Harvest yield changed");
        if (notice) need(g.error_text == g.stat_name(874), "Wrong localized gas warning");
    }
}

static void test_status_audience() {
    auto& g=*g_ui;
    auto sequence=g.error_seq;
    silence();
    g.on_geyser_depleted(1);
    g.spectator=true;
    g.on_geyser_depleted(0);
    g.spectator=false;
    g.playback100.active=true;
    g.on_geyser_depleted(0);
    g.playback100.active=false;
    need(g.error_seq==sequence && active_sound()<0, "Another player's gas notification leaked");
    auto volume=g.global_volume;
    g.global_volume=0;
    g.on_geyser_depleted(0);
    g.global_volume=volume;
    need(g.error_seq==sequence+1 && active_sound()<0, "Muting sound lost the gas message");
}

static void test_orders(unit_t* m) {
    auto& g=*g_ui;
    for (int reason=0;reason<5;++reason) {
        begin();
        select(m,0);
        m->stasis_timer=reason==1;
        m->lockdown_timer=reason==2;
        m->maelstrom_timer=reason==3;
        g.u_set_status_flag(m,unit_t::status_flag_disabled,reason==4);
        silence();
        command(37,800,800,1,0);  // Android minimap right order.
        int yes=active_sound();
        if (reason==0) need(yes>=m->unit_type->first_yes_sound && yes<=m->unit_type->last_yes_sound,"Enabled order voice missing");
        else need(yes<0,"Disabled unit said yes");
        need(!g.ack_unit.raw_value && !g.ack_count,"Order retained a selection sequence");
        m->stasis_timer=m->lockdown_timer=m->maelstrom_timer=0;
        g.u_unset_status_flag(m,unit_t::status_flag_disabled);
    }
    // DAT-authored unit voices, including heroes, use the same disabled state.
    for (int id=0;id<int(U::None);++id) {
        unit_t probe{};
        probe.unit_type=g.get_unit_type(U(id));
        probe.owner=g.my_player;
        probe.maelstrom_timer=8;
        silence();
        g.play_order_ack(&probe);
        need(active_sound()<0,"A disabled unit type emitted an order voice");
    }
}

static void test_sequences(unit_t* m) {
    for (int route=0;route<3;++route) {
        begin();
        for (int i=0;i<4;++i) need(normal(select(m,route),m),"Normal response missing");
        int first=m->unit_type->first_pissed_sound,last=m->unit_type->last_pissed_sound;
        for (int angry=first;angry<=last;++angry)
            need(select(m,route,60000)==angry,"Idle time lost or reordered an annoyed line");
        for (int i=0;i<4;++i) need(normal(select(m,route),m),"Wrong number of normal lines between annoyed cycles");
        need(select(m,route)==first,"An extra ordinary line appeared after the cycle");
        silence();
        command(37,800,800,1,0);
        need(normal(select(m,route,0),m),"Order did not immediately reset the same-unit click sequence");
    }
}

static thingy_t* newest_smoke(int& count) {
    count=0;
    thingy_t* result=nullptr;
    for (auto& effect:g_ui->st.active_thingies)
        if (effect.sprite && effect.sprite->sprite_type->id==SpriteTypes::SPRITEID_Hallucination_Death1) {
            ++count;
            if (!result) result=&effect;
        }
    return result;
}

static void test_hallucinations(unit_t* marine) {
    auto& g=*g_ui;
    for (int variant=0;variant<4;++variant) {
        bool hidden=variant!=0, legacy=variant==3;
        g.st.game->retail_parity222=!legacy;
        auto* original=variant==2?find_unit(U::Protoss_Probe):marine;
        auto* copy=g.create_hallucination(original,0);
        need(copy!=nullptr,"Could not create hallucination");
        g.show_unit(copy);
        if (variant==1 || variant==3) {
            auto* ship=g.create_initial_unit(g.get_unit_type(U::Terran_Dropship),xy(722,705),0);
            need(ship && g.unit_can_load_target(ship,copy),"Could not load hallucination");
            g.unit_load_target(ship,copy);
            g.kill_unit(ship);
            g.order_Die(ship);
        } else {
            if (variant==2) g.hide_unit(copy); // Remove Unit hides the subject before trigger_kill_unit.
            g.trigger_kill_unit(copy);
        }
        need(g.unit_dying(copy) && g.us_hidden(copy)==hidden,"Hallucination fixture state differs");
        if (!hidden) g.set_sprite_visibility(copy->sprite,0x45);
        int before=0,after=0;
        newest_smoke(before);
        silence();
        g.order_Die(copy);
        auto* smoke=newest_smoke(after);
        const bool feedback=!hidden || legacy;
        need(after==before+int(feedback),"Wrong number of hallucination smoke sprites");
        need(active_sound()==(feedback?619:-1),"Wrong hallucination death audio");
        if (!hidden) need(smoke && smoke->sprite->visibility_flags==0x45,"Smoke visibility differs from original unit");
    }
    g.st.game->retail_parity222=true;
}

int main(int argc,char** argv) {
    try {
        need(argc==5,"Usage: retail-voices222 STAR BROOD PATCH FIXTURE");
        for (int i=1;i<=4;++i) open_archive(i-1,argv[i]);
        int races[8]={1,1,1,1,1,1,1,1},slots[8]={1,2,0,0,0,0,0,0};
        configured_init(640,480,0,races,slots,0,true,false,false,nullptr,false,false,true);
        g_ui->fog_player=-1;g_ui->screen_pos=xy(512,512);g_ui->host_controls_edge_scroll=true;
        test_geyser(U::Terran_SCV,U::Terran_Refinery);
        test_geyser(U::Protoss_Probe,U::Protoss_Assimilator);
        test_geyser(U::Zerg_Drone,U::Zerg_Extractor);
        test_status_audience();
        auto* m=find_unit(U::Terran_Marine);
        test_orders(m);
        test_sequences(m);
        test_hallucinations(m);
        close_game();
        std::cout<<"PASS "<<checks<<" checks for gas, order acknowledgments, selection and hallucination deaths\n";
        return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
