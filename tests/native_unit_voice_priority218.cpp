// Reuse the native game, audio mixer and hearing assertions from the localization suite.
#define main retained_locale149_main
#include "native_locales149.cpp"
#undef main

static void selection(const fs::path& root, const std::vector<std::string>& voices,
                      const std::vector<std::string>& coreFiles) {
#ifdef STARDROID_TEST_LEGACY_UNIT_ORDER
    set_content_languages149(root.string(), {"dede"}, voices);
#else
    set_content_languages149(root.string(), {"dede"}, voices, coreFiles);
#endif
}

static void expect_resource(const std::string& path, const a_vector<uint8_t>& expected,
                            const char* reason) {
    need(resource(path) == expected && read_asset(-1, path) == expected, reason);
}

int main(int argc, char** argv) {
    try {
        need(argc == 8, "Expected three core MPQs, a test map, locale root, and two WAV samples");
        for (int slot = 0; slot < 4; ++slot) open_archive(slot, argv[slot + 1]);
        int races[8] = {1,1,1,1,1,1,1,1}, slots[8] = {1,2,0,0,0,0,0,0};
        configured_init(640,480,0,races,slots,0,true,false,false,nullptr,false,false,true);
        need(g_ui && g_campaign && g_mission, "Native integration fixture did not start");
        const int id = g_ui->get_unit_type(UnitTypes::Terran_Marine)->first_what_sound;
        const std::string bark = content_languages149::audio_path(
            (std::string("sound/") + g_ui->sound_filenames[id].c_str()).c_str());
        const auto core = resource(bark), german = disk(argv[6]), english = disk(argv[7]);
        need(!core.empty() && core != german && core != english && german != english,
             "Core and both loose sound fixtures must be distinguishable");
        const fs::path root = fs::absolute(argv[5]);
        const auto germanRoot = root / "locales/dede/assets/sd";
        const auto englishRoot = root / "locales/enus/assets";
        write(germanRoot / bark, german);
        const auto checksum = sim_checksum(g_ui->st);

        selection(root, {"enus", "dede"}, {});
        expect_resource(bark, german, "An unattributed core clip must retain normal German fallback");
        mix_voice(unit_voice(id), german);
        const auto before = g_mission_sound_revision102;
        selection(root, {"enus", "dede"}, {bark});
        expect_resource(bark, core, "Fallback German audio hid the available English recording in the core");
        need(g_mission_sound_revision102 > before && !g_ui->has_loaded_sound[id],
             "Changing only core provenance retained stale decoded speech");
        mix_voice(unit_voice(id), core);

        const std::string other = "sound/terran/marine/tmayes00.wav";
        need(bark != other && read_asset(0, other) != german, "Secondary stock clip must distinguish loaders");
        write(germanRoot / other, german);
        expect_resource(other, german, "Core marker for another recording changed the fallback");
        const std::string narration = "campaign/terran/terran01/staredit/wav/t1b00tad.wav";
        write(germanRoot / narration, german);
        expect_resource(narration, german, "Unit-voice attribution suppressed campaign narration");
        const std::string effect = "sound/misc/impact218.wav";
        write(germanRoot / effect, german);
        expect_resource(effect, german, "Unit voice evidence changed a normal sound effect");

        const auto* marine = g_ui->get_unit_type(UnitTypes::Terran_Marine);
        const auto* zealot = g_ui->get_unit_type(UnitTypes::Protoss_Zealot);
        need(marine->last_yes_sound != marine->first_yes_sound,
             "Fixture requires a second distinct Marine acknowledgement");
        const int moreVoices[] = {marine->last_yes_sound, zealot->first_what_sound};
        std::vector<std::string> verified = {bark}, extraPaths;
        std::vector<a_vector<uint8_t>> extraRecordings;
        for (int otherId : moreVoices) {
            const auto path = content_languages149::audio_path(
                (std::string("sound/") + g_ui->sound_filenames[otherId].c_str()).c_str());
            const auto original = read_asset(-1, path);
            need(path != bark && path != other && !original.empty() && original != german,
                 "Fixture requires distinct stock spoken recordings");
            extraPaths.push_back(path);
            extraRecordings.push_back(original);
            verified.push_back(path);
            write(germanRoot / path, german);
        }
        selection(root, {"enus", "dede"}, verified);
        for (size_t i = 0; i < extraPaths.size(); ++i) {
            expect_resource(extraPaths[i], extraRecordings[i],
                            "Non-marker Marine or Protoss core voice incorrectly fell back to German");
            mix_voice(unit_voice(moreVoices[i]), extraRecordings[i]);
        }
        expect_resource(other, german, "Unverified Marine clip lost its original fallback");
        expect_resource(effect, german, "Expanding voice evidence suppressed unrelated sound effects");

        const std::string authored = "sound/terran/marine/tmapss00.wav";
        need(read_asset(3, authored) == english, "Authored map clip fixture missing");
        write(germanRoot / authored, german);
        selection(root, {"enus", "dede"}, {bark, authored});
        expect_resource(authored, english, "Core attribution overrode an authored map recording");
        selection(root, {"dede", "enus"}, {});
        expect_resource(bark, german, "Requesting German ignored the available German overlay");
        mix_voice(unit_voice(id), german);

        write(englishRoot / bark, english);
        selection(root, {"enus", "dede"}, {bark});
        expect_resource(bark, english, "Matching-locale loose recording must outrank matching-locale core");
        mix_voice(unit_voice(id), english);
        need(read_asset(0, bark) == core, "An explicit core archive read was redirected");
        auto oldArchive = g_ui->st.game->eud_archive95;
        g_ui->st.game->eud_archive95 = eud_archive95::build_reader(g_mission->file, g_mission->mpq.archive_offset);
        auto& eud = g_ui->st.eud95;
        eud.archive_links101 = eud_archive_list101::make_links({{2,1,3,0}});
        eud.archive_changed101 = true;
        expect_resource(bark, core, "Locale/user preferences overrode an explicit EUD archive order");
        eud.archive_links101 = {};
        eud.archive_changed101 = false;
        g_ui->st.game->eud_archive95 = oldArchive;
        expect_resource(bark, english, "Presentation precedence did not resume after explicit EUD lookup");
        need(sim_checksum(g_ui->st) == checksum, "Locale preference affected simulation state");
        close_game();
        std::cout << "PASS " << checks << " native unit voice checks, " << mixed << " PCM playback checks\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
