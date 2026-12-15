// Original 1.16.1 admission, range and gain, through the real Android mixer.
#define main previous_audio_event_regression
#include "native_audio151.cpp"
#undef main

int main() {
    try {
        auto fixture = std::make_unique<Fixture>();
        auto& ui = *fixture->ui;
        require(ui.global_volume == 100, "Extra Effects volume on a new game");
        setup_audio(*fixture);
        ui.create_window = false;
        ui.resize(640, 480);
        ui.screen_pos = {0, 0};
        ui.fog_player = -1;
        for (auto& sound : ui.sound_types.vec) {
            sound.min_volume = 0;
            sound.flags = 0;
        }
        auto clear = [&] {
            for (int ch = 0; ch < 64; ++ch) native_sound::stop(ch);
            naudio::scenario_streams223.clear();
            std::fill(ui.sound_channels.begin(), ui.sound_channels.end(), ui_functions::sound_channel{});
            std::fill(ui.last_played_sound.begin(), ui.last_played_sound.end(), decltype(ui.last_played_sound)::value_type{});
        };
        auto start = [&](int id, xy pos) {
            const auto before = ui.sound_play_serial;
            ui.ui_functions::play_sound(id, pos, nullptr, false);
            return ui.sound_play_serial != before;
        };
        auto volume = [&] {
            for (const auto& c : ui.sound_channels) if (c.serial == ui.sound_play_serial) return c.volume;
            return -1;
        };
        auto sample = [&] {
            int16_t out[2]{};
            naudio::mix(out, 1, 22050);
            require(out[0] == out[1], "Centered clip lost stereo symmetry");
            return out[0];
        };
        const xy center{320, 200};
        for (const auto& edge : {std::pair<xy,int>{{320,400},99}, {{320,480},84},
                                   {{320,860},11}, {{670,430},88}}) {
            clear();
            require(start(1, edge.first) && volume() == edge.second, "Wrong battlefield falloff");
        }
        clear();
        require(!start(1, {320,861}) && start(1, center), "Distant refusal consumed retrigger window");
        for (xy p : {xy(0,120), xy(120,0), xy(0,0)}) {
            clear(); ui.fog_player=0;
            for (auto& tile : ui.st.tiles) tile.visible=255;
            require(!start(1,p) && start(1,ui.global_sound_position()), "Fogged edge leaked or silenced global cue");
            clear();
            for (auto& tile : ui.st.tiles) tile.visible=0;
            require(start(1,p), "Revealed edge suppressed");
        }
        for (int viewer : {0,-1}) {
            ui.fog_player=viewer;
            for (xy p : {xy(-1,200),xy(200,-1),xy(1024,200),xy(200,1024)}) {
                clear(); require(!start(1,p), "Out-of-map sound started");
            }
        }
        ui.fog_player=-1;
        clear();
        const auto wav=pcm();
        const auto clip=naudio::wav(wav.data(),wav.size());
        for (auto [slider,centibels] : {std::pair<int,int>{100,-20},{75,-248},{50,-602},{25,-1204},{1,-4000}}) {
            clear(); naudio::effects=slider/100.f;
            require(start(1,center), "Ordinary sample failed");
            const int ordinary=sample();
            clear(); naudio::play_effect(clip,17);
            const int standalone=sample();
            const int expected=int(4000*std::pow(10.,centibels/2000.));
            require(ordinary==standalone && std::abs(ordinary-expected)<=2, "Effects slider and map PCM disagree");
        }
        clear();
        g_ui=&ui;
        set_audio_state(false,0,1);
        require(!start(1,center), "Muted effects slider consumed an ordinary start");
        naudio::play_effect(clip,17);
        set_audio_state(false,1,1);
        require(!naudio::effect_playing(17) && !sample() && start(1,center), "Muted start left an audible tail");
        clear();
        trigger::action action{};
        action.type=30;
        ui.on_scenario_action(1,action);
        require(!value_query(79,0), "Another player's mute changed this listener");
        ui.on_scenario_action(0,action);
        require(value_query(79,0) && !naudio::playing(62), "Standalone mute did not reach the music controller");
        require(start(1,center) && volume()==19, "Muted nearby effect gain");
        require(start(3,ui.global_sound_position()) && volume()==19, "Centered in-game sound ignored mute");
        require(!start(2,{320,680}), "Muted distant battle remained audible");
        clear(); naudio::play_effect(clip,18);
        require(std::abs(sample()-3908)<=2, "Mute incorrectly attenuated trigger WAV");
        action.type=31;
        ui.on_scenario_action(0,action);
        require(!value_query(79,0) && start(1,center) && volume()==99, "Unmute failed to restore full battle gain");
        g_ui=nullptr;
        clear();
        for (int id=1;id<=8;++id) require(start(id,center), "Ordinary slot missing");
        require(!start(9,center), "Ninth equal-priority sound displaced an active voice");
        require(ui.play_notification151(30,ui.ready_sound_channel151) &&
                ui.play_notification151(31,ui.rescue_sound_channel151), "Reserved notifications starved");
        naudio::play_effect(clip,12);
        naudio::play_clip(clip,62);
        naudio::play_clip(clip,63);
        require(naudio::playing(48) && naudio::playing(62) && naudio::playing(63), "Reserved source starved");
        native_sound::stop(0);
        require(start(9,center), "Busy admission consumed the sound's retrigger window");
        auto last=ui.last_played_sound[9];
        require(!ui.sound_retrigger_ready(last,last+std::chrono::milliseconds(79)) &&
                 ui.sound_retrigger_ready(last,last+std::chrono::milliseconds(80)), "80ms boundary");
        clear();
        for (int id=1;id<=8;++id) {
            ui.sound_types.vec[id].flags=0x20;
            require(start(id,center), "Protected voice failed");
        }
        ui.sound_types.vec[9].priority=20;
        require(!start(9,center), "Protected 0x20 sample preempted");
        clear();
        for (int id=1;id<=8;++id) {
            ui.sound_types.vec[id].flags=2;
            require(start(id,center), "Ordinary 0x02 sample failed");
        }
        require(start(9,center), "Higher priority could not replace unprotected sample");
        clear();
        std::cout<<"PASS retail attenuation, map edges, fog, gain, CHK mute, priority, reserved channels and retrigger timing\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<e.what()<<'\n';
        return 1;
    }
}
