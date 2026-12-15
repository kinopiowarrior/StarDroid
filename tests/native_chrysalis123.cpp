// Exercise the original Agent of the Swarm trigger list through the Android
// simulation entry point. The caller supplies the four original game archives.
#include "runtime.cpp"
#include <fstream>
#include <iostream>
#include "chrysalis_replay123.h"

using namespace bwgame;
using U = UnitTypes;

static void check(bool ok, const char* reason) {
    if (!ok) throw std::runtime_error(reason);
}

static unit_t* living(U type, int owner) {
    for (auto* unit : ptr(g_ui->st.player_units.at(owner))) {
        if (g_ui->unit_is(unit, type) && !g_ui->unit_dying(unit)) return unit;
    }
    return nullptr;
}

static int trigger_flags(size_t chapter_trigger) {
    const auto* trigger = &g_ui->game_st.triggers.at(chapter_trigger);
    for (auto& running : g_ui->st.running_triggers.at(g_ui->my_player)) {
        if (running.t == trigger) return running.flags;
    }
    throw std::runtime_error("Original player trigger missing");
}

template<typename Predicate>
static void advance_until(Predicate reached, int budget, const char* label) {
    for (int i = 0; i < budget && !reached() && !g_ui->outcome; ++i) native_step();
    check(reached(), label);
}

static std::vector<uint8_t> read_snapshot(const std::string& filename) {
    std::ifstream input(filename, std::ios::binary);
    check(input.good(), "Cannot read pre-hatch snapshot");
    return {std::istreambuf_iterator<char>(input), {}};
}

static void reset_campaign() {
    close_game();
    openbw_init_campaign(640, 480, 104);
}

static void reload(std::vector<uint8_t>& snapshot) {
    reset_campaign();
    restore_game(snapshot);
}

static void expect_outcome(int outcome, const char* label) {
    advance_until([&]{return g_ui->outcome == outcome;}, 2000, label);
}

int main(int argc, char** argv) {
    try {
        std::cout.setf(std::ios::unitbuf);
        check(argc == 8, "Usage: chrysalis STARDAT BROODAT PATCH STARCRAFT baseline|fixed PRE_HATCH_SAVE WEAVE_MAP");
        const bool baseline = std::string(argv[5]) == "baseline";
        check(baseline || std::string(argv[5]) == "fixed", "Invalid mode");
        for (int i = 0; i < 4; ++i) open_archive(i, argv[i + 1]);
        openbw_init_campaign(640, 480, 104);
        const int player = g_ui->my_player;
        check(player == 3, "Expected campaign player four");

        advance_until([&]{return g_campaign->switches[0] && g_campaign->countdown_ms > 0
            && !g_campaign->units_paused && (trigger_flags(1) & 8);},
            4000, "Opening did not reach the protected Chrysalis objective");
        check(living(U::Special_Mature_Chrysalis, player), "Missing original Chrysalis");
        check(living(U::Terran_Command_Center, 2), "Missing Raynor command center");

        // Shorten only the defensive period. The 30-second warning, final tick and every
        // hatch, wait, message and result action run through the engine.
        g_campaign->countdown_ms = 31000;
        auto before_hatch = save_game();
        if (baseline) {
            std::ofstream output(argv[6], std::ios::binary);
            output.write(reinterpret_cast<const char*>(before_hatch.data()), before_hatch.size());
            output.close();
            check(output.good(), "Cannot write baseline save");
        } else {
            auto old_save = read_snapshot(argv[6]);
            reload(old_save);
            check(g_campaign->switches[0] && g_campaign->countdown_ms == 31000,
                  "1.5.2 pre-hatch save did not restore");
        }
        int original_objectives = g_campaign->objectives;
        advance_until([&]{return !living(U::Special_Mature_Chrysalis, player);}, 1100,
                      "Chrysalis did not enter the scripted death animation");
        check(g_campaign->countdown_ms == 0 && g_campaign->switches[0]
              && g_ui->st.trigger_waiting[player], "Expected original protected hatch wait");
        const bool defeat_latched = (trigger_flags(6) & 1) != 0;
        auto mid_wait = save_game();
        std::cout << "Scripted kill frame=" << g_ui->st.current_frame
                  << " destructionFailureLatched=" << defeat_latched << "\n";

        if (baseline) {
            check(defeat_latched, "1.5.2 did not reproduce the loss latch");
            // Settling a defeat removes the player and transfers their units.
            // Observe the hero while the player still owns her.
            advance_until([&]{return living(U::Hero_Infested_Kerrigan, player) != nullptr;},
                          2000, "Defeat occurred before Kerrigan spawned");
            const int hatch_frame = g_ui->st.current_frame;
            expect_outcome(2, "1.5.2 did not reproduce reported defeat");
            const int defeat_frame = g_ui->st.current_frame;
            check_chrysalis_replay_compatibility(true, argv[7], std::string(argv[6]) + ".rep");
            std::cout << "RESULT {\"mode\":\"baseline\",\"reproduced\":true,\"outcome\":2,"
                         "\"kerriganSpawned\":true,\"hatchFrame\":" << hatch_frame << ",\"defeatFrame\":" << defeat_frame << "}\n";
            close_game();
            return 0;
        }

        check(!defeat_latched, "Scripted hatch started the destruction defeat trigger");
        auto finish_hatch = [&] {
            advance_until([&]{return !g_campaign->switches[0] && !g_campaign->units_paused
                && living(U::Hero_Infested_Kerrigan, player) && g_campaign->objectives != original_objectives;},
                2000, "Hatch failed to reach Kerrigan's objective");
            for (int i = 0; i < 240 && !g_ui->outcome; ++i) native_step();
            check(!g_ui->outcome && !(trigger_flags(6) & 1), "Defeat after successful hatch");
        };
        finish_hatch();
        const auto after_hatch = save_game();
        reload(mid_wait);
        finish_hatch();
        check(save_game() == after_hatch, "Restoring during the hatch changed its continuation");

        g_ui->kill_unit(living(U::Hero_Infested_Kerrigan, player));
        expect_outcome(2, "Kerrigan's death must still defeat the player");
        std::cout << "PASS genuine Kerrigan loss\n";
        auto checkpoint = after_hatch;
        reload(checkpoint);
        auto* command_center = living(U::Terran_Command_Center, 2);
        check(command_center, "Missing post-hatch objective");
        g_ui->kill_unit(command_center);
        expect_outcome(1, "Destroying Raynor's command center after hatching must win");
        std::cout << "PASS original victory objective\n";

        reload(before_hatch);
        // Keep the countdown clear of expiration while testing a real early loss.
        g_campaign->countdown_ms = 60000;
        auto* chrysalis = living(U::Special_Mature_Chrysalis, player);
        check(chrysalis, "Missing protected Chrysalis");
        g_ui->kill_unit(chrysalis);
        expect_outcome(2, "Destroying the protected Chrysalis must still defeat the player");
        check(g_campaign->switches[0] && !living(U::Hero_Infested_Kerrigan, player),
              "Pre-hatch defeat followed the hatch branch");
        check_chrysalis_replay_compatibility(false, argv[7], std::string(argv[6]) + ".rep");
        std::cout << "RESULT {\"mode\":\"fixed\",\"passed\":true,\"scriptedHatch\":true,"
                     "\"resumed152Save\":true,\"identicalMidWaitContinuation\":true,"
                     "\"earlyChrysalisDefeat\":true,\"kerriganDefeat\":true,\"commandCenterVictory\":true}\n";
        close_game();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << "\n";
        return 1;
    }
}
