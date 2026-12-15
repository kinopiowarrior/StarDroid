#include "bwgame.h"
#include <iostream>
using namespace bwgame;
int main(int argc,char** argv){try{
 game_player player((const char*)argv[1]);data_loading::mpq_file<> archive{a_string(argv[2])};a_vector<uint8_t> raw;archive(raw,"staredit/scenario.chk");
 game_load_functions load(player.st());load.setup_info.create_no_units=true;load.load_map_data(raw.data(),raw.size(),{},false);auto f=player.funcs();size_t units=0;for(auto& p:player.st().player_units)for(auto& u:p)++units;
 std::cout<<"units="<<units<<" tileset="<<f.game_st.tileset_index<<" cv5="<<f.game_st.cv5.size()<<" vf4="<<f.game_st.vf4.size()<<" reachable="<<f.is_reachable(xy{466,1072},xy{656,1072})<<"\n";
 for(int x=432;x<=704;x+=16){auto at=f.tile_index({x,1072});auto tile=f.game_st.gfx_tiles.at(at);auto* region=f.get_region_at({x,1072});bool valid=tile.group_index()<f.game_st.cv5.size();auto mega=player.st().tiles_mega_tile_index.at(at);
 std::cout<<x<<":walk="<<f.is_walkable({x,1072})<<",rawtile="<<tile.raw_value<<",group="<<tile.group_index()<<",validGroup="<<valid<<",mega="<<mega<<",flags="<<player.st().tiles.at(at).flags<<",region="<<region->index<<",groupidx="<<region->group_index<<"\n";}
 return 0;
}catch(const std::exception& e){std::cerr<<"ERROR "<<e.what()<<"\n";return 1;}}
