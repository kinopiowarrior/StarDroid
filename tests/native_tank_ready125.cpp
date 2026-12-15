// Exercise completion audio through the live native game's siege actions.
#include "../native/runtime.cpp"
#include <iostream>

using namespace bwgame;
using U = UnitTypes;
static int checks = 0;

static void check(bool condition, const char* message) {
    ++checks;
    if (!condition) throw std::runtime_error(message);
}

static void silence() {
    for (size_t i = 0; i < g_ui->sound_channels.size(); ++i) {
        native_sound::stop(i);
        g_ui->sound_channels[i].playing = false;
    }
    std::fill(g_ui->last_played_sound.begin(), g_ui->last_played_sound.end(),
              decltype(g_ui->last_played_sound)::value_type{});
}

static bool heard(int cue) {
    for (const auto& channel : g_ui->sound_channels)
        if (channel.playing && int(channel.sound_type->id) == cue) return true;
    return false;
}

static void poll() {
    auto checksum = sim_checksum(g_ui->st);
    auto random = g_ui->st.lcg_rand_state;
    g_ui->poll_events();
    check(checksum == sim_checksum(g_ui->st) && random == g_ui->st.lcg_rand_state,
          "Completion polling changed simulation state");
}

static void setup(bool heroes) {
    int races[] = {1, 0, 2, 1, 1, 1, 1, 1};
    int slots[] = {1, 0, 0, 0, 0, 0, 0, 0};
    configured_init(640, 480, 0, races, slots, 0, true, false, false, nullptr, false, heroes);
    g_ui->competitive = false;
    g_ui->fog_player = -1;
    g_ui->st.current_minerals[0] = g_ui->st.current_gas[0] = 50000;
    g_ui->st.supply_available[0][1] = fp1::integer(200);
    g_ui->st.tech_researched[0][TechTypes::Tank_Siege_Mode] = true;
    poll();
}

static unit_t* create(U type, xy center = {1024, 1024}) {
    auto* definition = g_ui->get_unit_type(type);
    for (int radius = 0; radius < 30; ++radius) {
        for (int y = -radius; y <= radius; ++y) {
            for (int x = -radius; x <= radius; ++x) {
                auto point = center + xy(x * 32, y * 32);
                if (!g_ui->unit_type_can_fit_at(definition, point)) continue;
                bool clear = true;
                for (auto* other : g_ui->find_units(g_ui->square_at(point, 80)))
                    if (!g_ui->unit_dying(other)) clear = false;
                if (clear) if (auto* unit = g_ui->create_initial_unit(definition, point, 0)) return unit;
            }
        }
    }
    throw std::runtime_error("No free fixture position");
}

static void transitions(bool heroes, U mobile, U deployed) {
    setup(heroes);
    auto* tank = create(mobile);
    auto id = g_ui->get_unit_id(tank);
    silence();
    int before = g_ui->ready_notifications;
    int cue = g_ui->ready_sound_for(tank);
    poll();
    check(g_ui->ready_notifications == before + (cue >= 0), "Fresh tank completion was suppressed");
    if (cue >= 0) check(heard(cue), "Fresh tank did not play its completion sound");
    before = g_ui->ready_notifications;
    for (int cycle = 0; cycle < 2; ++cycle) {
        action_functions actions(g_ui->st, g_ui->current_action_state);
        actions.action_select(0, tank);
        check(actions.action_siege(0, false), "Siege command rejected");
        silence();
        for (int frame = 0; frame < 300; ++frame) { native_step(); poll(); }
        check(g_ui->unit_is(tank, deployed), "Tank failed to deploy");
        check(g_ui->ready_notifications == before, "Sieging replayed the ready quote");
        if (cue >= 0) check(!heard(cue), "Sieging played the ready audio channel");
        // Old saves can contain the unnormalized siege DAT type in this existing field.
        g_ui->announced[id.raw_value] = int(deployed);
        auto saved = save_game();
        restore_game(saved);
        tank = g_ui->get_unit(id);
        silence();
        poll();
        check(g_ui->ready_notifications == before, "Old-save deployed type repeated completion");
        action_functions restored_actions(g_ui->st, g_ui->current_action_state);
        restored_actions.action_select(0, tank);
        check(restored_actions.action_unsiege(0, false), "Unsiege command rejected");
        silence();
        for (int frame = 0; frame < 300; ++frame) { native_step(); poll(); }
        check(g_ui->unit_is(tank, mobile), "Tank failed to undeploy");
        check(g_ui->ready_notifications == before, "Unsieging replayed the ready quote");
        if (cue >= 0) check(!heard(cue), "Unsieging played the ready audio channel");
    }
    auto* fresh_siege = create(deployed, {1500, 1500});
    int fresh_cue = g_ui->ready_sound_for(fresh_siege);
    silence();
    poll();
    check(g_ui->ready_notifications == before + (fresh_cue >= 0), "New deployed tank lost completion");
    if (fresh_cue >= 0) check(heard(fresh_cue), "New deployed tank lost ready sound");
    std::cout << "PASS tank=" << int(mobile) << " heroMode=" << heroes
              << " new completion, repeated siege/unsiege, legacy save state\n";
    close_game();
}

