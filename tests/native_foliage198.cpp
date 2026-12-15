#define main retained_placement158_main
#include "native_placement158.cpp"
#undef main

int main() {
    try {
        auto f = std::make_unique<Fixture158>();
        auto& ui = *f->ui;
        auto* gasType = f->type(U::Resource_Vespene_Geyser,128,64,unit_type_t::flag_building|unit_type_t::flag_resource);
        auto* gas = f->spawn(gasType->id,{320,288},gasType->flags,11);
        ui.st.player_units[11].push_front(*gas);
        const auto blocked = [&](int x,int y){return ui.foliage_resource_tiles198[size_t(y)*ui.game_st.map_tile_width+x]!=0;};
        auto update = [&]{const auto before=f->snapshot();ui.update_foliage_resources198();require(before==f->snapshot(),"Scenery changed simulation/RNG");};
        update();
        for (int y=7;y<=10;++y) for (int x=7;x<=12;++x)
            require(blocked(x,y)==(x>=8&&x<12&&y>=8&&y<10),"Resource footprint boundary mismatch");
        for(auto& t:ui.st.tiles)t.visible=1;
        gas->sprite->visibility_flags &= ~1u;f->move(gas,{640,288});++ui.st.current_frame;update();
        require(blocked(8,8)&&!blocked(18,8),"Hidden resource movement leaked into scenery");
        f->tile(8,8).visible=0;++ui.st.current_frame;update();
        require(!blocked(8,8),"Observed empty footprint stayed blocked");
        ui.fog_player=-1;update(); require(blocked(18,8)&&!blocked(8,8),"All-vision resource footprint missing");
        ui.st.player_units[11].remove(*gas);update();require(!blocked(18,8),"Depleted resource stayed blocked");
        std::cout<<"PASS 4x2 resource footprint, remembered/fresh fog, removal, observable mode and simulation identity\n";
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
