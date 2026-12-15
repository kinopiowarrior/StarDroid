#define main historical_audio151
#include "../native_audio151.cpp"
#undef main

int main() {
  try {
    auto f = std::make_unique<Fixture>();
    setup_audio(*f);
    f->game.map_width = 2048;
    auto& ui = *f->ui;
    ui.fog_player = -1;
    ui.screen_width = 640;
    ui.screen_height = 480;
    ui.screen_pos = xy();
    auto issue = [&](int id, const unit_t* unit = nullptr, xy point = ui_functions::global_sound_position()) {
      auto serial = ui.sound_play_serial;
      ui.ui_functions::play_sound(id, point, unit, false);
      return ui.sound_play_serial != serial;
    };
    auto expire = [&](int id) {
      ui.last_played_sound[id] = ui.clock.now() - std::chrono::milliseconds(81);
    };
    auto present = [&](int id) {
      for (int i = 0; i < ui.game_sound_channels151; ++i) {
        if (naudio::playing(i) && ui.sound_channels[i].sound_type->id == Sounds(id)) return true;
      }
      return false;
    };
    auto* scv = f->unit(U::Terran_SCV);
    auto* marine = f->unit(U::Terran_Marine);
    require(issue(1, scv) && !issue(2, scv) && issue(3, marine), "Per-unit-type speech gate");
    ui.sound_types.vec[4].flags = 0x10;
    require(issue(4), "First single instance");
    expire(4);
    require(!issue(4), "Second active single instance");
    for (auto& type : ui.sound_types.vec) type.flags = 0;
    require(issue(5) && !issue(5), "Immediate restart");
    expire(5);
    require(issue(5), "Unflagged restart after 81 ms");
    finish_audio();
    expire(4);
    require(issue(4), "Completed single instance reusable");
    ui.sound_types.vec[6].min_volume = 10;
    ui.sound_types.vec[7].min_volume = 11;
    require(!issue(6, nullptr, xy(1600, 40)) && issue(7, nullptr, xy(1600, 40)), "Volume cutoff");
    ui.global_volume = 0;
    require(!issue(8), "Silent game");
    ui.global_volume = 100;
    finish_audio();
    for (int i = 0; i < ui.game_sound_channels151; ++i) {
      ui.sound_types.vec[i].flags = i == 0 ? 0x20 : i == 1 ? 2 : 0;
      ui.sound_types.vec[i].priority = i <= 2 ? 1 : 4;
      expire(i);
      require(issue(i), "Could not fill ordinary pool");
    }
    ui.sound_types.vec[32].priority = 1;
    require(!issue(32), "Equal priority preempted");
    ui.sound_types.vec[33].priority = 4;
    require(issue(33) && !present(2) && present(0) && present(1), "Lowest eligible priority replacement");
    auto wav = pcm();
    auto clip = naudio::wav(wav.data(), wav.size());
    naudio::play_clip(clip, 62);
    naudio::play_clip(clip, 63);
    for (int i = 0; i < 8; ++i) naudio::play_effect(clip, i);
    naudio::play_effect(clip, 0);
    naudio::play_effect(clip, 8);
    for (int i = 0; i < 8; ++i) require(naudio::effect_playing(i), "Active map WAV evicted");
    require(naudio::effect_playing(8) && naudio::playing(62) && naudio::playing(63), "Map WAV isolation");
    naudio::play_effect(clip, 8);
    require(naudio::scenario_streams223.size()==11,"Duplicate map WAV failed to overlap");
    naudio::scenario_streams223.clear();
    for (int i = 0; i < 64; ++i) naudio::stop(i);
    naudio::play_clip(clip, 62);
    naudio::play_clip(clip, 63);
    naudio::effects = .25f;
    naudio::music = .5f;
    std::array<int16_t, 2> samples;
    naudio::mix(samples.data(), 1, 48000);
    require(samples[0] >= 2998 && samples[0] <= 3000 && samples[1] == samples[0], "First stereo PCM gain");
    auto position = naudio::position_ms(63);
    naudio::paused = true;
    naudio::mix(samples.data(), 1, 48000);
    require(!samples[0] && !samples[1] && position == naudio::position_ms(63), "Focus pause advanced cursor");
    std::cout << "PASS unit and sound uniqueness, 80ms restart guard, 10/11 volume cutoff, "
              << "8-slot priority preemption and protected voices, independent map streams, first PCM block, focus pause\n";
  } catch (const std::exception& ex) {
    std::cerr << ex.what() << '\n';
    return 1;
  }
}
