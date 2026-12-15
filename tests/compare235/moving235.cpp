// Moving mission item and flag tests. Reuse the network and map fixtures
// from the existing regression suite. Check the current stored item state.
#define main legacy_mission_item_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE == 235, "This test checks the 235 rules");
static unsigned checks105 = 0, replayFrames105 = 0, saveFrames105 = 0;
static void need105(bool b, const char *why) {
    ++checks105;
    need89(b, why);
}
static void load105(const std::string &file, int viewer = 0, unsigned timing = 1) {
    close_game();
    open_archive(3, file);
    int races[8] = {1, 1, 1, 1, 1, 1, 1, 1}, controllers[8] = {1, 1, 0, 0, 0, 0, 0, 0};
    configured_init(640, 480, viewer, races, controllers, 0, true, false, true, nullptr, false, false,
                    true, nullptr, nullptr, 0, timing, 24);
}
static void turn105(const std::array<std::vector<uint8_t>, 8> &cmds = {},
                    std::vector<uint64_t> *hashes = nullptr) {
    net_apply_all(cmds);
    for (unsigned i = 0; i < 4; ++i) {
        net_step();
        if (hashes)
            hashes->push_back(sync89());
    }
}
static void run105(unsigned n) {
    need105(n % 4 == 0, "Test frame boundary");
    while (n) {
        turn105();
        n -= 4;
    }
}
static std::vector<uint8_t> move105(unit_t *u, xy to) {
    a_vector<uint8_t> out;
    bw_cmd c(out);
    uint32_t id = g_ui->get_unit_id(u).raw_value;
    c.select(&id, 1);
    c.order(Orders::Move, to, 0, false);
    return {out.begin(), out.end()};
}
static std::vector<uint64_t> replay105(const std::string &file, int viewer, unsigned timing) {
    load105(file, viewer, timing);
    std::vector<uint64_t> hashes;
    std::vector<uint8_t> saved;
    unsigned savedFrame = 0;
    bool seenCarry = false, seenCapture = false;
    for (unsigned frame = 0; frame < 11000; frame += 4) {
        std::array<std::vector<uint8_t>, 8> cmd;
        auto *worker = find89(UnitTypes::Terran_SCV, 0);
        if (frame == 9624)
            cmd[0] = move105(worker, xy(768, 256));
        if (frame >= 9624 && worker->worker.powerup && !seenCarry) {
            seenCarry = true;
            cmd[0] = move105(worker, xy(256, 256));
            saved = net_save();
            savedFrame = frame;
        }
        turn105(cmd, &hashes);
        if (seenCarry && !worker->worker.powerup && count89(UnitTypes::Powerup_Flag, 1) == 0)
            seenCapture = true;
    }
    need105(seenCarry && seenCapture, "Real moving worker never completed flag pickup/capture");
    need105(count89(UnitTypes::Powerup_Flag, 0) == 1 && count89(UnitTypes::Powerup_Flag, 1) == 0,
            "Capture removed wrong flag or respawned a captured flag");
    need105(g_campaign->scores[0][7] == 1, "Authored UMS score did not observe real flag capture");
    auto final = world_bytes89();
    auto replay = native_replay::save();
    net_restore(saved);
    auto *worker = find89(UnitTypes::Terran_SCV, 0);
    std::array<std::vector<uint8_t>, 8> back;
    back[0] = move105(worker, xy(256, 256));
    turn105(back);
    saveFrames105 += 4;
    for (unsigned frame = savedFrame + 4; frame < 11000; frame += 4) {
        turn105();
        saveFrames105 += 4;
    }
    compare_world89(final, "Capture continuation changed across save/restore");
    native_replay::open(replay.data(), replay.size());
    for (unsigned frame = 0; frame < 11000; ++frame) {
        native_step();
        need105(sync89() == hashes[frame], "CTF replay frame hash differs");
        ++replayFrames105;
    }
    compare_world89(final, "CTF replay final world differs");
    std::cout
        << "PASS ordinary movement pickup/capture, 11000-frame replay, saved carry continuation viewer="
        << viewer << " timing=" << timing << "\n";
    return hashes;
}
static std::vector<uint64_t> powerup_route111(const std::string &file, int kind, int viewer,
                                              unsigned timing) {
    load105(file, viewer, timing);
    auto &c = *g_campaign;
    auto *worker = find89(UnitTypes::Terran_SCV, 0);
    auto type = UnitTypes(kind);
    auto *item = find89(type, 0);
    need105(worker && item, "Powerup fixture lacks worker/item");
    need105(c.campaign_carryable_powerup(item), "Map object kind is not admitted for ordinary pickup");
    std::vector<uint64_t> hashes;
    std::vector<uint8_t> saved;
    unsigned saveFrame = 0;
    bool carried = false;
    for (unsigned frame = 0; frame < 720; frame += 4) {
        std::array<std::vector<uint8_t>, 8> cmd;
        if (frame == 0)
            cmd[0] = move105(worker, xy(768, 512));
        if (worker->worker.powerup && !carried) {
            carried = true;
            need105(worker->worker.powerup == item && worker->carrying_flags == 4 && c.us_hidden(item),
                    "Ordinary movement picked the wrong cargo state");
            saved = net_save();
            saveFrame = frame;
            cmd[0] = move105(worker, xy(1100, 768));
        }
        turn105(cmd, &hashes);
    }
    need105(carried && worker->worker.powerup == item,
            "Worker did not pick up/retain authored map object");
    need105(c.st.current_minerals[0] == 0 && c.st.current_gas[0] == 0,
            "Cargo artwork incorrectly awarded resources");
    // The world item stays hidden. The carried image follows the worker.
    const auto expected = ImageTypes(kind == 128 ? 958 : kind == 129 ? 959 : kind + 177);
    auto *img = c.find_image(worker->sprite, expected, expected);
    need105(img && (img->flags & image_t::flag_uses_special_offset),
            "Missing or incorrect item on the worker");
    need105(item->ctf_carrier105 == worker && item->order_type->id == Orders::Nothing &&
                c.ctf_validate105(),
            "Stored mission item link incorrect");
    uint32_t link = 0;
    need105(c.eud95_read_unit_dword(c.eud95_unit_pointer(item) + 0xd4, link) &&
                link == c.eud95_unit_pointer(worker),
            "Incorrect carrier in map data");
    render89();
    auto final = world_bytes89();
    auto replay = native_replay::save();
    auto carrying = net_save();
    net_restore(saved);
    worker = find89(UnitTypes::Terran_SCV, 0);
    std::array<std::vector<uint8_t>, 8> back;
    back[0] = move105(worker, xy(1100, 768));
    turn105(back);
    saveFrames105 += 4;
    for (unsigned frame = saveFrame + 4; frame < 720; frame += 4) {
        turn105();
        saveFrames105 += 4;
    }
    compare_world89(final, "Powerup saved continuation differs");
    net_restore(carrying);
    item = find89(type, 0);
    worker = find89(UnitTypes::Terran_SCV, 0);
    c.kill_unit(worker);
    need105(!c.us_hidden(item) && !item->order_target.unit && !item->ctf_carrier105,
            "Carrier death did not release powerup");
    need105(!c.find_image(worker->sprite, expected, expected), "Carried art survived drop");
    run105(32);
    auto dropped = world_bytes89();
    net_restore(carrying);
    worker = find89(UnitTypes::Terran_SCV, 0);
    c.kill_unit(worker);
    run105(32);
    saveFrames105 += 32;
    compare_world89(dropped, "Powerup death/drop continuation differs");
    native_replay::open(replay.data(), replay.size());
    for (unsigned frame = 0; frame < 720; ++frame) {
        native_step();
        need105(sync89() == hashes[frame], "Powerup replay differs");
        ++replayFrames105;
    }
    compare_world89(final, "Powerup replay final world differs");
    std::cout << "PASS common powerup ordinary movement/carry/drop/save/replay type=" << kind
              << " viewer=" << viewer << " timing=" << timing << "\n";
    return hashes;
}
// 4F3CA0 picks the two expansion crystals separately and maps the other
// objects to the contiguous image range beginning at the flag.
static void artwork235(const std::string &file) {
    load105(file);
    auto &g = *g_campaign;
    for (int id : {7, 41, 64}) {
        auto *worker = g.create_initial_unit(g.get_unit_type(UnitTypes(id)), xy(1100, 1150), 0);
        need105(worker, "Cannot create test worker");
        auto site = worker->sprite->position;
        for (int kind : {128, 129, 215, 216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227}) {
            const auto expected = ImageTypes(kind == 128 ? 958 : kind == 129 ? 959 : kind + 177);
            auto *item = g.create_initial_unit(g.get_unit_type(UnitTypes(kind)), xy(1030, 960), 1);
            need105(item, "Missing test item");
            for (int state : {0, 1, 2}) {
                g.move_unit(item, site);
                if (state) {
                    const auto resource = state == 1 ? ImageTypes::IMAGEID_Protoss_Gas_Orb_Type1
                                                     : ImageTypes::IMAGEID_Mineral_Chunk_Type1;
                    auto *carried = g.create_image(g.get_image_type(resource), worker->sprite, {},
                                                   g.image_order_above);
                    need105(carried, "Could not create original resource");
                    worker->carrying_flags = state;
                }
                if (kind == 215)
                    g.order_flag105(item, false);
                else
                    g.order_campaign_powerup(item);
                auto *img = g.find_image(worker->sprite, expected, expected);
                need105(img && img->flags & image_t::flag_uses_special_offset,
                        "Incorrect carried image or missing offset");
                need105(img->modifier != 14 || img->modifier_data1 == item->owner, "Team color changed");
                need105(worker->carrying_flags == 4 && worker->worker.powerup == item &&
                            item->ctf_carrier105 == worker,
                        "Missing carrier link");
                int objects = 0;
                for (auto *layer : ptr(worker->sprite->images)) {
                    const int image = int(layer->image_type->id);
                    if ((image >= 392 && image <= 404) || image == 958 || image == 959)
                        ++objects;
                }
                need105(objects == 1, "Duplicate item layer");
                g.drop_carried_items(worker);
                need105(!g.find_image(worker->sprite, expected, expected) && !g.us_hidden(item) &&
                            !worker->worker.powerup,
                        "Stale image after drop");
            }
            g.move_unit(item, xy(1376, 1376));
            g.kill_unit(item);
        }
        g.move_unit(worker, xy(1552, 1500));
        g.kill_unit(worker);
    }
    std::cout
        << "PASS 135 carried image transitions across all workers, items and prior resource states\n";
}
static void powerup_edges111(const std::string &file) {
    load105(file);
    auto &c = *g_campaign;
    auto *worker = find89(UnitTypes::Terran_SCV, 0);
    auto *item = find89(UnitTypes::Powerup_Mineral_Cluster_Type_1, 0);
    need105(worker && item, "Powerup edge fixture missing");
    c.move_unit(worker, item->sprite->position);
    auto pickup = [&]() {
        item->main_order_timer = 0;
        c.order_campaign_powerup(item);
    };
    c.u_set_status_flag(worker, unit_t::status_flag_hallucination);
    pickup();
    need105(!worker->worker.powerup, "Hallucination took map object");
    c.u_unset_status_flag(worker, unit_t::status_flag_hallucination);
    c.u_set_status_flag(worker, unit_t::status_flag_burrowed);
    pickup();
    need105(!worker->worker.powerup, "Burrowed worker took map object");
    c.u_unset_status_flag(worker, unit_t::status_flag_burrowed);
    c.u_unset_status_flag(worker, unit_t::status_flag_completed);
    pickup();
    need105(!worker->worker.powerup, "Incomplete worker took map object");
    c.u_set_status_flag(worker, unit_t::status_flag_completed);
    worker->carrying_flags = 2;
    worker->worker.resources_carried = 8;
    c.u_set_status_flag(worker, unit_t::status_flag_disabled);
    pickup();
    need105(worker->worker.powerup == item && worker->carrying_flags == 4,
            "Disabled resource-carrying worker did not replace resource carry with map object");
    c.u_unset_status_flag(worker, unit_t::status_flag_disabled);
    auto *second = c.create_initial_unit(c.get_unit_type(UnitTypes::Powerup_Terran_Gas_Tank_Type_2),
                                         worker->sprite->position, 0);
    need105(second, "Cannot create second cargo");
    second->main_order_timer = 0;
    c.order_campaign_powerup(second);
    need105(worker->worker.powerup == item && !c.us_hidden(second), "Worker picked a second powerup");
    c.move_unit(second, xy(1500, 1200));
    c.kill_unit(second);
    c.move_unit(worker, xy(1200, 1200));
    c.drop_carried_items(worker);
    need105(!worker->worker.powerup && !worker->carrying_flags && !c.us_hidden(item),
            "Explicit drop retained cargo reference");
    const xy origin = item->building.powerup.origin;
    // Outside-map location is also invalid terrain and must fall back to origin.
    c.release_powerup(item, xy(-100, -100));
    need105(item->sprite->position == origin, "Invalid-terrain drop failed original-position fallback");
    const xy water(1200, 1200);
    auto &groundTile = c.st.tiles[c.tile_index(water)];
    auto oldFlags = groundTile.flags;
    groundTile.flags &=
        ~(tile_t::flag_walkable | tile_t::flag_partially_walkable | tile_t::flag_has_creep);
    need105(!c.unit_type_can_fit_at(item->unit_type, water), "Water-drop counterexample is walkable");
    c.release_powerup(item, water);
    need105(item->sprite->position == origin,
            "Water-drop displaced nearby instead of returning to origin");
    groundTile.flags = oldFlags;
    c.move_unit(worker, xy(256, 512));
    auto *neutral = c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_SCV), origin, 8);
    need105(neutral, "Cannot create neutral worker");
    item->main_order_timer = 0;
    c.order_campaign_powerup(item);
    need105(neutral->worker.powerup == item, "Nonplayable worker was excluded despite retail filter");
    c.kill_unit(neutral);
    c.move_unit(item, origin);
    c.move_unit(worker, xy(1536, 512));
    // First match and nearest match deliberately differ. Capture the finder order
    // before running pickup; expected eligibility is independent of pickup helper.
    const xy farPosition = origin - xy(23 + worker->unit_type->dimensions.to.x, 0);
    auto *far = c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_SCV), farPosition, 0);
    auto *near = c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_SCV), origin + xy(0, 1), 0);
    need105(far && near, "Cannot create first-match contenders");
    c.move_unit(far, farPosition);
    c.move_unit(near, origin);
    unit_t *expected = nullptr;
    for (auto *u : c.find_units(rect{origin - xy(24, 24), origin + xy(24, 24)}))
        if (c.ut_worker(u) && !c.unit_dying(u) && !c.us_hidden(u) && !u->worker.powerup) {
            expected = u;
            break;
        }

    need105(expected == far && c.units_distance(item, near) < c.units_distance(item, far),
            "First-match case does not distinguish nearest-worker selection");
    item->main_order_timer = 0;
    c.order_campaign_powerup(item);
    need105(expected->worker.powerup == item, "Powerup did not honor first finder match");
    std::cout << "PASS common powerup exclusions, resource replacement, neutral worker, multiple cargo, "
                 "invalid-terrain fallback and first match\n";
}
static void powerup_cadence111(const std::string &file) {
    load105(file);
    auto &c = *g_campaign;
    auto *worker = find89(UnitTypes::Terran_SCV, 0);
    auto *item = find89(UnitTypes::Powerup_Mineral_Cluster_Type_1, 0);
    need105(worker && item, "Powerup cadence fixture missing");
    c.move_unit(worker, item->sprite->position);
    item->order_process_timer = 3;
    item->main_order_timer = 99;
    for (int i = 0; i < 3; ++i) {
        c.execute_main_order(item);
        need105(!worker->worker.powerup, "Cargo pickup bypassed ordinary order cadence");
    }
    c.execute_main_order(item);
    need105(worker->worker.powerup == item,
            "Cargo pickup incorrectly waited for unrelated main-order timer");
    c.drop_carried_items(worker);
    need105(!worker->worker.powerup, "Cadence drop did not clear cargo");
    item->order_process_timer = 0;
    c.execute_main_order(item);
    need105(worker->worker.powerup == item, "Dropped cargo retained an invented pickup cooldown");
    std::cout << "PASS common powerup ordinary order cadence and immediate eligibility after drop\n";
}
static void ctf_clock111(const std::string &file) {
    close_game();
    open_archive(3, file);
    int races[8] = {1, 1, 1, 1, 1, 1, 1, 1}, controllers[8] = {1, 0, 0, 0, 0, 0, 0, 0};
    configured_init(640, 480, 0, races, controllers, 0, true, false, false, nullptr, false, false, true);
    auto &c = *g_campaign;
    auto *beacon = find89(UnitTypes::Special_Terran_Flag_Beacon, 0);
    need105(beacon, "Clock fixture beacon missing");
    for (int i = 0; i < 8000; ++i)
        native_step();
    need105(c.scenario_elapsed_seconds() == 500 && count89(UnitTypes::Powerup_Flag, 0) == 0,
            "CTF deadline used raw frame count");
    need105(c.unit_build_order_valid(beacon, c.get_order_type(Orders::CTFCOP2), beacon->unit_type, 0),
            "Beacon placement expired before 600 game seconds");
    c.card.clear();
    c.card_for_unit(beacon, beacon->unit_type->id);
    need105(c.card.size() == 1, "Beacon placement button expired early");
    trigger::action pause{};
    pause.type = 5;
    c.on_scenario_action(0, pause);
    need105(c.units_paused, "Pause Game action did not pause clock test");
    for (int i = 0; i < 1600; ++i)
        native_step();
    need105(c.scenario_elapsed_seconds() == 500 && count89(UnitTypes::Powerup_Flag, 0) == 0,
            "Paused game advanced CTF deadline");
    auto paused = save_game();
    pause.type = 6;
    c.on_scenario_action(0, pause);
    for (int i = 0; i < 1596; ++i)
        native_step();
    need105(c.scenario_elapsed_seconds() == 599 && count89(UnitTypes::Powerup_Flag, 0) == 0,
            "CTF flag spawned before 600 active seconds");
    for (int i = 0; i < 32; ++i)
        native_step();
    need105(count89(UnitTypes::Powerup_Flag, 0) == 1, "CTF flag did not spawn at 600 active seconds");
    auto finished = world_bytes89();
    restore_game(paused);
    pause.type = 6;
    c.on_scenario_action(0, pause);
    for (int i = 0; i < 1628; ++i)
        native_step();
    saveFrames105 += 1628;
    compare_world89(finished, "Paused CTF deadline changed across save/restore");
    std::cout << "PASS CTF 600-game-second deadline, still-available placement, Pause Game, unpause and "
                 "saved continuation\n";
}
int main(int argc, char **argv) {
    try {
        std::cout.setf(std::ios::unitbuf);
        need105(argc == 3, "Usage: moving DATA FIXTURES");
        core89(argv[1]);
        std::string dir = argv[2];
        powerup_edges111(dir + "/powerup111-220.scx");
        powerup_cadence111(dir + "/powerup111-220.scx");
        artwork235(dir + "/powerup111-220.scx");
        ctf_clock111(dir + "/ctf105-ums.scx");
        for (int kind : {128, 129, 216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227})
            for (unsigned timing : {1u, 2u}) {
                auto file = dir + "/powerup111-" + std::to_string(kind) + ".scx";
                auto a = powerup_route111(file, kind, 0, timing),
                     b = powerup_route111(file, kind, 1, timing);
                need105(a == b, "Powerup local viewpoint changed shared simulation");
            }
        for (auto name : {"ums", "eud"})
            for (unsigned timing : {1u, 2u}) {
                const auto map = dir + "/ctf105-" + name + ".scx";
                auto a = replay105(map, 0, timing), b = replay105(map, 1, timing);
                need105(a == b, "Flag capture diverged by viewer");
            }
        std::cout << "PASS " << checks105 << " checks, " << saveFrames105 << " restored frames, "
                  << replayFrames105 << " replay frames\n";
        return 0;
    } catch (const std::exception &ex) {
        std::cerr << "FAIL: " << ex.what() << '\n';
        return 1;
    }
}
