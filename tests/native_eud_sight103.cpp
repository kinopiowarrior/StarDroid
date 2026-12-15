// Native production vision with synthetic terrain; no proprietary game assets.
#include "../native-engine/bwgame.h"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace bwgame;
static size_t checks=0, legacy_cases=0;
static void need(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
// Unchanged test102 consumer retained as a differential oracle for range0..11.
struct legacy_sight102 : state_functions {
 explicit legacy_sight102(state& s):state_functions(s){}
	void reveal_sight_at_legacy102(xy pos, int range, int reveal_to, bool in_air) {
		// Retail rejects the unsigned visibility mask before reading the sight
		// table. Do not truncate high player bits into a different reveal mask.
		if (uint32_t(reveal_to) > 0xffu) return;
		if (range < 0 || size_t(range) >= game_st.sight_values.size())
			error("Unsupported sight range %d used by vision (supported range 0-11)", range);
		int visibility_mask = ~reveal_to;
		int height_mask = 0;
		if (!in_air) {
			int height = get_ground_height_at(pos);
			if (height == 2) height_mask = tile_t::flag_very_high;
			else if (height == 1) height_mask = tile_t::flag_very_high | tile_t::flag_high;
			else height_mask = tile_t::flag_very_high | tile_t::flag_high | tile_t::flag_middle;
		}
		const size_t max_width = 11 * 2 + 3;
		std::array<uint32_t, max_width * max_width> vision_propagation;
		uint32_t required_tile_mask = (uint32_t)height_mask << 16 | (uint32_t)(uint8_t)~visibility_mask << 8 | (uint32_t)(uint8_t)~visibility_mask;
		const auto& sight_vals = game_st.sight_values.at(range);
		size_t tile_x = (size_t)pos.x / 32;
		size_t tile_y = (size_t)pos.y / 32;
		tile_t* base_tile = &st.tiles[tile_x + tile_y*game_st.map_tile_width];
		if (!in_air) {
			size_t index = 0;
			size_t end = sight_vals.min_mask_size;
			for (; index != end; ++index) {
				const auto& cur = sight_vals.maskdat[index];
				vision_propagation[index] = 0xff;
				if (tile_x + cur.x >= game_st.map_tile_width) continue;
				if (tile_y + cur.y >= game_st.map_tile_height) continue;
				auto& tile = base_tile[cur.relative_tile_index];
				tile.visible &= visibility_mask;
				tile.explored &= visibility_mask;
				vision_propagation[index] = (uint32_t)tile.flags << 16 | (uint32_t)tile.explored << 8 | (uint32_t)tile.visible;
			}
			end += sight_vals.ext_masked_count;
			for (; index != end; ++index) {
				const auto& cur = sight_vals.maskdat[index];
				vision_propagation[index] = 0xff;
				if (tile_x + cur.x >= game_st.map_tile_width) continue;
				if (tile_y + cur.y >= game_st.map_tile_height) continue;
				if (vision_propagation[cur.prev] & required_tile_mask) {
					if (cur.prev2 == (size_t)~0 || (vision_propagation[cur.prev2] & required_tile_mask)) continue;
				}
				auto& tile = base_tile[cur.relative_tile_index];
				tile.visible &= visibility_mask;
				tile.explored &= visibility_mask;
				vision_propagation[index] = (uint32_t)tile.flags << 16 | (uint32_t)tile.explored << 8 | (uint32_t)tile.visible;
			}
		} else {
			// This seems bugged; even for air units, if you only traverse ext_masked_count nodes,
			// then you will still miss out on the min_mask_size (9) last ones
			auto* cur = sight_vals.maskdat.data();
			auto* end = cur + sight_vals.ext_masked_count;
			for (; cur != end; ++cur) {
				if (tile_x + cur->x >= game_st.map_tile_width) continue;
				if (tile_y + cur->y >= game_st.map_tile_height) continue;
				auto& tile = base_tile[cur->relative_tile_index];
				tile.visible &= visibility_mask;
				tile.explored &= visibility_mask;
			}
		}
	}

};
struct scene {
 std::unique_ptr<global_state> global{new global_state{}};
 std::unique_ptr<game_state> game{new game_state{}};
 std::unique_ptr<state> st{new state{}};
 std::unique_ptr<game_load_functions> f;
 scene(unsigned w=80,unsigned h=80){
  st->global=global.get();st->game=game.get();
  game->map_tile_width=w;game->map_tile_height=h;game->map_width=w*32;game->map_height=h*32;
  game->gfx_tiles.resize(w*h);game->cv5.resize(1);game->vf4.resize(1);
  st->tiles.resize(w*h);st->shared_vision[0]=1;
  f.reset(new game_load_functions(*st));f->generate_sight_values();clear();
  game->unit_types.vec.resize(228);
  for(unsigned i=0;i<228;++i)game->unit_types.vec[i].id=UnitTypes(i);
 }
 void clear(){for(auto& t:st->tiles){t.visible=255;t.explored=255;t.flags=0;}}
 std::vector<uint16_t> visibility()const{std::vector<uint16_t> r;for(const auto& t:st->tiles)r.push_back(t.visible|(uint16_t(t.explored)<<8));return r;}
 bool seen(int x,int y,unsigned mask=1)const{return (uint8_t(~st->tiles.at(y*game->map_tile_width+x).visible)&mask)==mask;}
 size_t count()const{size_t n=0;for(const auto& t:st->tiles)n+=t.visible!=255;return n;}
 void pattern(unsigned kind){
  clear();
  for(unsigned y=0;y<game->map_tile_height;++y)for(unsigned x=0;x<game->map_tile_width;++x){
   auto& t=st->tiles[y*game->map_tile_width+x];
   if(kind==1&&x==42)t.flags=tile_t::flag_very_high;
   if(kind==2&&((x*3+y*7)%11)==0)t.flags=tile_t::flag_high;
   if(kind==3){t.flags=(x+y)%3?0:tile_t::flag_middle;t.visible=uint8_t((x*29+y*73)&255);t.explored=uint8_t((x*11+y*31)&255);}
  }
 }
};
int main(){try{
 scene a;legacy_sight102 old(*a.st);
 for(int range=0;range<=11;++range)for(bool air:{false,true})for(int mask:{0,1,5,255})for(unsigned pattern=0;pattern<4;++pattern)
  for(xy tile:{xy(40,40),xy(0,0),xy(79,79),xy(0,79),xy(79,0),xy(1,40),xy(40,1),xy(78,40),xy(40,78)}){
   const auto pos=tile*32+xy(16,16);a.pattern(pattern);a.f->reveal_sight_at(pos,range,mask,air);const auto current=a.visibility();
   a.pattern(pattern);old.reveal_sight_at_legacy102(pos,range,mask,air);need(current==a.visibility(),"Old-range visibility changed");++legacy_cases;
  }
 size_t count11=0,count12=0,count32=0;
 for(int range:{11,12,32}){
  a.clear();a.f->reveal_sight_at(xy(40*32+16,40*32+16),range,5,false);
  if(range==11)count11=a.count();if(range==12)count12=a.count();if(range==32)count32=a.count();
  need(a.seen(40,40,5),"Extended sight missed center or shared recipient");
  need(!a.seen(40,40,2),"Extended sight revealed an unselected player");
 }
 need(count11<count12&&count12<count32,"Extended sight did not enlarge actual revealed area");
 a.clear();a.f->reveal_sight_at(xy(40*32+16,40*32+16),12,1,false);need(a.seen(53,40),"Sight12 failed outer tile");
 a.clear();a.f->reveal_sight_at(xy(40*32+16,40*32+16),11,1,false);need(!a.seen(53,40),"Sight11 already reveals sight12 outer tile");
 for(int range:{12,32}){
  a.pattern(1);a.f->reveal_sight_at(xy(40*32+16,40*32+16),range,1,false);need(!a.seen(44,40),"Ground sight crossed tall wall");
  a.pattern(1);a.f->reveal_sight_at(xy(40*32+16,40*32+16),range,1,true);need(a.seen(44,40),"Air sight failed to cross tall wall");
 }
 for(unsigned width:{1u,2u,9u,33u,80u}){
  scene edge(width,width);for(int range:{12,32})for(bool air:{false,true})for(xy tile:{xy(0,0),xy(width-1,width-1)}){
   edge.clear();edge.f->reveal_sight_at(tile*32+xy(16,16),range,1,air);need(edge.seen(tile.x,tile.y),"Clipped extended sight missed source tile");
   need(edge.count()<=width*width,"Extended sight escaped terrain bounds");
  }
 }
 for(int range:{-1,33,255}){
  a.clear();const auto before=a.visibility();bool failed=false;try{a.f->reveal_sight_at(xy(1280,1280),range,1,false);}catch(const std::exception&){failed=true;}
  need(failed&&before==a.visibility(),"Unsupported range silently clamped or partially revealed");
 }
 for(int range:{12,32,255,-1})for(unsigned mask:{256u,257u,0xffffffffu}){
  a.clear();a.f->reveal_sight_at(xy(1280,1280),range,int(mask),false);need(a.count()==0,"Invalid recipient bits were truncated");
 }
 // Exercise the EUD DAT setter and normal unit consumer, not direct radius only.
 game_state& g=*a.game;state& s=*a.st;g.eud_enabled95=true;unit_t unit{};sprite_t sprite{};
 unit.unit_type=&g.unit_types.vec[0];unit.sprite=&sprite;unit.owner=0;sprite.position=xy(40*32+16,40*32+16);
 need(a.f->eud95_write_dword(0x663238u,12,255),"Sight DAT write rejected");
 need(a.f->unit_sight_range(&unit)==12*32,"Native unit did not consume authored sight12");
 a.clear();a.f->refresh_unit_vision(&unit);need(a.count()==count12&&a.seen(53,40),"EUD sight edit did not reveal native terrain");
 unit.blinded_by=128;a.clear();a.f->refresh_unit_vision(&unit);need(a.count()<count11&&!a.seen(53,40),"Blindness failed to override extended sight");
 unit.blinded_by=0;unit.parasite_flags=2;s.shared_vision[1]=6;a.clear();a.f->refresh_unit_vision(&unit);need(a.seen(53,40,7),"Parasite shared vision lost extended range");
 need(a.f->eud95_write_dword(0x663238u,255,255),"Raw unsupported sight byte was not retained");
 uint32_t raw=0;need(a.f->eud95_read_dword(0x663238u,raw)&&(raw&255)==255,"Sight DAT byte was silently clamped");
 // Rebuild derived tables at a new map width; no prior-session stride survives.
 a.game->map_tile_width=79;a.f->generate_sight_values();
 for(unsigned r=0;r<=32;++r)for(const auto& node:a.game->sight_values[r].maskdat)need(node.relative_tile_index==node.y*79+node.x,"New map retained old sight stride");
 std::cout<<"RESULT {\"checks\":"<<checks<<",\"legacyCases\":"<<legacy_cases<<",\"sight11Tiles\":"<<count11<<",\"sight12Tiles\":"<<count12<<",\"sight32Tiles\":"<<count32<<",\"eudDatToNativeVision\":true,\"terrainAndBorders\":true,\"fullMapPlaythrough\":false}\n";
 return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
