// Exercise the live selection handler, original sound data and native replay validation.
#define main selection_voice148_main
#include "native_selection_voice148.cpp"
#undef main

static void check_status_table() {
    auto& game = *g_ui;
    for (int id = 0; id < int(U::None); ++id) {
        unit_t probe{};
        probe.unit_type = game.get_unit_type(U(id));
        probe.hp = probe.unit_type->hitpoints;
        for (bool completed : {false, true}) {
            probe.status_flags = completed ? unit_t::status_flag_completed : 0;
            for (int reason = 0; reason < 4; ++reason) {
                game.u_set_status_flag(&probe, unit_t::status_flag_disabled, reason == 0);
                probe.lockdown_timer = reason == 1;
                probe.maelstrom_timer = reason == 2;
                probe.stasis_timer = reason == 3;
                const unsigned flags=probe.unit_type->group_flags;
                const int alarm=(flags&1)?114:(flags&4)?116:(flags&2)?115:118;
                int expected = completed && game.ut_building(&probe) ? alarm : 15;
                need(game.selection_status_sound(&probe) == expected, "A disabled unit has the wrong selection sound");
            }
        }
    }
    for (U id : {U::Terran_Command_Center, U::Protoss_Nexus, U::Zerg_Hatchery}) {
        unit_t probe{};
        probe.unit_type = game.get_unit_type(id);
        probe.status_flags = unit_t::status_flag_completed;
        probe.shield_points = fp8::integer(500);
        for (int health : {20,33,34,50,66,67,100}) {
            int max = probe.unit_type->hitpoints.integer_part();
            probe.hp = fp8::integer((max * health + 99)/100);
            int expected = health > 66 || id == U::Zerg_Hatchery ? -1 :
                (health <= 33 && id == U::Terran_Command_Center ? 403 : 18);
            need(game.selection_status_sound(&probe) == expected, "Wrong fire threshold");
            probe.stasis_timer = 5;
            if (expected < 0) expected = 114 + int(game.unit_race(&probe));
            need(game.selection_status_sound(&probe) == expected, "Damaged/disabled precedence differs");
            probe.stasis_timer = 0;
        }
    }
}

static unit_t* fixture(U type, int owner) {
    for (auto* u : ptr(g_ui->st.player_units[owner]))
        if (g_ui->unit_is(u, type)) return u;
    throw std::runtime_error("Missing fixture unit " + std::to_string(int(type)));
}

static int effects_at(xy point) {
    int count = 0;
    for (auto& thing : g_ui->st.active_thingies) {
        auto* s = thing.sprite;
        if (s && s->sprite_type->id == SpriteTypes::SPRITEID_Nuke_Hit && s->position == point) {
            need(s->elevation_level == 4 && s->owner == 0, "Wrong critter explosion sprite layer/owner");
            ++count;
        }
    }
    return count;
}

static void test_sounds() {
    auto* soldier = fixture(U::Terran_Marine, 0);
    begin();
    soldier->stasis_timer = 5;
    need(select(soldier,3) == 15, "Disabled Marine voice did not switch to Button.wav");
    soldier->stasis_timer = 0;
    begin();
    need(normal(select(soldier,3), soldier), "Recovered Marine did not regain its voice");
    auto* center = fixture(U::Terran_Command_Center, 0);
    const fp8 original = center->hp;
    for (auto pair : {std::make_pair(50,18),std::make_pair(20,403)}) {
        center->hp = fp8::integer(center->unit_type->hitpoints.integer_part()*pair.first/100);
        begin();
        need(select(center,3) == pair.second, "Building damage sound missing from native mixer");
        mix_selected(pair.second);
    }
    center->hp = original;
    auto* resource = fixture(U::Resource_Mineral_Field,11);
    begin();
    if (resource->unit_type->first_what_sound > 0)
        need(normal(select(resource,3),resource), "Neutral mineral selection did not use its original voice");
}

static void click(unit_t* u, int gap=750) {
    silence();
    g_ui->last_selection_ack = std::chrono::steady_clock::now() - std::chrono::milliseconds(gap);
    g_ui->current_selection_clear();
    g_ui->current_selection_add(u);
    g_ui->on_selection(false);
}

static void initialize(const char* map, bool network=false) {
    open_archive(3,map);
    int races[8]={0,1,1,1,1,1,1,1},slots[8]={1,2,0,0,0,0,0,0};
    configured_init(640,480,0,races,slots,0,true,false,network,nullptr,false,false,true);
    g_ui->fog_player=-1;
}

