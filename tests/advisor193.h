// Run after starting a real stock campaign. Verify SFX table lookups for
// mixed-race producers and campaign voice precedence over the imported bundle.
#pragma once
#include <filesystem>
#include <fstream>
#include <iostream>

static void test_mixed_advisors193() {
    using namespace bwgame;
    auto& ui = *g_ui;
    auto check = [](bool pass, const char* why) {
        if (!pass) throw std::runtime_error(why);
    };
    const auto saved_race = ui.my_race;
    const int before = ui.technology_notifications;
    const auto pending = ui.advisor_queue;
    const UnitTypes producers[] = {UnitTypes::Zerg_Evolution_Chamber, UnitTypes::Terran_Academy,
                                  UnitTypes::Protoss_Forge};
    for (int player_race = 0; player_race < 3; ++player_race) {
        ui.my_race = race_t(player_race);
        for (int race = 0; race < 3; ++race) {
            unit_t source{};
            source.owner = ui.my_player;
            source.unit_type = ui.get_unit_type(producers[race]);
            ui.advisor_queue.clear();
            for (bool upgrade : {false, true}) {
                ui.on_technology_complete(&source, upgrade);
                std::string name = race == 0 ? "ZAdUpd02" : race == 1 ? "TAdUpd02" : "PAdUpd02";
                if (upgrade && race) name.back() = '6';
                const auto expected = ui.find_sound(name.c_str());
                check(expected >= 0 && ui.advisor_sound_id200(ui.advisor_queue.back()) == expected, "Wrong research/upgrade announcer");
            }
            for (auto kind : {ui.E_MINERALS, ui.E_GAS, ui.E_ENERGY}) {
                std::string name = "ZAdErr00";
                name[0] = "ZTP"[race];
                name[7] = kind == ui.E_ENERGY ? '6' : kind == ui.E_GAS ? '1' : '0';
                const auto expected = ui.find_sound(name.c_str());
                check(ui.err_sound(kind, source.unit_type) == expected, "Cached wrong race for command feedback");
            }
            source.owner = (ui.my_player + 1) % 8;
            ui.on_technology_complete(&source, true);
            check(ui.advisor_queue.size() == 2, "Enemy research announced");
        }
    }
    check(ui.technology_notifications == before + 18, "Wrong number of completion notifications");
    ui.advisor_queue = pending;
    ui.my_race = saved_race;
    ui.technology_notifications = before;

    namespace fs = std::filesystem;
    std::string logical;
    int line = 0;
    for (size_t i = 1; i <= g_campaign->game_st.map_strings.size(); ++i) {
        auto authored = g_campaign->eud96_live_text96(int(i));
        if (authored.empty()) continue;
        logical = content_languages149::audio_path((g_campaign_prefix + authored).c_str());
        if (!logical.empty() && !mission_sound(int(i)).empty()) { line = int(i); break; }
    }
    check(line > 0, "Stock mission contains no playable recording");
    const auto original = mission_sound(line);
    char name[] = "/tmp/stardroid-mission-audio-XXXXXX";
    check(mkdtemp(name) != nullptr, "Cannot create test folder");
    fs::path root(name);
    auto installed = root / "locales" / "ptbr" / "assets" / "hd2" / logical;
    fs::create_directories(installed.parent_path());
    // Tiny, valid mono PCM recording, distinguishable from the retail line.
    const uint8_t wave[] = {'R','I','F','F',38,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,
        1,0,1,0,0x40,0x1f,0,0,0x80,0x3e,0,0,2,0,16,0,'d','a','t','a',2,0,0,0,1,0};
    std::ofstream(installed, std::ios::binary).write(reinterpret_cast<const char*>(wave), sizeof(wave));
    const auto saved = content_languages149::selected;
    set_content_languages149(root.string(), {"ruru"}, {"ptbr"});
    const auto& actual = mission_sound(line);
    check(actual.size() == sizeof(wave) && std::equal(actual.begin(), actual.end(), wave),
          "Imported recording masked selected stock campaign dub");
    const auto localized = actual;
    for (const auto* tag : content_languages149::locales) {
        const auto routed = root / "locales" / tag / "assets" / "hd2" / logical;
        fs::create_directories(routed.parent_path());
        if (routed != installed) fs::copy_file(installed, routed);
        set_content_languages149(root.string(), {"ruru"}, {tag});
        check(mission_sound(line) == localized, "Wrong selected dub in canonical locale matrix");
        auto playback = optional_audio102::clip(line);
        check(playback && playback->rate == 8000 && playback->pcm.size() == 1, "Routed dubbed line never reached native mixer");
        if (routed != installed) fs::remove(routed);
    }
    set_content_languages149(root.string(), {"ruru"}, {"esmx", "ptbr", "enus"});
    check(mission_sound(line) == localized, "Stock embedded language masked configured fallback");
    set_campaign_audio_binding193(-1);
    check(mission_sound(line) == original, "Stale hash binding layered a stock dub over user edits");
    const auto raw = root / "locales" / "ptbr" / "assets" / g_campaign_prefix.c_str() / "staredit/scenario.chk";
    fs::create_directories(raw.parent_path());
    std::ofstream(raw, std::ios::binary).write("different stock scenario", 24);
    set_campaign_audio_binding193(0);
    check(mission_sound(line) == original, "Nonmatching legacy scenario received a stock dub");
    std::ofstream(raw, std::ios::binary).write(reinterpret_cast<const char*>(ui.rep_map.data()), ui.rep_map.size());
    set_campaign_audio_binding193(0);
    check(mission_sound(line) == localized, "Exact stock legacy scenario did not receive its dub");
    set_content_languages149(saved.generation, saved.text, saved.media);
    check(mission_sound(line) == original, "Base campaign recording not restored after changing voice language");
    fs::remove_all(root);
    std::cout << "PASS mixed-race upgrade/research (9 ownership combinations), errors, 13 localized campaign routes, fallback and custom campaign protection\n";
}
