// Exercises live HD rendering with controlled, independently colored test textures.
#define main retained_burrow_shadow_main
#include "native_normal197_burrow.cpp"
#undef main
#include "async_fixture159.h"

namespace fs = std::filesystem;

static void bytes(const fs::path &path, const std::vector<uint8_t> &data) {
    std::ofstream f(path, std::ios::binary);
    f.write(reinterpret_cast<const char *>(data.data()), data.size());
    need(f.good(), "fixture write");
}

static void sprite(const fs::path &path, unsigned id, unsigned color, unsigned flags, int offset = 0) {
    auto b = async_fixture159::animation(hd::bodies[id].frames, color);
    size_t rows = 0x158 + b[8] * 12;
    for (unsigned frame = 0; frame < hd::bodies[id].frames; frame++) {
        auto i = rows + frame * 16;
        b[i + 4] = 4 + offset;
        b[i + 6] = 2;
        b[i + 8] = 16;
        b[i + 10] = 16;
        b[i + 12] = flags;
    }
    bytes(path / hd::bodies[id].filename, b);
}

static image_t image198(unit_t *u, unsigned id, unsigned frame) {
    image_t im = *u->sprite->main_image;
    im.image_type = g_ui->get_image_type(ImageTypes(id));
    im.grp = g_ui->global_st.image_grp[id];
    im.frame_index = frame;
    im.flags &= ~(image_t::flag_hidden | image_t::flag_horizontally_flipped | image_t::flag_y_frozen);
    im.modifier = 0;
    im.offset = {};
    return im;
}
struct Draw : hd::SceneSink {
    hd::Pose pose;
    int x{}, y{};
    unsigned draws{};
    bool begin(uint8_t *, size_t, int, int, int, const uint8_t *, bool enabled) override { return enabled; }
    void retire(size_t, size_t) override {}
    void underlay(size_t, size_t) override {}
    void begin_fog() override {}
    void fog(int, int, unsigned) override {}
    void end_fog(const uint8_t *) override {}
    void flush() override {}
    bool sync_indexed(int, int, int, int, const hd::Palette &) override { return true; }
    void rgba_rect(int, int, int, int, uint32_t) override {}
    unsigned opacity = 0;
    bool lit = false, material = false, asShadow = false;
    bool draw(const hd::Pose &p, int a, int b, bool f, const uint8_t *tint, bool shadow,
              const hd::DrawOptions &options, const hd::LightingFrame *l) override {
        opacity = options.opacity;
        asShadow = shadow;
        material = p.material;
        lit = l != nullptr;
        pose = p;
        x = a;
        y = b;
        ++draws;
        return true;
    }
};
static Draw record(image_t &im, const ui_functions::fog_appearance *observed = nullptr) {
    auto &c = *g_ui;
    Draw d;
    std::vector<uint8_t> indexed(W * H, 64);
    hd::LightingFrame lights;
    lights.reset(W * 2, H * 2);
    lights.enabled = true;
    hd::LightingScope lighting(&lights);
    hd::SceneScope scene(&d);
    c.hd2_palette.prepare(c.tileset_img.wpe.data());
    c.hd2_details.begin(true, indexed.data(), W, W, H, H, c.tileset_img.wpe.data());
    need(c.draw_hd2_image(&im, indexed.data(), W, 0, observed), "HD draw declined");
    c.hd2_details.finish_gpu();
    c.hd2_details.release();
    need(d.draws <= 1, "single sprite drew twice");
    return d;
}
int main(int argc, char **argv) {
    try {
        need(argc == 3, "usage: probe retail-mpq-dir empty-fixture-dir");
        fs::path root = argv[2];
        fs::create_directories(root);
        for (int i = 0; i < 3; ++i)
            open_archive(i, std::string(argv[1]) + (i == 0   ? "/StarDat.mpq"
                                                    : i == 1 ? "/BrooDat.mpq"
                                                             : "/patch_rt.mpq"));
        open_archive(3, "app/src/main/assets/native/weave.scx");
        int races[8] = {0, 0}, slots[8] = {1, 2};
        configured_init(W, H, 0, races, slots, 3, true, false, false);
        auto &c = *g_ui;
        unsigned base = 0, alias = 0;
        for (unsigned i = 0; i < hd::body_count && !alias; ++i)
            for (unsigned j = i + 1; j < hd::body_count; ++j) {
                if (hd::bodies[i].frames == hd::bodies[j].frames && hd::bodies[i].frames >= 2) {
                    base = i;
                    alias = j;
                    break;
                }
            }
        auto rel = std::vector<uint8_t>(hd::body_count * 8, 0);
        rel[alias * 8 + 1] = 2;
        rel[alias * 8 + 4] = base & 255;
        rel[alias * 8 + 5] = base >> 8;
        bytes(root / "images.rel", rel);
        sprite(root, base, 0xf800, 1);
        auto pack = hd::read_pack(root.string());
        need(pack->source[alias] == int(base), "missing-direct alias");
        std::cout << "alias base=" << base << " alternate=" << alias
                  << " missing_direct_source=" << pack->source[alias];
        sprite(root, alias, 0x001f, 1, 8);
        pack = hd::read_pack(root.string());
        need(pack->source[alias] == int(base), "canonical animation must win");
        need(pack->get(alias)->poses[0].left == pack->get(base)->poses[0].left, "shared crop");
        std::cout << " both_direct_source=" << pack->source[alias]
                  << " base_left=" << pack->get(base)->poses[0].left
                  << " alias_left=" << pack->get(alias)->poses[0].left << "\n";
        for (unsigned id : {17u, 18u, 122u, 123u, 125u, 132u, 210u, 306u})
            sprite(root, id, 0xf800, id == 17 ? 8 : id == 123 ? 0 : 1);
        rel[123 * 8] = 8;
        bytes(root / "images.rel", rel);
        pack = hd::read_pack(root.string());
        std::atomic_store(&hd::active_pack, std::shared_ptr<const hd::Pack>(pack));
        hd::async_render159 = false;
        auto *drone = create197(UnitTypes::Zerg_Drone);
        need(drone, "drone");
        c.screen_pos = drone->position - xy{W / 2, H / 2};
        auto unlit = image198(drone, 17, 0);
        unlit.modifier = 0;
        auto d = record(unlit);
        need(d.draws == 1 && !d.material && d.lit, "unlit flag must select the diffuse path");
        std::cout << "unlit flags=" << pack->get(17)->source_frame198.flags << " material=" << d.material
                  << " lighting=" << d.lit << "\n";
        auto shadow = image198(drone, 123, 0);
        shadow.modifier = 10;
        drone->sprite->main_image->modifier = 12;
        std::cout << "warp_texture frames=" << hd::bodies[unsigned(ImageTypes::IMAGEID_Warp_Texture)].frames
                  << " imported=" << (pack->source[unsigned(ImageTypes::IMAGEID_Warp_Texture)] >= 0) << "\n";
        for (int t : {0, 4, 8}) {
            drone->sprite->main_image->modifier_data1 = t;
            auto s = record(shadow);
            need(s.opacity == unsigned((t * 255 + 10) / 21) && (t == 0 || s.asShadow), "warp shadow opacity");
            std::cout << "shadow warp_frame=" << t << " draw_shadow=" << s.asShadow
                      << " opacity=" << s.opacity << "\n";
        }
        ui_functions::fog_appearance seen;
        seen.type = drone->sprite->sprite_type;
        seen.warp_frame = 4;
        drone->sprite->main_image->modifier_data1 = 20;
        need(record(shadow, &seen).opacity == 49, "remembered shadow read a live warp phase");
        auto flash = image198(drone, 125, 0);
        flash.modifier = 17;
        for (int phase = 48; phase <= 63; ++phase) {
            flash.modifier_data1 = phase;
            auto f = record(flash);
            static const unsigned expected[16] = {255, 189, 162, 141, 123, 108, 94, 81,
                                                  69,  57,  47,  37,  27,  18,  9,  0};
            need(f.opacity == expected[phase - 48], "warp flash opacity");
            std::cout << "flash phase=" << phase << " opacity=" << f.opacity << "\n";
        }
        for (unsigned id : {122u, 123u})
            for (bool flip : {false, true})
                for (bool frozen : {false, true}) {
                    auto im = image198(drone, id, 0);
                    im.modifier = id == 123 ? 10 : 0;
                    if (flip)
                        im.flags |= image_t::flag_horizontally_flipped;
                    if (frozen) {
                        im.flags |= image_t::flag_y_frozen;
                        im.frozen_y_value = drone->position.y + 19;
                    }
                    auto q = record(im);
                    const auto &classic = im.grp->frame_at105(0);
                    auto expectedX =
                        flip ? int(im.grp->width / 2) - int(classic.offset.x) - int(classic.size.x)
                             : int(classic.offset.x - im.grp->width / 2);
                    int left = (flip ? -q.pose.left - q.pose.width : q.pose.left);
                    if (id == 123) {
                        need(left == 2 * expectedX &&
                                 q.pose.top == 2 * int(classic.offset.y - im.grp->height / 2),
                             "map offset");
                        if (frozen)
                            need(q.y * 2 + q.pose.top == 2 * (im.frozen_y_value - c.screen_pos.y),
                                 "frozen top");
                    } else
                        need(q.pose.left == -6 && q.pose.top == -3, "canvas offset");
                    std::cout << "geom image=" << id << " flags=" << pack->get(id)->source_frame198.flags
                              << " flip=" << flip << " frozen=" << frozen << " cx=" << q.x << " cy=" << q.y
                              << " top=" << q.pose.top << " left=" << left << " grp_left=" << 2 * expectedX
                              << " grp_top=" << 2 * int(classic.offset.y - im.grp->height / 2) << "\n";
                }
        {
            auto im = image198(drone, 132, 0);
            auto baseline = record(im);
            im.offset.y = 2;
            need(record(im).y == baseline.y, "Arbiter engine glow");
            im.offset.y = 3;
            need(record(im).y == baseline.y + 3, "other glow offsets");
            im.offset.y = 2;
            std::cout << "arbiter_glow special_y=2 delta=" << record(im).y - baseline.y << "\n";
            auto bunker = image198(drone, 304, 0);
            auto offset = c.get_image_lo_offset(&bunker, 0, 0);
            auto fire = image198(drone, 306, 0);
            fire.offset = offset;
            auto anchor = record(fire);
            need(anchor.x == baseline.x && anchor.y == baseline.y, "Bunker fire port");
            std::cout << "bunker_fire attachment_x=" << offset.x << " attachment_y=" << offset.y
                      << " retained_dx=" << anchor.x - baseline.x << " retained_dy=" << anchor.y - baseline.y
                      << "\n";
        }
        // Each previously displaced burrow frame must still anchor to the loaded
        // Classic image on both sides, including while its vertical position is frozen.
        const unsigned shadowRanges[][3] = {
            {9, 136, 237}, {14, 272, 288}, {18, 374, 390}, {30, 280, 296}, {922, 408, 424}};
        unsigned orientations = 0;
        for (const auto &range : shadowRanges) {
            for (unsigned frame = range[1]; frame <= range[2]; ++frame) {
                for (bool flipped : {false, true})
                    for (bool frozen : {false, true}) {
                        auto image = image198(drone, range[0], frame);
                        if (flipped)
                            image.flags |= image_t::flag_horizontally_flipped;
                        if (frozen) {
                            image.flags |= image_t::flag_y_frozen;
                            image.frozen_y_value = drone->position.y + 19;
                        }
                        stardroid::remastered::FramePlacement rect;
                        rect.width = image.grp->frame_at105(frame).size.x * 2;
                        c.place_hd_image(&image, stardroid::remastered::Frame::unlit, rect);
                        const auto center = c.hd_image_center(&image);
                        const auto expected = (c.get_image_map_position(&image) - c.screen_pos) * 2;
                        const int left = flipped ? -rect.left - int(rect.width) : rect.left;
                        need(2 * center.x + left == expected.x && 2 * center.y + rect.top == expected.y,
                             "burrow shadow lost its Classic anchor");
                        ++orientations;
                    }
            }
        }
        need(orientations == 680, "all 170 shadow frames must be covered");
        std::cout << "burrow_shadow_anchor_cases=" << orientations << "\n";
        drone->sprite->main_image->modifier = 0;
        c.issue_order(drone, false, c.get_order_type(Orders::Burrowing), {});
        for (int i = 0; i < 100; ++i)
            native_step();
        need(c.u_burrowed(drone), "drone did not burrow");
        unsigned shownShadow = 0;
        for (auto *im : ptr(drone->sprite->images))
            if (im->modifier == 10 && !c.i_flag(im, image_t::flag_hidden))
                ++shownShadow;
        for (auto &tile : c.st.tiles) {
            tile.visible &= ~3u;
            tile.explored &= ~3u;
        }
        drone->sprite->visibility_flags |= 3u;
        drone->detected_flags |= 3u;
        c.fog_player = 0;
        c.my_player = 0;
        auto owner = marker197(drone, true, true);
        c.fog_player = 1;
        c.my_player = 1;
        drone->sprite->visibility_flags |= 2;
        drone->detected_flags |= 2;
        auto detected = marker197(drone, true, true);
        drone->detected_flags &= ~2u;
        auto hidden = marker197(drone, true, true);
        need(owner > 0 && detected > 0 && hidden == 0 && shownShadow == 0,
             "burrow visibility and shadow controls");
        std::cout << "burrow owner=" << owner << " detected=" << detected << " undetected=" << hidden
                  << " shimmer=" << c.unit_has_cloak_shimmer(drone)
                  << " settled_visible_shadows=" << shownShadow << "\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
