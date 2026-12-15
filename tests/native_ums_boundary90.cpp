// Real map footprints must never index the tile mask outside map bounds.
#define main triggers89_main
#include "native_ums_triggers89.cpp"
#undef main
int main(int argc,char** argv){try{
    check(argc==2,"Usage: native-ums-boundary90 CORE_MPQS");std::string p=argv[1];
    open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    setup();int w=g_ui->game_st.map_tile_width,h=g_ui->game_st.map_tile_height;
    auto* ut=g_ui->get_unit_type(U::Terran_Command_Center);
    for(xy position:{xy(0,0),xy(1,1),xy(w*32-1,1),xy(1,h*32-1),xy(w*32-1,h*32-1),xy(320,320),xy(-160,-160),xy((w+8)*32,(h+8)*32)}){
        std::vector<int> flags;for(auto& tile:g_ui->st.tiles){flags.push_back(tile.flags);tile.flags&=~tile_t::flag_occupied;}
        g_ui->set_unit_tiles_occupied(ut,position);
        int originX=position.x/32-ut->placement_size.x/64,originY=position.y/32-ut->placement_size.y/64;
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            bool inside=x>=originX&&x<originX+ut->placement_size.x/32&&y>=originY&&y<originY+ut->placement_size.y/32;
            check(bool(g_ui->st.tiles[y*w+x].flags&tile_t::flag_occupied)==inside,"Edge footprint masks wrong tiles");
        }
        g_ui->set_unit_tiles_unoccupied(ut,position);
        for(size_t i=0;i<flags.size();++i){check(!(g_ui->st.tiles[i].flags&tile_t::flag_occupied),"Unoccupied footprint left tiles set");g_ui->st.tiles[i].flags=flags[i];}
    }
    // An editor record whose collision box extends off-map may be discarded;
    // it must return cleanly rather than throwing in the occupancy mask.
    auto* invalid=g_ui->create_initial_unit(ut,xy(w*32-1,16),0);
    if(invalid)g_ui->kill_unit(invalid);
    // A Command Center's collision box fits at this x, while its four-tile
    // placement footprint starts one tile outside the left edge. Exercise the
    // actual unit lifecycle without requiring the edge terrain to be buildable.
    xy edgePosition(ut->dimensions.from.x,320);
    check(edgePosition.x/32-ut->placement_size.x/64<0,"Fixture does not cross the placement edge");
    check(g_ui->is_in_map_bounds(ut,edgePosition),"Fixture collision box is outside map");
    auto* edge=g_ui->create_completed_unit(ut,edgePosition,0);
    check(edge&&!g_ui->unit_dying(edge),"Valid collision-box edge building was discarded");
    auto id=g_ui->get_unit_id(edge);auto save=save_game();restore_game(save);edge=g_ui->get_unit(id);
    check(edge&&!g_ui->unit_dying(edge),"Edge building failed save roundtrip");
    g_ui->kill_unit(edge);for(int i=0;i<100;++i)native_step();
    close_game();std::cout<<"PASS "<<checks<<" edge occupancy, create/remove and save checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