static void factory_completion() {
    setup(false);
    auto* factory = create(U::Terran_Factory, {700, 800});
    auto* shop = create(U::Terran_Machine_Shop, {1000, 800});
    factory->building.addon = shop;
    shop->connected_unit = factory;
    poll();
    silence();
    int before = g_ui->ready_notifications;
    action_functions actions(g_ui->st, g_ui->current_action_state);
    actions.action_select(0, factory);
    check(actions.action_train(0, g_ui->get_unit_type(U::Terran_Siege_Tank_Tank_Mode)), "Factory tank training rejected");
    g_ui->st.cheat_operation_cwal = true;
    unit_t* tank = nullptr;
    for (int frame = 0; frame < 600 && !tank; ++frame) {
        native_step();
        poll();
        for (auto* unit : ptr(g_ui->st.player_units[0]))
            if (g_ui->unit_is(unit, U::Terran_Siege_Tank_Tank_Mode) && g_ui->u_completed(unit)) tank = unit;
    }
    check(tank != nullptr, "Factory did not complete tank");
    check(g_ui->ready_notifications == before + 1, "Factory tank needs exactly one completion");
    check(g_ui->last_ready_sound == g_ui->find_sound("TTaRdy00"), "Factory tank completion voice changed");
    std::cout << "PASS actual factory tank production retains ready quote\n";
    close_game();
}

static void carrier_campaign(const char* broodwar) {
    open_archive(3, broodwar);
    openbw_init_campaign(640, 480, 307);
    check(g_ui->my_player == 1, "Insurgent player slot changed");
    const auto& chk = g_ui->rep_map;
    const uint8_t* restrictions = nullptr;
    size_t count = 0;
    for (size_t at = 0; at + 8 <= chk.size();) {
        uint32_t size = uint32_t(chk[at + 4]) | uint32_t(chk[at + 5]) << 8 |
                        uint32_t(chk[at + 6]) << 16 | uint32_t(chk[at + 7]) << 24;
        check(size <= chk.size() - at - 8, "Truncated original CHK section");
        if (std::memcmp(chk.data() + at, "PUPx", 4) == 0) {
            count = 61;
            check(size == count * 38, "Unexpected PUPx size");
            restrictions = chk.data() + at + 8;
        }
        at += 8 + size;
    }
    check(restrictions, "Insurgent lacks original PUPx restrictions");
    size_t upgrade = size_t(UpgradeTypes::Carrier_Capacity);
    size_t player_upgrade = count * g_ui->my_player + upgrade;
    bool defaults = restrictions[26 * count + player_upgrade] != 0;
    int original_max = restrictions[defaults ? 24 * count + upgrade : player_upgrade];
    int original_level = restrictions[defaults ? 25 * count + upgrade : 12 * count + player_upgrade];
    check(g_ui->player_upgrade_level(1, UpgradeTypes::Carrier_Capacity) == original_level,
          "Campaign Carrier Capacity differs from authored level");
    check(g_ui->player_max_upgrade_level(1, UpgradeTypes::Carrier_Capacity) == original_max,
          "Campaign Carrier Capacity maximum differs from authored level");
    auto* carrier = g_ui->create_completed_unit(g_ui->get_unit_type(U::Protoss_Carrier), {500, 500}, 1);
    auto* gantrithor = g_ui->create_completed_unit(g_ui->get_unit_type(U::Hero_Gantrithor), {700, 500}, 1);
    check(carrier && gantrithor, "Cannot create capacity audit fixtures");
    check(g_ui->unit_max_interceptor_count(carrier) == size_t(original_level ? 8 : 4), "Carrier capacity incorrect");
    check(g_ui->unit_max_interceptor_count(gantrithor) == 8, "Gantrithor capacity incorrect");
    std::cout << "CARRIER {\"mission\":\"The Insurgent\",\"number\":7,\"player\":1,\"upgradeId\":" << upgrade
              << ",\"useDefault\":" << defaults << ",\"startingLevel\":" << original_level
              << ",\"maximumLevel\":" << original_max << ",\"carrierCapacity\":" << g_ui->unit_max_interceptor_count(carrier)
              << ",\"gantrithorCapacity\":" << g_ui->unit_max_interceptor_count(gantrithor) << "}\n";
    close_game();
}

int main(int argc, char** argv) {
    try {
        check(argc == 3, "Usage: tank-ready125 CORE BROODWAR");
        std::cout.setf(std::ios::unitbuf);
        std::string core = argv[1];
        open_archive(0, core + "/StarDat.mpq");
        open_archive(1, core + "/BrooDat.mpq");
        open_archive(2, core + "/patch_rt.mpq");
        open_archive(3, "app/src/main/assets/native/weave.scx");
        for (bool heroes : {false, true}) {
            transitions(heroes, U::Terran_Siege_Tank_Tank_Mode, U::Terran_Siege_Tank_Siege_Mode);
            transitions(heroes, U::Hero_Edmund_Duke_Tank_Mode, U::Hero_Edmund_Duke_Siege_Mode);
        }
        factory_completion();
        carrier_campaign(argv[2]);
        std::cout << "RESULT {\"passed\":true,\"checks\":" << checks << "}\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
