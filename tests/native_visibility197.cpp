// Exercise the production minimap and tile preview without giving the viewer access to hidden changes.
#define main previous_placement_main
#include "native_placement158.cpp"
#undef main

static void hidden_building() {
    auto f = std::make_unique<Fixture158>();
    auto& ui = *f->ui;
    ui.minimap_terrain = false;
    ui.tileset_img.dark_pcx.data.assign(32 * 256, 0);
    ui.img.player_minimap_colors[1] = 71;
    ui.st.players[1].color = 1;
    ui.img.player_minimap_colors[0] = 73;
    f->type(U::Terran_Barracks, 128, 96);
    auto* b = f->spawn(U::Terran_Barracks, {320, 336}, unit_type_t::flag_building, 1);
    b->status_flags |= unit_t::status_flag_grounded_building;
    ui.st.player_units[1].push_front(*b);
    std::array<uint8_t, 32 * 32> pixels{};
    auto draw = [&] {
        pixels.fill(0);
        ui.draw_minimap_pixels(pixels.data(), 32, {{0,0},{32,32}}, false);
        ++ui.st.current_frame;
    };
    draw();
    uint8_t color = pixels[9 * 32 + 8];
    require(color != 0, "Visible building missing");
    for (auto& t : ui.st.tiles) t.visible = 1;
    b->sprite->visibility_flags &= ~1u;
    f->move(b, {640, 336});
    ui.st.player_units[1].remove(*b);
    b->owner = 2;
    ui.st.player_units[2].push_front(*b);
    draw();
    require(pixels[9 * 32 + 8] == color, "Hidden move or capture changed last-seen marker");
    require(pixels[9 * 32 + 18] == 0, "Hidden building appeared at new location");
    ui.st.player_units[2].remove(*b);
    draw();
    require(pixels[9 * 32 + 8] == color, "Unseen destruction erased marker");
    f->tile(8,9).visible = 0;
    draw();
    require(pixels[9 * 32 + 8] == 0, "Revisiting empty footprint did not remove ghost");
    ui.st.player_units[2].push_front(*b);
    f->move(b, {320,336});
    b->sprite->visibility_flags |= 1;
    draw();
    f->tile(8,9).visible = 1;
    b->sprite->visibility_flags &= ~1u;
    ui.st.player_units[2].remove(*b);
    ui.st.current_frame = 0;
    draw();
    require(pixels[9 * 32 + 8] == 0, "Future marker survived rewind");

    // Own mobile units use self vision, while a hidden enemy mobile unit leaves no ghost.
    ui.tileset_img.own_minimap_color = 77;
    auto* mobile = f->spawn(U::Terran_Marine, {512,512}, 0, 0);
    ui.st.player_units[0].push_front(*mobile);
    mobile->sprite->visibility_flags = 2;
    ui.st.shared_vision[0] = 1;
    draw();
    require(pixels[15 * 32 + 15] == 77, "Own mobile unit disappeared under self vision");
    ui.st.shared_vision[0] = 0;
    draw();
    require(pixels[15 * 32 + 15] == 0, "Disabled self vision disclosed a mobile unit");
    ui.fog_player = 1;
    draw();
    require(pixels[15 * 32 + 15] != 0, "Replay viewer failed to see a visible mobile unit");
    mobile->sprite->visibility_flags = 1;
    draw();
    require(pixels[15 * 32 + 15] == 0, "Enemy mobile unit left a ghost");
    ui.st.player_units[0].remove(*mobile);
}

static void remembered_resources() {
    auto f = std::make_unique<Fixture158>();
    auto& ui = *f->ui;
    auto* gasType = f->type(U::Resource_Vespene_Geyser, 128, 64, unit_type_t::flag_building | unit_type_t::flag_resource);
    auto* gas = f->spawn(gasType->id, {320,288}, gasType->flags, 11);
    gas->status_flags |= unit_t::status_flag_grounded_building;
    ui.st.player_units[11].push_front(*gas);
    auto* refinery = f->type(U::Terran_Refinery,128,64);
    auto queryGas = [&](int x) { return f->query(refinery, x, 8, false).any_clear(); };
    require(queryGas(8), "Visible geyser rejected");
    ++ui.st.current_frame;
    for (auto& t : ui.st.tiles) t.visible = 1;
    gas->sprite->visibility_flags &= ~1u;
    f->move(gas, {640,288});
    require(queryGas(8), "Remembered geyser rejected");
    require(!queryGas(18), "Never-seen geyser leaked into placement");
    auto* depot = f->type(U::Terran_Command_Center, 96, 64, unit_type_t::flag_building | unit_type_t::flag_resource_depot);
    require(f->query(depot, 8, 8, false).any_blocked(), "Remembered resource ignored by depot preview");
    require(!f->query(depot, 18, 8, false).any_blocked(), "Hidden live resource leaked into depot preview");
    ui.st.player_units[11].remove(*gas);
    ++ui.st.current_frame;
    f->tile(8,8).visible = 0;
    require(!queryGas(8), "Removed geyser still remembered after scouting");
    require(!f->query(depot, 8, 8, false).any_blocked(), "Scouted empty footprint still blocked depot");
}

static void terrain_samples() {
    auto f = std::make_unique<Fixture158>();
    auto& ui = *f->ui;
    ui.fog_player = -1;
    ui.st.tiles_mega_tile_index.assign(32 * 32, 0);
    for (int tileset = 0; tileset < 2; ++tileset) {
        auto& source = ui.all_tileset_img[tileset];
        source.vx4.resize(1);
        source.vr4.resize(1);
        source.vx4[0].images.fill(0);
        std::memset(source.vr4[0].bitmap.data(), 41 + tileset, 64);
    }
    std::array<uint8_t, 32 * 32> pixels{};
    auto sample = [&] {
        ui.draw_minimap_pixels(pixels.data(), 32, {{0,0},{32,32}}, false);
        return pixels.front();
    };
    ui.invalidate_terrain_images97();
    require(sample() == 41, "Initial terrain sample");
    std::memset(ui.tileset_img.vr4[0].bitmap.data(), 99, 64);
    require(sample() == 41, "Steady frame discarded reusable terrain sample");
    f->game.tileset_index = 1;
    ui.invalidate_terrain_images97();
    require(sample() == 42, "Same-size replacement tileset inherited old sample");
    std::memset(ui.all_tileset_img[1].vr4[0].bitmap.data(), 53, 64);
    ui.invalidate_terrain_images97();
    require(sample() == 53, "Terrain edit did not invalidate sampled color");
}

int main() {
    bool ok = true;
    for (auto test : {hidden_building, remembered_resources, terrain_samples, callback158}) {
        try { test(); }
        catch (const std::exception& error) { std::cerr << error.what() << '\n'; ok = false; }
    }
    if (!ok) return 1;
    std::cout << "PASS hidden building location and owner, unseen destruction, footprint revisit, rewind, remembered refinery and depot previews\n";
    return 0;
}
