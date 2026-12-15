#include "native_fixture.h"

// Constant, unequal stereo samples make swapped lanes or a downmix visible.
static std::vector<uint8_t> tone(int channels) {
    std::vector<uint8_t> bytes(44 + 16 * channels);
    auto put = [&](size_t offset, uint32_t value, size_t count) {
        for (size_t i = 0; i < count; ++i) bytes[offset+i] = value >> (8*i);
    };
    memcpy(bytes.data(), "RIFF", 4);
    put(4, bytes.size()-8, 4);
    memcpy(bytes.data()+8, "WAVEfmt ", 8);
    put(16, 16, 4); put(20, 1, 2); put(22, channels, 2);
    put(24, 22050, 4); put(28, 44100 * channels, 4);
    put(32, 2 * channels, 2); put(34, 16, 2);
    memcpy(bytes.data()+36, "data", 4);
    put(40, bytes.size()-44, 4);
    for(size_t i = 44; i < bytes.size(); i += 2 * channels) {
        put(i, 12000, 2);
        if(channels == 2) put(i+2, uint16_t(-6000), 2);
    }
    return bytes;
}

static void prepare(ui_functions& ui, int channels) {
    const auto sample = tone(channels);
    ui.has_loaded_sound.assign(1, true);
    ui.loaded_sounds.resize(1);
    ui.loaded_sounds[0] = native_sound::load_wav(sample.data(), sample.size());
    ui.loaded_sound_paths102 = ui.sound_filenames = {"pan.wav"};
    ui.last_played_sound.resize(1);
    ui.sound_types.vec.resize(1);
    ui.sound_types.vec[0].id = Sounds(0);
    ui.sound_types.vec[0].min_volume = 99; // Keep the test source audible at every distance.
    ui.sound_channels.resize(34);
    ui.global_volume = 100;
    ui.fog_player = -1;
}

static void check_sample(int channels, int centibels, int pan) {
    int16_t output[2]{};
    naudio::mix(output, 1, 22050);
    const double gain = std::pow(10., centibels/2000.);
    const double quiet = std::abs(pan) == 10000 ? 0 : std::pow(10., -std::abs(pan)/2000.);
    const double left = 12000 * gain * (pan > 0 ? quiet : 1);
    const double right = (channels == 2 ? -6000 : 12000) * gain * (pan < 0 ? quiet : 1);
    require(std::abs(output[0]-left) <= 2 && std::abs(output[1]-right) <= 2,
            "Incorrect stereo PCM balance");
}

int main() {
    try {
        auto fixture = std::make_unique<Fixture>();
        auto& ui = *fixture->ui;
        ui.create_window = false;
        ui.resize(640, 480);
        auto* source = fixture->unit(UnitTypes::Terran_Marine);
        fixture->game.map_width = 8192; // The widest pan offsets are over 80 map tiles away.
        const std::pair<int,int> boundaries[] = {{0,0},{2,0},{3,100},{5,100},
            {6,300},{10,300},{11,600},{20,600},{21,1000},{40,1000},
            {41,5000},{80,5000},{81,10000}};
        int cases = 0;
        for (int width : {640, 960}) for(int channels : {1,2}) {
            ui.resize(width, 480);
            ui.screen_pos = {3207,100}; // Include a camera origin between tile boundaries.
            prepare(ui, channels);
            int center = (ui.screen_pos.x + width/2) / 32;
            for(auto [tiles, amount] : boundaries) for(int sign : {-1,1}) {
                for(int pixel : {0,31}) for(bool with_unit : {false,true}) {
                    int x = (center + sign * tiles) * 32 + pixel;
                    ui.last_played_sound[0] = {};
                    ui.ui_functions::play_sound(0, xy(x,180), with_unit ? source : nullptr, false);
                    check_sample(channels, -20, sign * amount);
                    ui.set_volume(50);
                    check_sample(channels, -602, sign * amount);
                    for(int ch=0; ch<32; ++ch) native_sound::stop(ch);
                    ui.set_volume(100);
                    ++cases;
                }
            }
            // Local interface cues and acknowledgements intentionally have no world position.
            for(auto owner : {static_cast<unit_t*>(nullptr),source}) {
                ui.last_played_sound[0] = {};
                ui.ui_functions::play_sound(0, ui.global_sound_position(), owner, false);
                check_sample(channels, -20, 0);
                for(int ch=0; ch<32; ++ch) native_sound::stop(ch);
            }
            require(ui.play_notification151(0, ui.ready_sound_channel151), "Missing notification");
            check_sample(channels, -20, 0);
            native_sound::stop(ui.ready_sound_channel151);
        }
        std::cout << "PASS " << cases << " positional stereo mixes and gain changes, plus centered UI and notification audio\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
