#pragma once
static void write_terrain(play_ui& g,const char* filename) {
    std::ofstream out(filename);
    const auto& geom=g.game_st.regions;
    out<<g.game_st.map_tile_width<<" "<<g.game_st.map_tile_height<<" "<<geom.regions.size()<<" "<<geom.split_regions.size()<<"\n";
    for(auto n:geom.tile_region_index)out<<int(n&65535)<<" ";
    out<<"\n";
    for(auto t:g.st.tiles)out<<t.flags<<" ";
    out<<"\n";
    for(auto& b:geom.split_regions)out<<b.mask<<" "<<b.a->index<<" "<<b.b->index<<"\n";
    for(auto& reg:geom.regions){
        out<<reg.index<<" "<<reg.flags<<" "<<reg.group_index<<" "<<reg.tile_count<<" "<<reg.center.x.raw_value<<" "<<reg.center.y.raw_value;
        out<<" "<<reg.area.from.x<<" "<<reg.area.from.y<<" "<<reg.area.to.x<<" "<<reg.area.to.y;
        out<<" "<<reg.walkable_neighbors.size()<<" "<<reg.non_walkable_neighbors.size();
        for(auto* next:reg.walkable_neighbors)out<<" "<<next->index;
        for(auto* next:reg.non_walkable_neighbors)out<<" "<<next->index;
        out<<"\n";
    }
    for(auto& side:geom.contours){
        out<<side.size()<<"\n";
        for(auto& c:side)out<<c.v[0]<<" "<<c.v[1]<<" "<<c.v[2]<<" "<<c.dir<<" "<<int(c.flags)<<"\n";
    }
    for(auto m:g.st.tiles_mega_tile_index)out<<m<<" ";
    out<<"\n";
    for(auto& v:g.game_st.vf4)for(auto f:v.flags)out<<f<<" ";
    out<<"\n";
    check(out.good(),"Terrain output failed");
}
