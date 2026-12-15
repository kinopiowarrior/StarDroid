// Original MPQs supplied at runtime. These tests use the production renderer and save codec.
#define main other_trigger_fixture_main
#include "native_ums_triggers89.cpp"
#undef main

int main(int argc, char** argv) {
    try {
        check(argc == 2, "Supply the core MPQ directory");
        const std::string dir = argv[1];
        open_archive(0,dir+"/StarDat.mpq");
        open_archive(1,dir+"/BrooDat.mpq");
        open_archive(2,dir+"/patch_rt.mpq");
        setup();
        auto& ui = *g_campaign;
        ui.fog_player = 0;
        ui.st.alliances[0][1] = 0;
        for (auto& tile : ui.st.tiles) { tile.explored &= ~1; tile.visible |= 1; }
        auto* marine = make(U::Terran_Marine,1,{950,1050});
        auto* dragoon = make(U::Protoss_Dragoon,1,{1150,1050});
        marine->sprite->visibility_flags = dragoon->sprite->visibility_flags = 1;
        ui.screen_pos = marine->position - xy(320,220);
        std::vector<uint8_t> pixels(640*480,253);

        ui.draw_selection_circle(marine->sprite,marine,pixels.data(),640);
        check(std::count(pixels.begin(),pixels.end(),98) == 24 && std::count(pixels.begin(),pixels.end(),173) == 48,
              "Enemy Marine ring lost its original two palette shades");
        ui.flash_target(marine);
        ui.flash_target(dragoon);
        const int start = ui.st.current_frame;
        for (int t = 0; t <= 31; ++t) {
            ui.st.current_frame = start+t;
            bool on = t < 7 || (t >= 15 && t < 23);
            check(bool(ui.selection_flash_unit(marine->sprite)) == on &&
                  bool(ui.selection_flash_unit(dragoon->sprite)) == on, "Independent unit feedback phases");
        }
        ui.rescue_flashes[marine->sprite->index] = {ui.get_unit_id(marine),ui.st.current_frame,true};
        check(ui.selection_color_offset(marine) == 16, "Transmission relationship");
        const int speech = ui.st.current_frame;
        for (int t=0;t<45;++t) {
            ui.st.current_frame = speech+t;
            bool on = t < 5 || (t >= 13 && t < 21) || (t >= 29 && t < 37);
            check(bool(ui.selection_flash_unit(marine->sprite)) == on, "Transmission phase");
        }
        ui.rescue_flashes[marine->sprite->index] = {ui.get_unit_id(marine),ui.st.current_frame,true};
        marine->sprite->visibility_flags = 0;
        ui.poll_events();
        marine->sprite->visibility_flags = 1;
        check(!ui.selection_flash_unit(marine->sprite),"Transmission ring returned after loss of sight");

        const xy point = ui.screen_pos + xy(320,220);
        ui.show_marker(point);
        check(ui.marker_pos == point+xy(1,1), "Ground marker anchor");
        const int marker = ui.st.current_frame;
        for (int t=0;t<=5;++t) {
            ui.st.current_frame = marker+t;
            ui.draw_cursor_marker(pixels.data(),640);
            check((ui.marker_start >= 0) == (t < 5),"Ground marker lifetime");
        }

        auto* building = make(U::Terran_Barracks,1,{1200,1230});
        ui.screen_pos = building->position - xy(320,220);
        building->sprite->visibility_flags = 1;
        ui.snapshot_fog_sprite(building->sprite,building);
        const auto index = building->sprite->index;
        const auto id = ui.get_unit_id(building);
        const xy origin = building->position;
        ui.current_selection_add(building);
        building->sprite->visibility_flags = 0;
        auto frame = [&]() {
            std::fill(pixels.begin(),pixels.end(),97);
            ui.draw_sprites(pixels.data(),640);
            return pixels;
        };
        auto before = frame();
        check(ui.current_selection.empty(),"Lost building retained selection");
        check(ui.flash_remembered_at223(origin),"Rally missed observed building");
        ui.fog_flashes223.clear();
        native_save::HostState host;
        auto saved = native_save::save(ui,&ui,host);
        native_save::restore(ui,&ui,saved);
        building = ui.get_unit(id);
        check(building && frame() == before && ui.fog_snapshots[index].observed.hd_trusted,
              "Save did not restore the observed image and tint");
        building->sprite->position = origin + xy(180,0);
        ui.u_unset_status_flag(building,unit_t::status_flag_grounded_building);
        check(!ui.unit_persists_in_fog(building) && frame() == before,"Fog moved with lifted building");
        ui.kill_unit(building);
        ++ui.st.current_frame;
        frame();
        auto& snap = ui.fog_snapshots[index];
        check(snap.valid && snap.observed.position == origin,"Destruction disclosed in fog");
        auto tile = ui.observed_footprint197({snap.observed.unit_type,origin,1,false}).from;
        ui.st.tiles[tile.y*ui.game_st.map_tile_width+tile.x].visible &= ~1;
        ++ui.st.current_frame;
        frame();
        check(!snap.valid,"Footprint edge failed to clear the old building");

        const std::pair<U,ImageTypes> engines[] = {
            {U::Terran_Wraith,ImageTypes::IMAGEID_Wraith_Engines},
            {U::Protoss_Scout,ImageTypes::IMAGEID_Scout_Engines},
            {U::Terran_Valkyrie,ImageTypes::IMAGEID_Valkyrie_Engines},
            {U::Protoss_Corsair,ImageTypes::IMAGEID_Corsair_Engines}
        };
        for (auto entry : engines) for (int cloaked : {0,1}) {
            auto* u = make(entry.first,0,{1450,1350});
            auto context = ui.make_thingy_setter(ui.iscript_unit,u);
            if (cloaked) ui.cloak_unit(u);
            ui.sprite_run_anim(u->sprite,iscript_anims::Walking);
            auto* layer = ui.find_image(u->sprite,entry.second,entry.second);
            check(layer && ui.i_flag(layer,image_t::flag_hidden) == bool(cloaked), "Aircraft engine cloak inheritance");
        }

        for (int owner : {0,1}) {
            auto* real = make(U::Terran_Marine,owner,{800,800});
            auto* copy = ui.create_hallucination(real,owner);
            ui.show_unit(copy);
            ui.screen_pos = copy->position - xy(320,220);
            copy->sprite->visibility_flags = 1;
            ui.prepare_visible_sprites127();
            auto draw = [&](bool manual) {
                auto& body = *copy->sprite->main_image;
                auto previous = body.modifier;
                if (manual) body.modifier = 16;
                std::fill(pixels.begin(),pixels.end(),97);
                ui.draw_sprite(copy->sprite,pixels.data(),640);
                body.modifier = previous;
                return pixels;
            };
            auto actual = draw(false), blue = draw(true);
            check((actual == blue) == (owner == 0),"Owner-specific hallucination color");
            check(copy->sprite->main_image->modifier == 0,"Rendering altered synchronized image");
        }
        std::cout << "PASS " << checks << " actual-game visual parity checks\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