static constexpr U species[] = {U::Critter_Rhynadon,U::Critter_Bengalaas,U::Critter_Scantid,
                                U::Critter_Kakaru,U::Critter_Ragnasaur,U::Critter_Ursadon};

int main(int argc, char** argv) {
    try {
        need(argc == 5, "Usage: selection-sound221 STAR BROOD PATCH FIXTURE");
        for (int i=1;i<=3;++i) open_archive(i-1,argv[i]);
        initialize(argv[4],true);
        auto* critter = fixture(species[0],11);
        begin();
        for(int i=0;i<23;++i) click(critter);
        need(g_ui->network_scenario && !g_ui->unit_dying(critter), "Multiplayer UI killed critter");
        const uint8_t invalid_packet[] = {5,0,217,1,0,0,0};
        bool rejected=false;
        try{net_validate(invalid_packet,sizeof(invalid_packet));}catch(const std::runtime_error&){rejected=true;}
        need(rejected, "Network packet accepted an offline replay event");
        close_game();
        initialize(argv[4]);
        check_status_table();
        test_sounds();
        auto& game=*g_ui;
        auto* marine=fixture(U::Terran_Marine,0);
        const auto marine_hp=marine->hp;
        auto* enemy=fixture(U::Critter_Ursadon,1);
        begin();
        for(int i=0;i<18;++i)click(enemy);
        need(!game.unit_dying(enemy),"Enemy-owned critter was killed by inspection");
        auto* first=fixture(species[0],11);
        begin();
        click(first);
        for(int i=0;i<20;++i)click(first,0);
        need(game.ack_count==1,"Debounced clicks advanced critter counter");
        for(int i=0;i<11;++i)click(first);
        click(first,5500);
        need(!game.unit_dying(first)&&game.ack_count==13,"Waiting incorrectly reset the same critter's click history");
        click(fixture(species[1],11));click(first);
        need(game.ack_count==1,"Switching critters did not reset count");
        std::vector<unit_id_32> dead;
        for(auto type:species){
            auto* animal=fixture(type,11);
            auto pos=animal->sprite->position;
            dead.push_back(game.get_unit_id_32(animal));
            begin();
            for(int i=0;i<13;++i)click(animal);
            need(!game.unit_dying(animal)&&effects_at(pos)==0&&game.ack_count==13,"Early explosion or missing critter feedback");
            click(animal);
            need(game.unit_dying(animal)&&effects_at(pos)==1,"Fourteenth accepted selection did not create explosion");
        }
        need(marine->hp==marine_hp,"Critter explosion dealt splash damage");
        game.state_functions::next_frame();
        auto expected_checksum=bwgame::sim_checksum(game.st);
        auto replay=native_replay::save();
        need(!replay.empty(),"Failed to record offline critter selection");
        auto parsed=native_replay::parse(replay.data(),replay.size());
        unsigned events=0;
        native_replay::walk_validated_actions197(parsed,[](size_t){},[&](size_t at,size_t){events+=parsed.actions[at+1]==217;});
        need(events==6,"Unexpected number of recorded critter events");
        for(int invalid_rule=0;invalid_rule<4;++invalid_rule){
            auto invalid=parsed;
            if(invalid_rule==0)invalid.rules.network=true;
            if(invalid_rule==1)invalid.rules.present=false;
            if(invalid_rule==2)invalid.rules.engine=220;
            if(invalid_rule==3)invalid.rules.observer159=true;
            rejected=false;
            try{native_replay::validate_actions(invalid);}catch(const std::runtime_error&){rejected=true;}
            need(rejected,"Playback accepted an offline event for an incompatible recording");
        }
        native_replay::open(replay.data(),replay.size());
        auto* seen=g_ui->get_unit(dead.front());
        need(seen&&!g_ui->unit_dying(seen),"Replay did not restore initial critter");
        begin();
        for(int i=0;i<16;++i)click(seen);
        need(!g_ui->unit_dying(seen),"Spectator inspection killed critter");
        native_replay::advance();
        for(auto id:dead){
            auto* u=g_ui->get_unit(id);
            need(!u||g_ui->unit_dying(u),"Playback did not reproduce recorded death");
        }
        need(bwgame::sim_checksum(g_ui->st)==expected_checksum,"Replay diverged from live critter events");
        close_game();
        std::cout<<"PASS "<<checks<<" checks, full DAT status table, original WAVs, six species, multiplayer and replay\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
