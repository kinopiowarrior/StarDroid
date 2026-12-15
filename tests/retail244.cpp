// Linux host probe. Reuse the archive loader and unit factory only.
// No trigger script, EUD writes, melee AI or campaign logic is run.
// Each row starts a fresh child and then advances real units and projectiles.
#define main original89
#include "native_ums_triggers89.cpp"
#undef main
#include <cstdio>
#include <fstream>
#include <unistd.h>
#include <sys/wait.h>
#include <sstream>
#include "compare245/dump.h"
static void play(int type, int mode, int frames, int x, int y, int angle, int targetX, int targetY) {

    auto &g = *g_campaign;
    g.set_volume(0);
    std::vector<unit_t *> others;
    for (auto *u : ptr(g.st.visible_units))
        others.push_back(u);
    for (auto *u : others)
        if (!g.us_hidden(u))
            g.hide_unit(u);
    // Unlink the map's hidden starting units only inside this throwaway child.
    g.st.hidden_units.clear();
    for (auto &tile : g.st.tiles) {
        tile.flags = tile_t::flag_walkable;
        tile.visible = tile.explored = 0;
    }
    auto &map = g.st.game->regions;
    for (auto &c : map.contours)
        c.clear();
    std::fill(map.tile_region_index.begin(), map.tile_region_index.end(), 0);
    map.regions[0].flags = 0;
    map.regions[0].area = {{0, 0}, {2048, 2048}};
    auto *u = make(U(type), 0, {x, y});
    auto id = g.get_unit_id_32(u);
    unit_t *b = nullptr;
    if ((mode >= 50 && mode < 2000) || mode >= 3000) {
        bool foe = (mode >= 100 && mode < 2000) || mode == 75 || mode == 76 || mode == 77 || mode == 78;
        g.st.alliances[0][1] = g.st.alliances[1][0] = foe ? 0 : 1;
        for (int k = 0; k < 44; k++) {
            g.st.tech_researched[0][TechTypes(k)] = true;
            g.st.game->tech_available[0][TechTypes(k)] = true;
        }
        auto tu = g.get_unit_type(U(targetX));
        b = g.create_initial_unit(tu, {x + targetY, y}, (mode == 50 || mode == 51) ? 11 : foe ? 1 : 0);
        if (!b)
            throw std::runtime_error("target creation failed");
        g.set_unit_order(b, g.get_order_type(Orders::Nothing));
        g.st.current_gas[0] = g.st.current_minerals[0] = 1000;
    }
    if (angle >= 0) {
        u->heading = u->desired_velocity_direction = u->next_velocity_direction = u->current_velocity_direction =
            direction_t::from_raw(angle);
    }
    g.st.order_timer_counter = 10;
    g.st.secondary_order_timer_counter = 150;
    g.st.lcg_rand_state = 42;
    g.st.random_counts = {};
    g.st.current_frame = 0;
    // 0-19 movement, queues, timers, energy and air separation.
    if (mode == 0 || (mode >= 10 && mode < 20))
        g.set_unit_order(u, g.get_order_type(Orders::Move), xy{targetX, targetY});
    else if (mode < 10) {
        g.set_unit_order(u, g.get_order_type(Orders::Nothing));
        u->energy = fp8::from_raw(20 * 256 + 11);
        if (u->shield_points.raw_value)
            u->shield_points = fp8::from_raw(111);
        u->hp = fp8::from_raw((u->hp.raw_value * 2) / 3);
        u->ground_weapon_cooldown = 53;
        u->air_weapon_cooldown = 23;
        u->spell_cooldown = 42;
        if (mode == 6)
            u->hp = fp8::integer(60);
    }
    if (mode == 7 || mode == 17) {
        u->energy = fp8::from_raw(3305);
        g.set_secondary_order(u, g.get_order_type(Orders::Cloak));
    }
    if (mode == 8 || mode == 18) {
        u->energy = fp8::from_raw(201 * 256);
        u->shield_points += fp8::integer(5);
    }
    if (mode == 9 || mode == 19) {
        u->energy = fp8::from_raw(199 * 256);
        u->hp -= fp8::from_raw(9);
    }
    if (mode >= 20) {
        auto set = [&](Orders ord) { g.set_unit_order(u, g.get_order_type(ord), xy{targetX, targetY}); };
        switch (mode) {
        // 20-49 independent ground, air and building orders.
        case 20:
            set(Orders::Patrol);
            break;
        case 21:
            set(Orders::AttackMove);
            break;
        case 22:
            set(Orders::HoldPosition);
            break;
        case 23:
            set(Orders::Burrowing);
            break;
        case 24:
            set(Orders::Stop);
            break;
        case 25:
            set(Orders::ResearchTech);
            u->building.researching_type = g.get_tech_type(TechTypes(targetX));
            u->building.upgrade_research_time = targetY;
            g.st.tech_researching[0][TechTypes(targetX)] = true;
            break;
        case 26:
            set(Orders::Upgrade);
            u->building.upgrading_type = g.get_upgrade_type(UpgradeTypes(targetX));
            u->building.upgrading_level = 1;
            u->building.upgrade_research_time = targetY;
            g.st.upgrade_upgrading[0][UpgradeTypes(targetX)] = true;
            break;
        case 27:
            set(Orders::Move);
            g.u_set_status_flag(u, unit_t::status_flag_speed_upgrade);
            g.update_unit_speed(u);
            break;
        case 28:
            set(Orders::Move);
            u->stim_timer = 37;
            g.update_unit_speed(u);
            break;
        case 29:
            set(Orders::Move);
            u->stim_timer = 37;
            u->ensnare_timer = 75;
            g.update_unit_speed(u);
            break;
        case 30:
            set(Orders::Move);
            u->user_action_flags |= 2;
            break;
        case 31:
            set(Orders::Move);
            u->ensnare_timer = 8;
            g.update_unit_speed(u);
            break;
        case 32:
            set(Orders::Move);
            u->lockdown_timer = 12;
            break;
        case 33:
            set(Orders::Move);
            u->stasis_timer = 12;
            break;
        case 34:
            set(Orders::Nothing);
            u->plague_timer = 76;
            break;
        case 35:
            set(Orders::Nothing);
            u->hp = fp8::integer(targetX);
            break;
        case 36:
            set(Orders::Nothing);
            u->energy = fp8::from_raw(199 * 256 + 252);
            break;
        case 37:
            set(Orders::Nothing);
            u->energy = fp8::from_raw(249 * 256 + 252);
            break;
        case 38:
            set(Orders::Nothing);
            u->remove_timer = targetY;
            break;
        case 39:
            set(Orders::Nothing);
            u->shield_points -= fp8::from_raw(240);
            break;
        case 40:
            set(Orders::BuildingLiftoff);
            break;
        case 41:
            set(Orders::PlayerGuard);
            break;
        case 42:
            set(Orders::Guard);
            break;
        case 43:
            set(Orders::Move);
            u->acid_spore_count = 3;
            u->acid_spore_time[0] = 8;
            u->acid_spore_time[1] = 5;
            u->acid_spore_time[2] = 1;
            break;
        case 44:
            set(Orders::Nothing);
            u->irradiate_timer = 8;
            u->irradiate_owner = 1;
            break;
        case 45:
            set(Orders::Nothing);
            u->maelstrom_timer = 16;
            break;
        case 46:
            set(Orders::Nothing);
            u->storm_timer = 12;
            break;
        case 47:
            set(Orders::Nothing);
            u->stim_timer = 12;
            u->ensnare_timer = 10;
            g.update_unit_speed(u);
            break;
        case 48:
            set(Orders::Nothing);
            u->main_order_timer = 7;
            u->last_event_timer = 21;
            u->attack_notify_timer = 33;
            break;
        case 49:
            set(Orders::Nothing);
            u->energy = fp8::from_raw(63);
            g.set_secondary_order(u, g.get_order_type(Orders::Cloak));
            break;
        // 50-99 paired orders. The final parameters are target ID and spacing.
        case 50:
        case 51:
        case 52:
        case 53:
            g.set_unit_resources(b, mode == 51 ? 8 : 1500);
            u->worker.target_resource_unit = b;
            u->worker.target_resource_position = b->position;
            g.set_unit_order(u, g.get_order_type(mode < 52 ? Orders::MoveToMinerals : Orders::MoveToGas), b);
            break;
        case 54:
        case 55:
            u->carrying_flags = mode == 54 ? 2 : 1;
            u->worker.resources_carried = 8;
            g.set_unit_order(u, g.get_order_type(mode == 54 ? Orders::ReturnMinerals : Orders::ReturnGas), b);
            break;
        case 56:
        case 57:
            b->hp -= fp8::integer(12);
            if (mode == 57)
                g.st.current_gas[0] = g.st.current_minerals[0] = 0;
            g.set_unit_order(u, g.get_order_type(Orders::Repair), b);
            break;
        case 58:
            b->hp -= fp8::integer(15);
            g.set_unit_order(u, g.get_order_type(Orders::MedicHeal), b);
            break;
        case 59:
        case 60:
        case 61:
            if (mode == 60)
                g.set_unit_order(b, g.get_order_type(Orders::Move), xy{x - 160, y - 180});
            if (mode == 61)
                g.set_unit_order(b, g.get_order_type(Orders::Move), xy{x + 220, y + 214});
            g.set_unit_order(u, g.get_order_type(Orders::Follow), b);
            break;
        case 62:
            g.set_unit_order(u, g.get_order_type(Orders::EnterTransport), b);
            break;
        case 63:
            g.set_unit_order(u, g.get_order_type(Orders::Move), xy{x + targetY + 144, y});
            break;
        case 64:
        case 65:
        case 66:
            g.set_unit_order(u, g.get_order_type(Orders::Move), xy{x + targetY + 140, y + (mode == 66 ? 20 : 0)});
            g.set_unit_order(b, g.get_order_type(Orders::Move), xy{mode == 65 ? x + targetY + 140 : x - 140, y});
            break;
        case 67:
        case 68:
        case 69:
        case 70:
        case 71:
        case 72:
        case 73:
        case 74:
            b->hp -= fp8::from_raw(mode == 74 ? 151 : mode == 71 ? 385 : 15 * 256);
            if (mode == 67 || mode == 68)
                u->energy = fp8::from_raw(mode == 67 ? 21 : 297);
            if (mode == 69)
                g.set_unit_order(b, g.get_order_type(Orders::Move), xy{x - 240, y - 230});
            if (mode == 70)
                b->plague_timer = 65;
            g.set_unit_order(u,
                             g.get_order_type(mode == 72   ? Orders::MedicHoldPosition
                                              : mode == 73 ? Orders::MedicIdle
                                                           : Orders::MedicHeal),
                             b);
            break;
        case 75:
        case 76:
        case 77:
        case 78:
            if (mode == 76)
                g.set_unit_order(b, g.get_order_type(Orders::Move), xy{x + 320, y + 190});
            if (mode == 77)
                g.set_unit_order(u, g.get_order_type(Orders::AttackMove), xy{x + targetY + 64, y});
            else if (mode == 78)
                g.set_unit_order(u, g.get_order_type(Orders::HoldPosition));
            else
                g.set_unit_order(u, g.get_order_type(Orders::AttackUnit), b);
            break;
        case 79:
        case 80:
        case 81:
            g.set_unit_order(u, g.get_order_type(Orders::CastDefensiveMatrix), b);
            u->energy = fp8::integer(mode == 79 ? 120 : mode == 81 ? 99 : 39);
            break;
        case 82:
        case 83:
        case 84:
        case 85:
        case 86:
            b->hp -= fp8::integer(mode == 85 ? 1 : 12);
            if (mode == 82)
                g.set_unit_order(b, g.get_order_type(Orders::Move), xy{x - 245, y - 135});
            if (mode == 83)
                g.st.current_minerals[0] = 0;
            if (mode == 84)
                g.st.current_gas[0] = 0;
            if (mode == 86)
                b->lockdown_timer = 17;
            g.set_unit_order(u, g.get_order_type(Orders::Repair), b);
            break;
        case 87:
        case 88:
        case 89:
            g.set_unit_order(u, g.get_order_type(Orders::EnterTransport), b);
            if (mode == 88)
                g.set_unit_order(b, g.get_order_type(Orders::Move), xy{x + 127, y - 96});
            if (mode == 89)
                g.set_unit_order(b, g.get_order_type(Orders::PickupTransport), u);
            break;
        case 90:
        case 91:
        case 92:
            g.set_unit_order(u, g.get_order_type(Orders::Move), xy{x + targetY + 98, y + 81});
            if (mode != 90)
                g.set_unit_order(b, g.get_order_type(Orders::Move), xy{x - 155, y + 78});
            if (mode == 92)
                u->ensnare_timer = 31;
            break;
        case 93:
        case 94:
        case 95:
        case 96:
            b->energy = fp8::from_raw(mode == 95 ? 157 : mode == 94 ? 5 * 256 : 150 * 256);
            u->shield_points = mode == 96 ? u->shield_points - fp8::from_raw(333) : fp8::from_raw(44);
            g.set_unit_order(u, g.get_order_type(Orders::RechargeShieldsUnit), b);
            break;
        case 97:
        case 98:
        case 3000:
        case 3001:
        case 3002:
        case 3003:
        case 3004:
        case 3005:
        case 3006:
        case 3007:
        case 3008:
        case 3009:
        case 3010:
        case 3011:
        case 3012:
        case 3013:
        case 3014:
        case 3015:
            switch (mode) {
            case 3000:
                u->hp -= fp8::from_raw(131);
                b->hp -= fp8::from_raw(15 * 256 + 125);
                break;
            case 3001:
                u->shield_points -= fp8::integer(11);
                b->shield_points -= fp8::integer(31);
                break;
            case 3002:
                u->ensnare_timer = 42;
                g.update_unit_speed(u);
                break;
            case 3003:
                b->ensnare_timer = 43;
                g.update_unit_speed(b);
                break;
            case 3004:
                u->plague_timer = 71;
                break;
            case 3005:
                b->plague_timer = 71;
                break;
            case 3006:
                u->acid_spore_count = 2;
                u->acid_spore_time[0] = 87;
                u->acid_spore_time[1] = 72;
                break;
            case 3007:
                b->acid_spore_count = 1;
                b->acid_spore_time[0] = 41;
                break;
            case 3008:
                u->defensive_matrix_timer = 134;
                u->defensive_matrix_hp = fp8::integer(200);
                break;
            case 3009:
                b->defensive_matrix_timer = 89;
                b->defensive_matrix_hp = fp8::integer(51);
                break;
            case 3010:
                u->blinded_by = 2;
                b->blinded_by = 4;
                u->parasite_flags = 4;
                b->parasite_flags = 8;
                break;
            case 3011:
                u->energy = fp8::integer(145);
                b->energy = fp8::integer(60);
                u->kill_count = 7;
                b->kill_count = 5;
                break;
            case 3012:
                u->storm_timer = 16;
                b->storm_timer = 19;
                break;
            case 3013:
                u->order_process_timer = 4;
                b->order_process_timer = 2;
                break;
            case 3014:
                u->hp = fp8::from_raw(77);
                b->hp = fp8::integer(3);
                break;
            case 3015:
                u->shield_points = fp8::from_raw(89);
                b->shield_points = fp8::integer(11);
                u->energy = fp8::integer(73);
                break;
            }
            g.set_unit_order(u, g.get_order_type(type == 67 ? Orders::ArchonWarp : Orders::DarkArchonMeld), b);
            g.set_unit_order(b, g.get_order_type(type == 67 ? Orders::ArchonWarp : Orders::DarkArchonMeld), u);
            break;
        case 99:
            g.set_unit_order(u, g.get_order_type(Orders::Follow), b);
            g.set_unit_order(b, g.get_order_type(Orders::Patrol), xy{x - 170, y - 90});
            break;
        case 2000:
        case 2001:
        case 2002:
        case 2003:
        case 2004:
        case 2005:
        case 2006:
        case 2007:
        case 2008:
        case 2009:
            for (auto &supply : g.st.supply_available[0])
                supply = fp1::integer(200);
            u->build_queue.push_back(g.get_unit_type(U(targetX)));
            g.set_unit_order(u, g.get_order_type(type >= 106 ? Orders::ZergBuildingMorph : Orders::ZergUnitMorph));
            if (mode == 2001)
                u->hp -= fp8::from_raw(513);
            if (mode == 2002)
                u->hp = fp8::from_raw(130);
            if (mode == 2003)
                u->plague_timer = 31;
            if (mode == 2004) {
                u->ensnare_timer = 17;
                g.update_unit_speed(u);
            }
            if (mode == 2005)
                u->energy = fp8::integer(125);
            if (mode == 2006)
                u->kill_count = 8;
            if (mode == 2007) {
                u->defensive_matrix_timer = 84;
                u->defensive_matrix_hp = fp8::integer(57);
            }
            if (mode == 2008) {
                u->ground_weapon_cooldown = 24;
                u->air_weapon_cooldown = 11;
                u->spell_cooldown = 9;
            }
            if (mode == 2009)
                u->order_process_timer = 6;
            break;
        default:
            // Base order ID plus 200 for a point, 400 for low energy,
            // or 600 for a moving victim.
            if (mode >= 100) {
                int o = mode % 200;
                if (mode >= 400 && mode < 600)
                    u->energy = fp8::integer(7);
                else
                    u->energy = fp8::integer(200);
                if (mode >= 600 && mode < 800)
                    g.set_unit_order(b, g.get_order_type(Orders::Move), xy{x + 124, y - 176});
                if ((mode >= 200 && mode < 400) || mode >= 800)
                    g.set_unit_order(u, g.get_order_type(Orders(o)), b->position);
                else
                    g.set_unit_order(u, g.get_order_type(Orders(o)), b);
                break;
            }
            throw std::runtime_error("Unknown fixture");
        }
    }
    if (mode == 10)
        g.issue_order(u, true, g.get_order_type(Orders::Move), {xy{x - 190, y + 172}, nullptr});
    if (mode == 11 || mode == 12) {
        std::fill(g.st.repulse_field.begin(), g.st.repulse_field.end(), mode == 11 ? 2 : 5);
        ++g.st.repulse_field[u->repulse_index];
    }
    {
        if (mode == 2 || mode == 15)
            u->plague_timer = 76;
        if (mode == 3 || mode == 13)
            u->stim_timer = 37;
        if (mode == 4 || mode == 14)
            u->ensnare_timer = 75;
        if (u->stim_timer || u->ensnare_timer)
            g.update_unit_speed(u);
        if (mode == 5) {
            u->defensive_matrix_timer = 168;
            u->defensive_matrix_hp = fp8::integer(250);
        }
    }
    auto second = g.get_unit_id_32(b);
    printf("! %d %d %d %d %d %d %d %d\n", type, mode, frames, x, y, angle, targetX, targetY);
    for (int i = 0; i <= frames; ++i) {
        if (i) {
            ++g.st.current_frame;
            g.advance_spell_turn240();
            g.advance_chase_clear223();
            g.update_units();
            g.update_bullets();
        }
        // Normal order lookups reject dying units. Keep sampling each
        // original slot (including death animation) up to actual removal.
        auto sample = [&](unit_id_32 handle) {
            auto *p = g.st.units_container.try_get(handle.index() - 1);
            if (!p || g.get_unit_id_32(p).generation() != handle.generation() || !p->sprite) {
                printf("@ %d %u %d %d %0672d\n", i, unsigned(g.st.lcg_rand_state), g.st.order_timer_counter,
                       g.st.secondary_order_timer_counter, 0);
                return;
            }
            dump(g, p, i);
#ifndef SOURCE_243
            if (mode >= 2000 && mode < 3000 && p->order_type->id == Orders::ZergBirth) {
                // Exercise the rendered commands as well as the card ID.
                g.card.clear();
                g.card_for_unit(p, p->unit_type->id);
                check(g.card.empty(), "Command available before birth signal");
            }
#endif
        };
        sample(id);
        if (b)
            sample(second);
        if (getenv("RANDS"))
            for (int j = 0; j < 256; ++j)
                if (g.st.random_counts[j]) {
                    fprintf(stderr, "%d frame %d source %d x%d\n", type, i, j, g.st.random_counts[j]);
                    g.st.random_counts[j] = 0;
                }
    }
}
int main(int argc, char **argv) {
    try {
        if (argc < 2 || argc > 3)
            throw std::runtime_error("Usage: retail244 core [dat]");
        std::string p = argv[1];
        open_archive(0, p + "/StarDat.mpq");
        open_archive(1, p + "/BrooDat.mpq");
        open_archive(2, p + "/patch_rt.mpq");
        setup();
        check(!g_campaign->game_st.eud_enabled95, "Expected ordinary game rules");
#ifndef SOURCE_243
        check(g_campaign->stock_rules244(), "Current rules disabled");
#endif
        if (argc == 3) {
            // The PC uses these animation offsets for both units in a
            // two-unit hatch. Export them only to the temporary DAT folder.
            std::ofstream lo(std::string(argv[2]) + "/birth.tsv");
            for (unsigned image = 0; image < 999; ++image) {
                const auto &frames = *g_campaign->global_st.image_lo_offsets.at(image).at(3);
                if (frames.empty())
                    continue;
                lo << image << ' ' << frames.size() << ' ' << frames.front().size();
                for (const auto &row : frames)
                    for (auto point : row)
                        lo << ' ' << point.x << ' ' << point.y;
                lo << '\n';
            }
            check(bool(lo), "Cannot write placement offsets");
            for (auto n :
                 {"units", "weapons", "orders", "sprites", "images", "flingy", "techdata", "upgrades", "iscript"}) {
                a_vector<uint8_t> b;
                g_campaign->load_data_file(b, std::string(n) == "iscript" ? "scripts/iscript.bin"
                                                                          : format("arr/%s.dat", n));
                std::ofstream f(std::string(argv[2]) + "/" + n + ".dat", std::ios::binary);
                f.write((const char *)b.data(), b.size());
                check(bool(f), "Cannot extract fixture table");
            }
        }
        int type, mode, frames, x, y, angle, dx, dy;
        while (std::cin >> type >> mode >> frames >> x >> y >> angle >> dx >> dy) {
            fflush(nullptr);
            auto pid = fork();
            if (pid < 0)
                return 2;
            if (!pid) {
                play(type, mode, frames, x, y, angle, dx, dy);
                fflush(nullptr);
                _exit(0);
            }
            int status = 0;
            if (waitpid(pid, &status, 0) != pid || status) {
                fprintf(stderr, "Scenario failed %d %d %d %d %d %d %d %d\n", type, mode, frames, x, y, angle, dx,
                        dy);
                return 3;
            }
        }
        return 0;
    } catch (std::exception &ex) {
        fprintf(stderr, "%s\n", ex.what());
        return 1;
    }
}
