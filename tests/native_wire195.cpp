// Exercise the displayed frame on a live selection while a building morphs.
#define main original_wire11_main
#include "native_wireframes11.cpp"
#undef main

int main(int argc, char** argv) {
    if (original_wire11_main(argc, argv)) return 1;
    try {
        std::string core = argv[1];
        open_archive(0, core + "/STARDAT.MPQ");
        open_archive(1, core + "/BROODAT.MPQ");
        open_archive(2, core + "/patch_rt.mpq");
        open_archive(3, "app/src/main/assets/native/weave.scx");
        int races[8] = {1,1}, controllers[8] = {1};
        configured_init(640, 480, 0, races, controllers, 0, true, false, false);
        check(g_ui->load_wire_grp(), "Missing wireframes");

        auto spawn = [&](UnitTypes type) -> unit_t* {
            auto* model = g_ui->get_unit_type(type);
            for (int y = 192; y < 1750; y += 96) {
                for (int x = 192; x < 1750; x += 96) {
                    if (!g_ui->unit_type_can_fit_at(model, {x, y})) continue;
                    if (auto* u = g_ui->create_initial_unit(model, {x, y}, 0)) return u;
                }
            }
            return nullptr;
        };
        auto* hatch = spawn(UnitTypes::Zerg_Hatchery);
        auto* drone = spawn(UnitTypes::Zerg_Drone);
        check(hatch && drone, "Could not create morph fixture");
        g_ui->current_selection = {g_ui->get_unit_id(hatch)};
        auto before = std::string(g_ui->wires());
        g_ui->u_unset_status_flag(hatch, unit_t::status_flag_completed);
        hatch->build_queue.push_back(g_ui->get_unit_type(UnitTypes::Zerg_Lair));
        check(before != g_ui->wires(), "Morph did not invalidate the wireframe");
        check(g_ui->wire_display_type(hatch)->id == UnitTypes::Zerg_Lair, "Wrong displayed type");
        auto* single = g_ui->render_wireframe(0);
        check(single != nullptr, "Missing single morph silhouette");
        std::vector<uint8_t> morph_pixels(single, single + 64 * 64 * 4);
        unit_t expected{};
        expected.unit_type = hatch->build_queue.front();
        expected.hp = expected.unit_type->hitpoints;
        expected.wireframe_randomizer = hatch->wireframe_randomizer;
        check(morph_pixels == pixels(&expected, g_ui->wire_big_grp, 64), "Single morph drew the Hatchery");
        g_ui->current_selection.push_back(g_ui->get_unit_id(drone));
        auto* group = g_ui->render_wireframe(0);
        check(group != nullptr, "Missing group morph silhouette");
        std::vector<uint8_t> grouped(group, group + 32 * 32 * 4);
        hatch->build_queue.clear();
        auto* same = g_ui->render_wireframe(0);
        check(same && std::equal(grouped.begin(),grouped.end(),same), "Group morph changed underlying frame");
        check(std::any_of(grouped.begin(), grouped.end(), [](uint8_t value) { return value != 0; }),
              "Group building tile is empty");
        close_game();
        std::cout << "PASS real morph selection, cache invalidation and group rendering\n";
        return 0;
    } catch (const std::exception& fail) {
        std::cerr << "FAIL " << fail.what() << '\n';
        return 1;
    }
}
