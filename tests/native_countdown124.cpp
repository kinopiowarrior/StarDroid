// Inspect the shared native HUD timer and the original mission's zero-countdown trigger.
#include "runtime.cpp"
#include <iostream>

static void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template<typename Predicate>
static void advance_until(Predicate reached, int budget, const char* message) {
    for (int i = 0; i < budget && !reached() && !g_ui->outcome; ++i) native_step();
    require(!g_ui->outcome && reached(), message);
}

static void sample(const char* phase, int expected_ms, int expected_flag, const char* expected_text) {
    const int ms = g_campaign ? g_campaign->countdown_ms : 0;
    const int flag = value_query(32, 0);
    const std::string label = text_query(7);
    require(ms == expected_ms && flag == expected_flag && label == expected_text, phase);
    std::cout << "SAMPLE " << phase << ' ' << ms << ' ' << flag << ' ' << label << '\n';
}

static void set_countdown(int seconds) {
    bwgame::trigger::action action{};
    action.type = 14;    // Set Countdown Timer
    action.num_n = 7;   // Set To
    action.time_n = seconds;
    g_campaign->on_scenario_action(g_ui->my_player, action);
}

int main(int argc, char** argv) {
    try {
        require(argc == 5, "Usage: countdown STARDAT BROODAT PATCH STARCRAFT");
        sample("unset", 0, 0, "0:00");
        for (int i = 0; i < 4; ++i) open_archive(i, argv[i + 1]);
        openbw_init_campaign(640, 480, 104);  // Original Zerg 4, Agent of the Swarm.
        const auto* opening = &g_ui->game_st.triggers.at(1);
        advance_until([&] {
            for (const auto& trigger : g_ui->st.running_triggers.at(g_ui->my_player)) {
                if (trigger.t == opening && (trigger.flags & 8)) return true;
            }
            return false;
        }, 4000, "Mission opening did not finish");
        require(g_campaign->switches[0] && g_campaign->countdown_ms > 0, "Protection objective missing");

        // Shorten the initial defense. Keep the actual warning, expiration and hatch triggers.
        set_countdown(61);
        sample("started", 61000, 1, "1:01");
        advance_until([] { return g_campaign->countdown_ms == 1000; }, 1800, "Last second never reached");
        sample("last-second", 1000, 1, "0:01");
        // A positive subsecond value still rounds up to the final displayed second.
        g_campaign->countdown_ms = 1;
        sample("last-millisecond", 1, 1, "0:01");
        advance_until([] { return g_campaign->countdown_ms == 0; }, 64, "Countdown never expired");
        sample("expired", 0, 1, "0:00");
        advance_until([] {
            for (auto* unit : bwgame::ptr(g_ui->st.player_units.at(g_ui->my_player))) {
                if (g_ui->unit_is(unit, bwgame::UnitTypes::Hero_Infested_Kerrigan) && !g_ui->unit_dying(unit)) return true;
            }
            return false;
        }, 1800, "Original zero-countdown trigger did not hatch Kerrigan");
        require(!g_campaign->switches[0], "Protection objective still active after hatch");
        sample("after-hatch", 0, 1, "0:00");
        set_countdown(1);
        sample("restarted", 1000, 1, "0:01");
        set_countdown(0);
        sample("cleared", 0, 1, "0:00");
        close_game();
        std::cout << "PASS original Zerg 4 hatch and timer restart\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
