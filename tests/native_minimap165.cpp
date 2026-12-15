// Actual production minimap drawing with authored, asset-free terrain/units.
#include "../native-engine/ui/ui.h"
#include "../native/minimap_cache165.h"
#include <iostream>
#include <stdexcept>
namespace bwgame { namespace ui { void log_str(a_string s){std::cerr<<s;} } }
extern "C" {
int js_sound_load(const void*,unsigned){throw std::runtime_error("Unexpected audio");}
void js_sound_free(int){} void js_sound_play(int,int,int,int){}
int js_sound_is_playing(int){return 0;} void js_sound_stop(int){} void js_sound_set_volume(int,int){}
}
using namespace bwgame;
static int checks=0,draws=0,hits=0,cases=0;
static void need(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
struct MapUI:ui_functions {
 int my_player=0;
 explicit MapUI(game_player&& p):ui_functions(std::move(p)){}
};
int main(){try{
 auto global=std::make_unique<global_state>();auto game=std::make_unique<game_state>();auto world=std::make_unique<state>();world->global=global.get();world->game=game.get();
 game->map_tile_width=32;game->map_tile_height=24;game->map_width=1024;game->map_height=768;
 world->tiles.resize(32*24);world->tiles_mega_tile_index.resize(32*24);
 game_player player;player.set_st(*world);auto ui=std::make_unique<MapUI>(std::move(player));
 ui->screen_pos={65,96};ui->screen_width=640;ui->screen_height=480;ui->view_width=640;ui->view_height=480;ui->view_scale=fp16::integer(1);ui->hud_bottom_inset=136;ui->fog_player=-1;
 ui->tileset_img.wpe.resize(1024);ui->tileset_img.dark_pcx.data.resize(32*256);
 for(int i=0;i<256;++i){ui->tileset_img.wpe[4*i]=i;ui->tileset_img.wpe[4*i+1]=(i*3)&255;ui->tileset_img.wpe[4*i+2]=(i*7)&255;ui->tileset_img.wpe[4*i+3]=255;for(int l=0;l<32;++l)ui->tileset_img.dark_pcx.data[l*256+i]=i*l/31;}
 ui->tileset_img.vx4.resize(2);ui->tileset_img.vr4.resize(2);ui->tileset_img.vx4[0].images.fill(0);ui->tileset_img.vx4[1].images.fill(2);
 std::memset(ui->tileset_img.vr4[0].bitmap.data(),67,64);std::memset(ui->tileset_img.vr4[1].bitmap.data(),119,64);
 ui->tileset_img.minimap_flat_color=12;ui->tileset_img.own_minimap_color=147;ui->tileset_img.resource_minimap_color=90;
 for(unsigned p=0;p<12;++p){ui->st.players[p].color=p;ui->img.player_minimap_colors[p]=p+156;}
 unit_type_t type{};unit_t unit{};sprite_t sprite{};order_type_t order{};type.id=UnitTypes::Terran_Marine;type.placement_size={32,32};order.id=Orders::PlayerGuard;
 unit.order_type=&order;unit.unit_type=&type;unit.sprite=&sprite;unit.owner=1;sprite.position={600,400};sprite.visibility_flags=255;ui->st.player_units[1].push_front(unit);
 native_minimap165::Cache cache;uint64_t generation=1;
 auto verify=[&](bool redraw,bool alert=false){++cases;auto rng=ui->st.lcg_rand_state;auto frame=ui->st.current_frame;
  bool changed=cache.refresh(*ui,generation,alert);need(changed==redraw,"Unexpected cache reuse/refresh");if(changed)++draws;else ++hits;
  const auto* original=ui->minimap_rgba();need(std::equal(original,original+128*128*4,cache.pixels()),"Cached minimap differs from original renderer");
  need(ui->st.lcg_rand_state==rng&&ui->st.current_frame==frame,"Minimap cache changed simulation clock/RNG");
 };
 verify(true);for(int i=0;i<120;++i)verify(false);
 auto version=cache.version();ui->screen_pos.x+=1;verify(false);need(cache.version()==version,"Subpixel minimap motion redrew unchanged viewport");
 ui->screen_pos.x+=32;verify(true);ui->screen_pos.y+=32;verify(true);ui->view_width=1024;verify(true);ui->hud_bottom_inset=0;verify(true);
 ui->minimap_terrain=false;verify(true);ui->minimap_terrain=true;verify(true);
 ui->fog_player=0;verify(true);ui->fog_player=1;verify(true);ui->fog_player=-1;verify(true);
 ui->st.players[1].color=4;verify(true);ui->img.player_minimap_colors[4]=189;verify(true);
 ui->tileset_img.wpe[4*67]=11;verify(true);ui->tileset_img.own_minimap_color=199;verify(true);ui->fog_level=12;verify(true);
 ++ui->st.current_frame;sprite.position.x+=32;verify(true);verify(false);
 ++ui->st.current_frame;ui->st.tiles[0].visible=255;ui->st.tiles[0].explored=255;ui->fog_player=0;verify(true);
 // Same-frame debug/paused commands invalidate before their mutation.
 cache.invalidate();sprite.position.y+=128;verify(true);
 cache.invalidate();ui->st.tiles_mega_tile_index[7]=1;verify(true);
 // Reused addresses, IDs, map dimensions and game frame still require redraw.
 ++generation;verify(true);++generation;verify(true);
 ui->st.current_frame=0;verify(true);verify(false);
 verify(true,true);verify(true,true);verify(true);verify(false);
 game->eud_enabled95=true;verify(true);ui->st.tiles_mega_tile_index[9]=1;verify(true);game->eud_enabled95=false;verify(true);verify(false);
 // Actual 24Hz simulation displayed at 120Hz, no alerts: four of five
 // repeated minimap rebuilds disappear without dropping any game tick.
 const int priorDraws=draws,priorHits=hits;
 for(int frame=1;frame<=24;++frame){++ui->st.current_frame;sprite.position.x=(sprite.position.x+3)%900;for(int display=0;display<5;++display)verify(display==0);}
 need(draws-priorDraws==24&&hits-priorHits==96,"Steady display did not reuse four of five identical states");
 ui->st.player_units[1].remove(unit);
 std::cout<<"RESULT {\"passed\":true,\"build\":165,\"checks\":"<<checks<<",\"cases\":"<<cases<<",\"draws\":"<<draws<<",\"hits\":"<<hits<<",\"displayFrames\":120,\"simulationTicks\":24,\"rebuilds\":24,\"skippedRebuilds\":96,\"exactPixels\":true,\"rngUnchanged\":true,\"clockUnchanged\":true,\"eudBypass\":true,\"alertBypass\":true,\"lifecycleInvalidation\":true}\n";
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
