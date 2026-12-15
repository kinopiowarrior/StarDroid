// Exercise caller-owned Cartooned artwork through the production asset readers.
// This checks decoding and local presentation state, not campaign/playthrough behavior.
#include "../native/remastered/terrain.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>

namespace hd = stardroid::remastered::live;
namespace asset = stardroid::remastered;
namespace fs = std::filesystem;
static uint64_t checks = 0;
static void check(bool ok, const std::string& why) {
    ++checks;
    if (!ok) throw std::runtime_error(why);
}
struct Hash {
    uint64_t value = UINT64_C(1469598103934665603);
    void add(const void* bytes, size_t count) {
        const auto* p = static_cast<const uint8_t*>(bytes);
        while (count--) { value ^= *p++; value *= UINT64_C(1099511628211); }
    }
    template<class T> void scalar(const T& v) { add(&v, sizeof(v)); }
};
static uint64_t sprite_hash(const hd::Sprite& art) {
    Hash hash;
    hash.add(art.atlas.data(), art.atlas.size() * sizeof(hd::Texel));
    for (const auto& pose : art.poses) {
        hash.scalar(pose.left); hash.scalar(pose.top);
        hash.scalar(pose.width); hash.scalar(pose.height);
    }
    return hash.value;
}
static void shadow_mask_checks(const fs::path& normal, const fs::path& output) {
    std::vector<uint8_t> empty_light(16, 0); empty_light[0] = 1;
    bool rejected = false;
    try { hd::LightTable::parse(empty_light); } catch (const asset::FormatError&) { rejected = true; }
    check(rejected, "Ordinary light table accepted an absent image offset");
    auto skin_light = hd::LightTable::parse(empty_light, true);
    check(skin_light.images.size() == 1 && !skin_light.get(0,0), "Absent Cartooned light gained an emitter");
    empty_light[12] = 1; rejected = false;
    try { hd::LightTable::parse(empty_light, true); } catch (const asset::FormatError&) { rejected = true; }
    check(rejected, "Cartooned light support accepted an offset into its header");
    const auto directory = output / "shadow-mask-fixture";
    fs::create_directories(directory);
    const auto sprite_path = directory / "main_000.anim";
    if (!fs::exists(sprite_path)) fs::create_hard_link(normal / "main_000.anim", sprite_path);
    const auto mask_path = directory / "carbot-hidden-shadows.bin";
    fs::remove(mask_path);
    auto plain = hd::read_pack(directory.string());
    check(plain->count == 1 && !plain->get(1), "Ordinary missing sprites changed behavior");
    std::vector<uint8_t> mask(hd::body_count, 0);
    auto write = [&](const std::vector<uint8_t>& data) {
        fs::remove(mask_path);
        std::ofstream file(mask_path, std::ios::binary);
        file.write(reinterpret_cast<const char*>(data.data()), data.size());
        check(bool(file), "Cannot write shadow mask fixture");
    };
    mask[1] = 1; write(mask);
    auto valid = hd::read_pack(directory.string());
    check(valid->count == 2 && valid->direct_count == 1 && valid->hidden_shadows141[1],
          "Intentional shadow absence did not retain catalog coverage");
    for (unsigned frame=0; frame<hd::bodies[1].frames; ++frame) {
        auto art = valid->get(1,frame);
        check(art && art->poses.size()==1 && art->poses[0].empty() && art->atlas.empty(),
              "Valid hidden shadow did not produce a successful empty draw");
    }
    check(!valid->get(1,hd::bodies[1].frames), "Hidden shadow accepted an invalid frame");
    check(hd::configure(directory.string(), true) == 2, "Cannot activate valid shadow mask");
    auto active = std::atomic_load(&hd::active_pack);
    auto reject = [&]() {
        check(hd::configure(directory.string(), true) == -1 &&
              std::atomic_load(&hd::active_pack) == active, "Invalid shadow mask replaced active art");
    };
    auto bad = mask; bad[0] = 1; write(bad); reject(); // Never hide an ordinary unit.
    bad = mask; bad[1] = 2; write(bad); reject();
    bad = mask; bad.pop_back(); write(bad); reject();
    bad = mask; bad.push_back(0); write(bad); reject();
    write({}); reject();
    fs::remove(mask_path); fs::create_symlink(normal / "images.rel", mask_path); reject();
    fs::remove(mask_path);
    check(hd::select_mode("", false) == 0, "Could not finish shadow mask checks");
}
static void preview(const fs::path& output, const std::shared_ptr<hd::Pack>& normal,
                    const std::shared_ptr<hd::Pack>& carbot) {
    constexpr int cell = 256, width = cell * 2, height = cell * 3;
    std::vector<uint8_t> pixels(width * height * 3, 32);
    const std::array<unsigned, 3> ids{{0, 38, 122}};
    for (unsigned row = 0; row < ids.size(); ++row) for (unsigned style = 0; style < 2; ++style) {
        const auto sprite = (style ? carbot : normal)->get(ids[row], 0, false);
        check(bool(sprite) && !sprite->poses.empty(), "Missing comparison sprite");
        const auto& pose = sprite->poses[0];
        for (int y = 0; y < pose.height; ++y) for (int x = 0; x < pose.width; ++x) {
            const int dx = int(style) * cell + cell / 2 + pose.left + x;
            const int dy = int(row) * cell + cell / 2 + pose.top + y;
            if (dx < int(style) * cell || dx >= int(style + 1) * cell ||
                dy < int(row) * cell || dy >= int(row + 1) * cell) continue;
            const auto& texel = pose.first[y * pose.stride + x];
            const unsigned colors[3] = {texel.r, unsigned(texel.g) * (255 - texel.team) / 255,
                                      unsigned(texel.b) * (255 - texel.team) / 255};
            for (int c = 0; c < 3; ++c) {
                auto& dst = pixels[(dy * width + dx) * 3 + c];
                dst = uint8_t((colors[c] * texel.a + unsigned(dst) * (255 - texel.a) + 127) / 255);
            }
        }
    }
    std::ofstream file(output / "carbot-renderer141.ppm", std::ios::binary);
    file << "P6\n" << width << ' ' << height << "\n255\n";
    file.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
    check(bool(file), "Cannot write private comparison preview");
}
int main(int argc, char** argv) {
    try {
        if (argc==4 && std::string(argv[1])=="--shadow-only") {
            fs::create_directories(argv[3]);
            shadow_mask_checks(argv[2],argv[3]);
            std::cout << "SHADOW_RESULT {\"passed\":true,\"checks\":" << checks << "}\n";
            return 0;
        }
        check(argc == 5, "Usage: renderer141 NORMAL_DIR CARBOT_VIEW IMAGE_IDS OUTPUT_DIR");
        const std::string normal_dir = argv[1], carbot_dir = argv[2];
        const fs::path output = argv[4]; fs::create_directories(output);
        shadow_mask_checks(normal_dir, output);
        std::set<unsigned> overrides;
        std::ifstream id_file(argv[3]); unsigned id;
        while (id_file >> id) check(id < hd::body_count && overrides.insert(id).second,
                                   "Invalid or repeated Cartooned image ID");
        check(id_file.eof() && !overrides.empty(), "Missing Cartooned image IDs");
        hd::set_memory_profile133(hd::BASE133);
        auto normal = hd::read_pack(normal_dir), carbot = hd::read_pack(carbot_dir);
        check(normal->count == hd::body_count && carbot->count == normal->count,
              "Cartooned lost image or alias coverage");
        check(carbot->lights.images.size() == hd::body_count, "Cartooned lighting was not loaded");
        check(normal->bytes == 0 && carbot->bytes == 0, "Pack selection decoded sprites eagerly");
        size_t decoded_frames = 0, compared_frames = 0, compared_pixels = 0;
        size_t altered = 0, shared = 0, aliases = 0, material_frames = 0, hidden_shadows = 0;
        Hash all_frames;
        for (unsigned image = 0; image < hd::body_count; ++image) {
            const int slot = carbot->source[image];
            check(slot >= 0, "Unavailable Cartooned image " + std::to_string(image));
            if (slot != int(image)) { ++aliases; continue; }
            if (carbot->hidden_shadows141[image]) {
                ++hidden_shadows;
                check(overrides.count(image) && hd::bodies[image].modifier == 10,
                      "Only authored Cartooned shadow absences can be hidden");
                check(!carbot->lights.get(image,0), "Absent Cartooned shadow retained a normal emitter");
                for (unsigned frame=0; frame<hd::bodies[image].frames; ++frame) {
                    auto empty=carbot->get(image,frame,true);
                    check(empty && empty->poses.size()==1 && empty->poses[0].empty() && empty->atlas.empty(),
                          "Missing Cartooned shadow fell back to other artwork");
                    asset::FramePlacement placement;
                    check(!carbot->frame_placement133(image,frame,placement), "Hidden shadow emitted light");
                }
                continue;
            }
            const auto anim = carbot->animations[image];
            check(bool(anim) && anim->scale() == 2 && anim->frames().size() == hd::bodies[image].frames,
                  "Cartooned changed simulation frame indexing");
            const auto& baseline = normal->animations[size_t(normal->source[image])];
            check(bool(baseline), "Missing baseline animation");
            const auto first = carbot->get(image, 0, false);
            const auto base_first = normal->get(image, 0, false);
            check(bool(first) && bool(base_first), "Cannot decode first frame");
            const bool different = sprite_hash(*first) != sprite_hash(*base_first);
            if (overrides.count(image)) altered += different;
            else {
                ++shared;
                check(!different, "Unlisted sprite did not retain shared Remastered art");
            }
            // Full-atlas decoding is independent of production cropped-frame decoding.
            // Compare early, middle and final crops in every direct animation.
            const auto whole = anim->decode_sprite();
            const auto& diffuse = whole.diffuse(); const auto* team = whole.teamcolor();
            for (size_t frame = 0; frame < anim->frames().size(); ++frame) {
                auto sprite = carbot->get(image, frame, false);
                check(bool(sprite) && sprite->poses.size() == 1,
                      "Frame decode failed: " + std::to_string(image) + ":" + std::to_string(frame));
                ++decoded_frames;
                check(carbot->get(image, frame, false) == sprite, "Cached crop was decoded again");
                const auto crop = anim->frame_bounds(frame);
                check(sprite->atlas.size() == size_t(crop.width) * crop.height, "Incorrect crop size");
                const auto& pose = sprite->poses[0];
                if (crop.width && crop.height) {
                    const auto& body = hd::bodies[image];
                    const auto expected = asset::place_frame_hd2(anim->frames()[frame],
                        anim->canvas_width_hd() ? anim->canvas_width_hd() : uint16_t(body.grp_width * 4),
                        anim->canvas_height_hd() ? anim->canvas_height_hd() : uint16_t(body.grp_height * 4),
                        0, 0, false);
                    check(pose.left == expected.left && pose.top == expected.top &&
                          pose.width == int(expected.width) && pose.height == int(expected.height),
                          "Runtime crop geometry diverged from authored ANIM metadata");
                    asset::FramePlacement placement;
                    check(carbot->frame_placement133(image, frame, placement) &&
                          placement.left == pose.left && placement.top == pose.top &&
                          int(placement.width) == pose.width && int(placement.height) == pose.height,
                          "Lighting placement differs from sprite placement");
                } else check(pose.empty(), "Empty animation frame gained pixels");
                all_frames.scalar(sprite_hash(*sprite));
                if (frame == 0 || frame == anim->frames().size()/2 || frame + 1 == anim->frames().size()) {
                    ++compared_frames;
                    for (unsigned y = 0; y < crop.height; ++y) for (unsigned x = 0; x < crop.width; ++x) {
                        const auto& p = sprite->atlas[size_t(y) * crop.width + x];
                        const size_t from = (size_t(crop.tex_y + y) * diffuse.width + crop.tex_x + x) * 4;
                        const uint8_t mask = team ? team->rgba[(size_t(crop.tex_y+y)*team->width+crop.tex_x+x)*4] : 0;
                        check(p.r == diffuse.rgba[from] && p.g == diffuse.rgba[from+1] &&
                              p.b == diffuse.rgba[from+2] && p.a == diffuse.rgba[from+3] && p.team == mask,
                              "Cropped decode differs from full atlas");
                        ++compared_pixels;
                    }
                }
                check(carbot->bytes <= hd::memory_limits133(hd::BASE133).sprite_bytes,
                      "Sprite cache exceeded Remastered budget");
            }
            auto material = carbot->get(image, 0, true);
            check(bool(material), "Optional lighting discarded usable Cartooned art");
            material_frames += !material->material.empty();
        }
        check(altered > 100 && shared > 0, "Cartooned view lacks real overrides or shared resources");
        check(carbot->decode_failures == 0, "Cartooned decoding silently fell back");
        preview(output, normal, carbot);
        size_t terrain_frames = 0, terrain_changed = 0;
        for (const char* name : hd::Terrain::names) {
            const std::string relative = std::string("/hd2/tileset/") + name;
            hd::TerrainFile base_tiles, skin_tiles, base_creep, skin_creep;
            base_tiles.open(normal_dir+relative+".dds.vr4", true);
            skin_tiles.open(carbot_dir+relative+".dds.vr4", true);
            base_creep.open(normal_dir+relative+".dds.grp", false);
            skin_creep.open(carbot_dir+relative+".dds.grp", false);
            // Retail Cartooned omits 256 unused Desert tail megatiles. The runner
            // separately checks every stock CV5 reference against the skin count.
            check(base_tiles.size() >= skin_tiles.size() && base_creep.size() == skin_creep.size(),
                  "Unexpected Cartooned terrain indexing");
            bool changed = false;
            for (size_t tile=0; tile<skin_tiles.size(); ++tile) {
                const auto cartoon = skin_tiles.decode(tile);
                check(cartoon.width == 64 && cartoon.height == 64 && cartoon.rgba.size() == 64*64*4,
                      "Cartooned tile dimensions changed");
                // Blank/special tile slots can be identical in both skins.
                // Find an actual changed tile rather than relying on three indices.
                if (!changed) changed = base_tiles.decode(tile).rgba != cartoon.rgba;
                ++terrain_frames;
            }
            for (size_t tile = 0; tile < skin_creep.size(); ++tile) {
                const auto image = skin_creep.decode(tile);
                check(image.width <= 64 && image.height <= 64, "Invalid Cartooned creep geometry");
                ++terrain_frames;
            }
            terrain_changed += changed;
        }
        check(terrain_changed == 8, "Not all terrain sets use Cartooned art");
        // Switching replaces presentation roots without changing the image catalog.
        normal.reset(); carbot.reset();
        size_t switches = 0;
        for (unsigned round = 0; round < 3; ++round) {
            check(hd::select_mode(normal_dir, true) == int(hd::body_count), "Cannot activate Remastered"); ++switches;
            auto old_pack = std::atomic_load(&hd::active_pack);
            auto held = old_pack->get(0, 0, false); check(bool(held), "Cannot retain previous draw");
            const uint64_t old_hash = sprite_hash(*held), identity = held->poses[0].gpu_identity;
            check(hd::select_mode(carbot_dir, true) == int(hd::body_count), "Cannot activate Cartooned"); ++switches;
            auto active = std::atomic_load(&hd::active_pack);
            auto cartoon = active->get(0, 0, false);
            check(cartoon && sprite_hash(*cartoon) != old_hash, "Style change retained Remastered frame");
            check(cartoon->poses[0].gpu_identity != identity, "Styles reused GPU texture identity");
            check(sprite_hash(*held) == old_hash, "Switch invalidated an in-flight frame");
            check(hd::select_mode(carbot_dir, false) == int(hd::body_count), "Cannot switch to Classic"); ++switches;
            check(!std::atomic_load(&hd::active_pack), "Classic retained active Cartooned presentation");
            const auto state = active->memory_stats133();
            check(state.decoded_bytes == 0 && state.decoded_entries == 0 && state.mapped_bytes == 0 &&
                  state.mapped_count == 0 && state.cache_limit == 0, "Classic did not purge Cartooned caches");
            check(hd::select_mode(carbot_dir, true) == int(hd::body_count), "Cannot restore Cartooned"); ++switches;
            auto restored = std::atomic_load(&hd::active_pack)->get(0, 0, false);
            check(restored && sprite_hash(*restored) == sprite_hash(*cartoon), "Restored style changed pixels");
            check(restored->poses[0].gpu_identity != cartoon->poses[0].gpu_identity,
                  "Restored frame reused a retired GPU texture identity");
        }
        check(hd::select_mode("", false) == 0, "Cannot clear presentation");
        std::cout << "RESULT {\"passed\":true,\"checks\":" << checks
                  << ",\"images\":" << hd::body_count << ",\"aliases\":" << aliases
                  << ",\"hiddenShadows\":" << hidden_shadows
                  << ",\"manifestImages\":" << overrides.size() << ",\"alteredFirstFrames\":" << altered
                  << ",\"sharedImages\":" << shared << ",\"decodedFrames\":" << decoded_frames
                  << ",\"comparedFrames\":" << compared_frames << ",\"comparedPixels\":" << compared_pixels
                  << ",\"materialFrames\":" << material_frames << ",\"terrainFrames\":" << terrain_frames
                  << ",\"terrainSetsChanged\":" << terrain_changed << ",\"modeSwitches\":" << switches
                  << ",\"outputHash\":\"" << std::hex << all_frames.value << "\"}\n";
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
