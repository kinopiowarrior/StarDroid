// Exercise the real skirmish attack scheduler, imported bytecode interpreter and save codec.
#define main integration_main
#include "native_ums_integration89.cpp"
#undef main
#include "native_ai_attack158.h"

static void initialize207(int level) {
    attack_init158();
    g_campaign->melee_ai_level = level;
    attack_unit158(int(UnitTypes::Terran_Command_Center), 6, 1500);
    for (int i = 0; i < 7; ++i) attack_unit158(int(UnitTypes::Terran_Marine));
    g_campaign->towns[1].wave[int(UnitTypes::Terran_Marine)] = 2;
    g_campaign->ai_clock = 100;
}

static void launches207() {
    initialize207(1);
    auto& ai = *g_campaign;
    ai.ai_attack(1);
    need89(ai.towns[1].attackers.size() == 2, "Opening wave must launch at its original strength");
    ai.extra_towns[1].emplace_back();
    ai.extra_towns[1].back().center = ai.towns[1].center;
    ai.ai_clock = 2400;
    size_t opening = ai.towns[1].attackers.size();
    ai.ai_attack(1, true);
    need89(ai.towns[1].attackers.size() == opening, "Reserve sweep launched during the gap");
    {
        campaign_ai::town_scope expansion(ai, 1, 1);
        ai.ai_attack(1, true);
        need89(ai.extra_towns[1][0].attackers.empty(), "Expansion bypassed its owner's cooldown");
    }
    ai.ai_clock = 3699;
    ai.ai_attack(1);
    need89(ai.towns[1].attacks == 1 && ai.regroup_remaining207(1) == 1, "Last regroup frame");
    auto saved = save_game();
    auto hash = sync89();
    restore_game(saved);
    need89(g_campaign->regroup_remaining207(1) == 1 && sync89() == hash, "Saved cooldown or sync changed");
    auto script = attack_code158({14,36});
    g_campaign->ai_run(script);
    need89(!script.done && script.pc == 4 && script.wake == 3700, "Waiting script lost its wave");
    ++g_campaign->ai_clock;
    g_campaign->ai_run(script);
    need89(script.done && g_campaign->towns[1].attackers.size() == opening + 2, "Next wave didn't leave together");
    need89(g_campaign->towns[1].attacks == 2 && g_campaign->regroup_remaining207(1) == 3600,
           "New cooldown starts only on successful launch");
    auto& a = *g_campaign;
    a.ai_clock += 3600;
    a.towns[1].wave.fill(0);
    a.ai_attack(1);
    need89(a.regroup_remaining207(1) == 0, "Empty wave consumed launch permission");
}

static void defense207() {
    initialize207(1);
    auto& ai = *g_campaign;
    ai.base_defence_enabled = true;
    ai.ai_attack(1);
    ai.ai_clock += 24;
    auto* base = attack_unit158(int(UnitTypes::Terran_Supply_Depot), 1, 512);
    auto* raider = attack_unit158(int(UnitTypes::Terran_Marine), 6, 512);
    openbw_debug_warp(ai.get_unit_id(raider).raw_value, base->position.x + 80, base->position.y);
    raider->sprite->visibility_flags = 255;
    ai.on_scenario_attack(base, raider);
    ai.ai_defend(1);
    bool responded = false;
    for (const auto& region : ai.defence_regions97[1]) {
        for (auto id : region.defenders) {
            const auto* unit = ai.get_unit(id);
            if (unit && unit->order_type->id == Orders::AttackMove) responded = true;
        }
    }
    need89(responded && ai.towns[1].attacks == 1 && ai.regroup_remaining207(1) == 3576,
           "Base garrison must respond during offensive regroup");
}

static void save_compatibility217(unsigned version) {
    initialize207(1);
    auto& ai = *g_campaign;
    need89(ai.st.combat_ai217, "Fresh skirmish did not enable the current AI");
    ai.ai_attack(1);
    ai.ai_clock += 24;
    std::vector<uint8_t> snapshot;
    native_save::HostState host;
    host.bot_slot = custom_bot_slot;
    native_save::Codec codec(false, snapshot, ai.st);
    codec.version = version;
    native_save::header(codec, ai, g_campaign);
    codec.io(host);
    codec.world();
    codec.presentation(ai, g_campaign);
    auto checksum = native_save::hash(snapshot);
    codec.io(checksum);
    restore_game(snapshot);
    need89(ai.st.combat_ai217 == (version >= 35), "Load selected the wrong combat AI");
    need89(ai.st.normal_waves207 == (version >= 34), "Load selected the wrong wave cadence");
    if (version < 34) {
        need89(ai.regroup_remaining207(1) == 0, "Legacy save adopted new cadence");
        ai.ai_attack(1);
        need89(ai.towns[1].attackers.size() == 4, "Previous save must be able to launch immediately");
    }
    auto updated = save_game();
    restore_game(updated);
    need89(ai.st.normal_waves207 == (version >= 34) && ai.st.combat_ai217 == (version >= 35),
        "Re-saving a match lost its rule set");
}

