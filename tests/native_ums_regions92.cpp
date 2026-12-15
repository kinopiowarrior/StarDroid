// Multiple terrain overlays must yield the same path graph as their final bytes.
#define main mapdata92_unused_main
#include "native_ums_mapdata89.cpp"
#undef main
#include <set>

static std::vector<uint64_t> graph92(game_player& player){
    auto& game=player.funcs().game_st;auto& regions=game.regions;std::vector<uint64_t> v;
    auto add=[&](uint64_t n){v.push_back(n);};auto pos=[&](auto p){add(p.x);add(p.y);};auto rect=[&](auto r){pos(r.from);pos(r.to);};
    add(game.map_tile_width);add(game.map_tile_height);rect(regions.tile_bounding_box);
    for(auto t:game.gfx_tiles)add(t.raw_value);
    for(auto index:regions.tile_region_index)add(index);
    add(regions.regions.size());
    for(auto& r:regions.regions){add(r.index);add(r.flags);pos(r.tile_center);rect(r.tile_area);add(r.center.x.raw_value);add(r.center.y.raw_value);rect(r.area);add(r.tile_count);add(r.group_index);
        for(auto* n:r.walkable_neighbors){check(n->index<regions.regions.size()&&n==&regions.regions[n->index],"Invalid walkable region pointer");add(n->index);}add(~uint64_t(0));
        for(auto* n:r.non_walkable_neighbors){check(n->index<regions.regions.size()&&n==&regions.regions[n->index],"Invalid blocked region pointer");add(n->index);}add(~uint64_t(0));}
    add(regions.split_regions.size());for(auto& r:regions.split_regions){check(r.a->index<regions.regions.size()&&r.b->index<regions.regions.size(),"Invalid split region pointer");add(r.mask);add(r.a->index);add(r.b->index);}
    for(auto& list:regions.contours){add(list.size());for(auto& c:list){for(auto n:c.v)add(n);add(c.dir);add(c.flags);}}
    return v;
}
static void overlays92(game_player& player,const Fixture& base){
    auto canonical=base;Bytes terrain=canonical.at("MTXM");load(player,canonical);auto expected=graph92(player);
    auto repeated=base;for(int n=0;n<8;++n)repeated.add("MTXM",terrain);load(player,repeated);
    check(graph92(player)==expected,"Repeated terrain generated accumulated or changed path graphs");
    // Three overlays of decreasing odd lengths preserve previous high bytes/tail.
    auto layered=base;Bytes final=terrain;
    for(int length:{131,49,17}){Bytes overlay(terrain.begin()+200,terrain.begin()+200+length);layered.add("MTXM",overlay);std::copy(overlay.begin(),overlay.end(),final.begin());}
    layered.add("MTXM",{});canonical.set("MTXM",final);load(player,canonical);expected=graph92(player);load(player,layered);
    check(graph92(player)==expected,"Odd/short/empty terrain overlays differ from canonical final terrain");
    std::cout<<"PASS repeated full and odd/short/empty terrain overlays: exact tile IDs, regions, neighbors, split regions and contours\n";
    // A protector can use terrain that is unusable by itself before overwriting
    // it. A checkerboard forces over 5000 intermediate regions; final flat
    // terrain remains ordinary and must not inherit that admission failure.
    uint16_t walk=0,blocked=0;bool haveWalk=false,haveBlocked=false;
    load(player,base);auto& game=player.funcs().game_st;
    for(auto tile:game.gfx_tiles){auto mega=game.cv5.at(tile.group_index()).mega_tile_index[tile.subtile_index()];auto flags=game.mega_tile_flags.at(mega);
        if((flags&tile_t::flag_walkable)&&!(flags&tile_t::flag_partially_walkable)){walk=tile.raw_value;haveWalk=true;}
        if(!(flags&tile_t::flag_walkable)){blocked=tile.raw_value;haveBlocked=true;}}
    check(haveWalk&&haveBlocked,"Fixture lacks two terrain classes");
    auto protectedMap=base;protectedMap.set("DIM ",Bytes{0,1,0,1});Bytes junk(256*256*2),flat(junk.size());
    for(size_t y=0;y<256;++y)for(size_t x=0;x<256;++x){put(junk,(y*256+x)*2,(x+y)%2?walk:blocked,2);put(flat,(y*256+x)*2,walk,2);}
    protectedMap.set("MTXM",junk);protectedMap.add("MTXM",flat);canonical=protectedMap;canonical.set("MTXM",flat);
    load(player,canonical);expected=graph92(player);load(player,protectedMap);check(graph92(player)==expected,"Discarded intermediate terrain prevented final map loading");
    std::cout<<"PASS unusable intermediate checkerboard is overwritten before path generation; final graph equals flat canonical terrain\n";
}
static void corpus92(game_player& player,const char* path){
    data_loading::mpq_file<> archive{a_string(path)};a_vector<uint8_t> data;archive(data,"staredit/scenario.chk");Bytes raw(data.begin(),data.end());
    load(player,raw);auto expected=graph92(player);size_t regions=player.funcs().game_st.regions.regions.size();
    Bytes merged(player.funcs().game_st.map_tile_width*player.funcs().game_st.map_tile_height*2),canonical;int copies=0;
    std::set<size_t> visited;
    for(size_t at=0;at+8<=raw.size();){if(!visited.insert(at).second)break;int32_t length=int32_t(get(raw,at+4));int64_t next=int64_t(at)+8+length;
        if(next<0||uint64_t(next)>raw.size())break;if(length<0){at=size_t(next);continue;}
        std::string tag(reinterpret_cast<char*>(raw.data()+at),4);
        if(tag=="MTXM"){++copies;std::copy_n(raw.begin()+at+8,std::min(size_t(length),merged.size()),merged.begin());}
        else canonical.insert(canonical.end(),raw.begin()+at,raw.begin()+at+8+length);at+=8+length;
    }
    canonical.insert(canonical.end(),{'M','T','X','M'});put(canonical,canonical.size(),merged.size());append(canonical,merged);load(player,canonical);
    check(graph92(player)==expected,"Actual protected map differs from its equivalent single terrain section");
    std::cout<<"PASS actual corpus "<<path<<": MTXM copies="<<copies<<" finalRegions="<<regions<<" exact canonical path graph\n";
}
int main(int argc,char**argv){try{check(argc>=2,"Usage: native_ums_regions92 CORE_MPQS [CORPUS_MAP ...]");game_player player((const char*)argv[1]);Fixture base("app/src/main/assets/native/weave.scx");overlays92(player,base);for(int i=2;i<argc;++i)corpus92(player,argv[i]);std::cout<<"PASS "<<checks<<" terrain-overlay92 checks\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
