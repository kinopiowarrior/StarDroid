// Stock MPQs exercise the actual voice data, mixer, missile order and Android HUD queries.
#include "../native/runtime.cpp"
#include <iostream>

using namespace bwgame;

static void check(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
}

static void silence() {
    for (size_t i = 0; i < g_ui->sound_channels.size(); ++i) {
        native_sound::stop(i);
        g_ui->sound_channels[i].playing = false;
    }
    std::fill(g_ui->last_played_sound.begin(), g_ui->last_played_sound.end(),
              decltype(g_ui->last_played_sound)::value_type{});
}

static void launch(unit_t* missile, unit_t* spotter, int expected_race, bool muted = false) {
    silence();
    g_ui->set_volume(muted ? 0 : 100);
    missile->connected_unit = spotter;
    missile->move_target.pos = missile->sprite->position + xy(0, -32);
    g_ui->set_unit_order(missile, g_ui->get_order_type(Orders::NukeLaunch), xy(256, 320));
    missile->order_state = 1;
    missile->main_order_timer = 46;
    const int before = g_ui->error_seq;
    const auto serial = g_ui->sound_play_serial;
    g_ui->order_NukeLaunch(missile);
    check(missile->order_state == 1 && before == g_ui->error_seq && serial == g_ui->sound_play_serial,
          "Early nuclear launch warning");
    missile->main_order_timer = 45;
    g_ui->order_NukeLaunch(missile);
    check(missile->order_state == 2, "Missile did not enter its announced state");
    check(value_query(78, 0) == expected_race, "Observer console and advisor disagree");
    if (muted) check(g_ui->sound_play_serial == serial, "Muted alarm produced sound");
    else {
        check(g_ui->sound_play_serial == serial + 1, "Expected one launch cue");
        bool heard = false;
        for (const auto& channel : g_ui->sound_channels) {
            if (channel.playing && int(channel.sound_type->id) == 127 + expected_race) heard = true;
        }
        check(heard, "Wrong race in the live audio mixer");
    }
    const auto after = g_ui->sound_play_serial;
    const int sequence = g_ui->error_seq;
    g_ui->order_NukeLaunch(missile);
    check(g_ui->sound_play_serial == after && sequence == g_ui->error_seq,
          "A single missile announced twice");
}

static unit_t* spawn(UnitTypes type, int owner, xy position) {
    auto* unit = g_ui->create_completed_unit(g_ui->get_unit_type(type), position, owner);
    check(unit != nullptr, "Could not create test unit");
    return unit;
}

static void check_regular_status() {
    check(g_ui->error_text == g_ui->stat_name(0x416), "Missing localized nuclear status text");
    check(!g_ui->error_text.empty() && g_ui->error_text != "?", "Missing retail status string");
    check(value_query(77, 0) == 7000, "Wrong nuclear status lifetime");
    check(g_ui->msg_log.empty(), "Warning went into chat");
}

int main(int argc, char** argv) {
    try {
        check(argc == 4, "Usage: native_nuclear_warning221 MPQ_DIR MELEE_MAP EUD_MAP");
        const std::string root = argv[1];
        open_archive(0, root + "/StarDat.mpq");
        open_archive(1, root + "/BrooDat.mpq");
        open_archive(2, root + "/patch_rt.mpq");
        open_archive(3, argv[2]);
        int races[8] = {2, 1, 0}, slots[8] = {1, 1};
        configured_init(640, 480, 0, races, slots, 0, true, false, true);
        auto* ghost = spawn(UnitTypes::Terran_Ghost, 1, {512, 512});
        auto* missile = spawn(UnitTypes::Terran_Nuclear_Missile, 1, {768, 512});
        const UnitTypes heroes[] = {UnitTypes::Hero_Sarah_Kerrigan, UnitTypes::Hero_Samir_Duran,
                                    UnitTypes::Hero_Alexei_Stukov, UnitTypes::Hero_Infested_Duran};
        for (int race = 0; race < 3; ++race) {
            g_ui->my_race = race_t(race);
            launch(missile, ghost, race);
            check_regular_status();
        }
        g_ui->spectator = true;
        g_ui->fog_player = 1;
        for (int i = 0; i < 4; ++i) {
            auto* hero = spawn(heroes[i], 1, {512 + 80 * i, 700});
            launch(missile, hero, 1);
            check_regular_status();
        }
        g_ui->fog_player = -1;
        launch(missile, ghost, 2, true);
        check_regular_status();
        g_ui->raise_error(play_ui::E_MINERALS);
        check(value_query(77, 0) == 3500, "Nuclear lifetime leaked to ordinary command feedback");

        close_game();
        open_archive(3, argv[3]);
        int controllers[8] = {1, 2};
        configured_init(640, 480, 0, races, controllers, 2, true, false, false,
                        nullptr, false, false, true, nullptr, nullptr, 0, 2, 24, 0);
        check(g_campaign && g_ui->game_st.eud_enabled95, "Expected an EUD scenario");
        ghost = spawn(UnitTypes::Terran_Ghost, 1, {512, 512});
        missile = spawn(UnitTypes::Terran_Nuclear_Missile, 1, {768, 512});
        g_campaign->eud96_display_text96(0, "Unrelated mission dialogue", 20000);
        const auto rows = g_ui->st.eud95.text_bytes96;
        launch(missile, ghost, int(g_ui->my_race), true);
        const auto deadline = g_campaign->eud96_text_now96() + 7000;
        for (int player = 0; player < 8; ++player) {
            const auto& bytes = g_ui->st.eud95.text_bytes96[player];
            check(std::equal(bytes.begin(), bytes.begin() + 12 * 218, rows[player].begin()),
                  "Nuclear status overwrote another text row");
            check(!std::strcmp(reinterpret_cast<const char*>(bytes.data() + 12 * 218), g_ui->stat_name(0x416)),
                  "EUD viewer missing nuclear status");
            check(g_ui->st.eud95.text_deadlines96[player][12] == deadline, "Wrong EUD expiry");
        }
        g_campaign->eud96_store_text(0, 12, "Authored status");
        g_ui->st.eud95.text_deadlines96[0][12] = deadline + 2000;
        g_ui->st.current_frame += 167;
        g_campaign->scenario_text_tick96();
        check(g_ui->st.eud95.text_bytes96[1][12 * 218] == 0, "Nuclear text failed to expire");
        check(g_ui->error_text == "Authored status", "Map status failed to replace nuclear message");

        g_ui->spectator = g_ui->playback100.active = true;
        g_campaign->scenario_view_player = g_ui->fog_player = -1;
        launch(missile, ghost, int(g_ui->my_race), true);
        check_regular_status();
        native_replay::clear_seek_presentation();
        check(g_ui->error_text.empty(), "Stale launch alert after replay seek");
        const auto before = g_ui->st.eud95.text_bytes96;
        g_ui->st.game->retail_parity221 = false;
        launch(missile, ghost, int(g_ui->my_race), true);
        check(g_ui->st.eud95.text_bytes96 == before, "Changed historical replay text memory");
        check_regular_status();
        std::cout << "PASS: missile timing, four hero spotters, all advisors, mute, observer, status and EUD\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
