// Production simulation benchmark. Pass the three retail MPQs via their containing directory,
// a generated gameplay113-stopped.scx, a unit count, frame count and battle/choke/march.
#include "runtime.cpp"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>

using namespace bwgame;

static double thread_milliseconds() {
    timespec now;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &now);
    return now.tv_sec * 1000.0 + now.tv_nsec / 1000000.0;
}

static void print_times(const char* stage, std::vector<double> samples) {
    std::sort(samples.begin(), samples.end());
    double total = 0;
    for (double sample : samples) total += sample;
    std::cout << stage << "_mean_p95_max " << total / samples.size() << " "
              << samples[samples.size() * 95 / 100] << " " << samples.back() << " ";
}

static uint64_t fingerprint() {
    const auto& state = g_ui->st;
    uint64_t h = 14695981039346656037ull;
    auto add = [&](uint32_t value) { h = (h ^ value) * 1099511628211ull; };
    // Check the PC LAN sync data and additionally the full path of every moving unit.
    add(retail_lan200::resources(state));
    add(retail_lan200::units(state));
    add(retail_lan200::tile_row(state, unsigned(state.current_frame)));
    for (auto* unit : ptr(state.visible_units)) {
        add(g_ui->get_unit_id(unit).raw_value);
        add(uint32_t(unit->order_type->id));
        add(unit->hp.raw_value);
        add(unit->move_target.pos.x);
        add(unit->move_target.pos.y);
        add(unit->movement_state);
        if (unit->path) {
            const auto& path = *unit->path;
            add(path.current_short_path_index);
            add(path.current_long_path_index);
            add(path.state_flags);
            add(path.delay);
            for (size_t index = 0; index < path.short_path.size(); ++index) {
                auto point = path.short_path[index];
                add(point.x);
                add(point.y);
            }
        }
    }
    return h;
}

int main(int argc, char** argv) {
    if (argc != 7) return 1;
    std::string dir = argv[1], scenario = argv[5];
    int count = std::stoi(argv[3]), frames = std::stoi(argv[4]);
    if (count < 2 || count > 1000 || frames <= 0 ||
        (scenario != "battle" && scenario != "choke" && scenario != "march")) return 1;
    std::ofstream trace(argv[6]);
    if (!trace) return 1;
    open_archive(0, dir + "/StarDat.mpq");
    open_archive(1, dir + "/BrooDat.mpq");
    open_archive(2, dir + "/patch_rt.mpq");
    open_archive(3, argv[2]);
    int races[8] = {1, 1}, slots[8] = {1, 2};
    configured_init(640, 480, 0, races, slots, 2, true, false, false, nullptr, false, false, true);
    g_ui->competitive = false;
    if (scenario != "battle") g_ui->st.lcg_rand_state = scenario == "choke" ? 12345678 : 0x7182ab;
    for (int i = 0; i < 12; ++i) native_step();
    g_ui->st.alliances[0][1] = g_ui->st.alliances[1][0] = 0;
    if (scenario == "choke") {
        // A wall crossing the armies' line of march with a narrow middle opening.
        for (int y = 568; y < 1420; y += 64) {
            if (y >= 940 && y <= 1040) continue;
            if (!g_ui->create_completed_unit(g_ui->get_unit_type(UnitTypes::Terran_Supply_Depot), {1024, y}, 11)) return 2;
        }
    }
    int rows = std::max(2, int(std::sqrt(count / 2)));
    for (int side = 0; side < 2; ++side) {
        for (int i = 0; i < count / 2; ++i) {
            xy position = {side ? 1100 + (i / rows) * 19 : 950 - (i / rows) * 19, 768 + (i % rows) * 22};
            auto* unit = g_ui->create_completed_unit(g_ui->get_unit_type(UnitTypes::Terran_Marine), position, side);
            if (!unit) return 2;
            xy destination = {side ? 700 : 1350, scenario == "march" ? 1024 : position.y};
            auto order = scenario == "march" ? Orders::Move : Orders::AttackMove;
            g_ui->set_unit_order(unit, g_ui->get_order_type(order), destination);
            if (!side && i < 12) g_ui->current_selection_add(unit);
        }
    }
    g_ui->sync_selection();
    std::vector<double> sim, card, events;
    int initial_frame = g_ui->st.current_frame;
    for (int i = 0; i < frames; ++i) {
        double start = thread_milliseconds();
        native_step();
        double simulated = thread_milliseconds();
        g_ui->refresh_card();
        double command_card = thread_milliseconds();
        g_ui->poll_events();
        double polled = thread_milliseconds();
        sim.push_back(simulated - start);
        card.push_back(command_card - simulated);
        events.push_back(polled - command_card);
        if (g_ui->st.current_frame != initial_frame + i + 1) return 3;
        trace << std::hex << fingerprint() << '\n';
    }
    std::cout << std::fixed << std::setprecision(4) << scenario << " " << count << " units " << frames << " frames ";
    print_times("sim", sim);
    print_times("card", card);
    print_times("events", events);
    std::cout << '\n';
}