static void replay_compatibility217(unsigned engine) {
    close_game();
    open_archive(3, "app/src/main/assets/native/weave.scx");
    int races[] = {1,1,1,1,1,1,1,1};
    int controllers[] = {1,2,0,0,0,0,0,0};
    configured_init(640,480,0,races,controllers,1,true,false,false);
    need89(g_campaign && g_campaign->paced_normal207(), "Fresh Normal match must select new rules");
    const auto current_hash = sync89();
    g_campaign->st.combat_ai217 = false;
    need89(sync89() != current_hash, "Different combat AI rules produced the same peer hash");
    g_campaign->st.combat_ai217 = engine >= 217;
    g_campaign->st.normal_waves207 = engine >= 207;
    std::vector<uint64_t> hashes{sync89()};
    for (int i = 0; i < 48; ++i) {
        native_step();
        hashes.push_back(sync89());
    }
    auto bytes = native_replay::save();
    auto rep = native_replay::parse(bytes.data(),bytes.size());
    need89(rep.rules.engine == 217 && rep.rules.difficulty == 1, "Fresh Normal replay label");
    if (engine != native_replay::ENGINE) {
        // The three writer versions share a footer layout. The saved world
        // above already ran the selected historical simulation policy.
        bytes[rep.classicSize + sizeof(native_replay::MAGIC)] = uint8_t(engine);
        auto checksum = native_save::hash_bytes(bytes.data(),bytes.size()-8);
        for (unsigned i = 0; i < 8; ++i) bytes[bytes.size()-8+i] = uint8_t(checksum >> (8*i));
    }
    native_replay::open(bytes.data(),bytes.size());
    need89(g_campaign && g_campaign->paced_normal207() == (engine >= 207)
        && g_campaign->st.combat_ai217 == (engine >= 217), "Replay AI rules disagree with recording");
    for (size_t frame = 0; frame < hashes.size(); ++frame) {
        if (frame) native_step();
        need89(sync89() == hashes[frame], "Recorded rollout and replay diverged");
    }
}

static void composition207(int difficulty, bool current, bool melee) {
    initialize207(difficulty);
    auto& ai = *g_campaign;
    ai.st.normal_waves207 = current;
    ai.melee_ai = melee;
    ai.towns[1].wave.fill(0);
    auto script = attack_code158({12,3,32,0,12,3,32,0,36});
    ai.ai_run(script);
    const bool paced = current && melee && difficulty == 1;
    need89(ai.towns[1].wave[32] == (paced ? 2 : 6), "Firebat quota or legacy profile changed");
    need89(ai.towns[1].wave[0] == (paced ? 4 : 0), "Replacement Marines must keep wave size");
    ai.ai_clock = 7000;
    a_vector<campaign_ai::request> req;
    ai.ai_terran_normal_requests140(1,req);
    int firebats = 0;
    for (const auto& r : req) if (r.type == 32) firebats = r.amount;
    need89(firebats == (!melee || difficulty != 1 ? 0 : current ? 2 : 4), "Supplemental Firebat quota");
    if (melee && difficulty != 3 && !paced) {
        ai.towns[1].wave[0] = 2;
        ai.ai_attack(1);
        ++ai.ai_clock;
        ai.ai_attack(1);
        need89(ai.towns[1].attackers.size() == 4, "Other difficulties and legacy launches remain immediate");
    }
}

int main(int argc, char** argv) {
    try {
        need89(argc == 2, "Expected caller-owned core data directory");
        core89(argv[1]);
        launches207();
        composition207(0,true,true);
        composition207(1,true,true);
        composition207(2,true,true);
        composition207(3,true,true);
        composition207(1,false,true);
        composition207(1,true,false);
        defense207();
        for (unsigned version : {33u,34u,35u}) save_compatibility217(version);
        for (unsigned engine : {200u,207u,217u}) replay_compatibility217(engine);
        close_game();
        std::cout << "PASS Normal waves and defenses, save schemas 33/34/35, replay engines 200/207/217 and multiplayer consistency\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL " << e.what() << "\n";
        return 1;
    }
}
