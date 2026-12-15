// Asset-free matrix for player, fog, detection and HUD selection boundaries.
#include "../native-engine/ui/ui.h"
#include <iostream>
#include <stdexcept>
namespace bwgame { namespace ui { void log_str(a_string s){std::cerr<<s;} } }
extern "C" {
int js_sound_load(const void*,unsigned){throw std::runtime_error("Unexpected audio");}
void js_sound_free(int){}void js_sound_play(int,int,int,int){throw std::runtime_error("Unexpected audio");}
int js_sound_is_playing(int){return 0;}void js_sound_stop(int){}void js_sound_set_volume(int,int){}
}
using namespace bwgame;
struct ViewerUI:ui_functions {
 int viewer=0;
 explicit ViewerUI(game_player&& p):ui_functions(std::move(p)){}
 int selection_viewer()const override{return viewer;}
};
static size_t checks=0;
static void need(bool condition,const char*why){++checks;if(!condition)throw std::runtime_error(why);}
int main(){try{
 auto global=std::make_unique<global_state>();auto game=std::make_unique<game_state>();auto world=std::make_unique<state>();world->global=global.get();world->game=game.get();
 game->map_tile_width=game->map_tile_height=16;game->map_width=game->map_height=512;world->tiles.resize(256);
 game_player p;p.set_st(*world);auto ui=std::make_unique<ViewerUI>(std::move(p));ui->screen_pos={0,0};ui->screen_width=640;ui->screen_height=480;ui->view_scale=fp16::integer(1);
 unit_type_t type{};unit_t unit{};sprite_t sprite{};order_type_t order{};order.id=Orders::PlayerGuard;unit.order_type=&order;unit.unit_type=&type;unit.sprite=&sprite;sprite.position={192,160};
 for(auto id:{UnitTypes::Protoss_Dark_Templar,UnitTypes::Terran_Ghost,UnitTypes::Terran_Wraith,UnitTypes::Protoss_Observer,UnitTypes::Terran_Marine,UnitTypes::Zerg_Zergling}){
  type.id=id;
  for(uint64_t status:std::array<uint64_t,3>{{unit_t::status_flag_cloaked,unit_t::status_flag_requires_detector,unit_t::status_flag_cloaked|unit_t::status_flag_requires_detector}}){
   unit.status_flags=status;
   for(int reveal:{0,1}){
    ui->fog_player=reveal?-1:0;ui->viewer=0;ui->st.shared_vision[0]=1;unit.owner=0;unit.detected_flags=0;sprite.visibility_flags=0;
    need(!ui->unit_hidden_by_fog(&unit),"Own cloak incorrectly needs detection");need(ui->unit_can_be_box_selected121(&unit),"Own cloak rejected by group selection");need(ui->unit_can_be_selected(&unit),"Own cloak rejected by point selection");need(!ui->unit_has_cloak_shimmer(&unit),"Own cloak classified as hidden enemy shimmer");
    ui->selection_occlusion113={{{170,140},{210,180}}};need(!ui->unit_can_be_selected(&unit),"Point selection reaches through HUD");need(ui->unit_can_be_box_selected121(&unit),"Box selection loses own cloak below HUD");ui->selection_occlusion113.clear();
    unit.owner=1;unit.detected_flags=0;sprite.visibility_flags=1;
    need(ui->unit_hidden_by_fog(&unit)&&!ui->unit_can_be_box_selected121(&unit)&&!ui->unit_can_be_selected(&unit),"Undetected enemy cloak revealed to selection");
    need(ui->unit_has_cloak_shimmer(&unit),"Visible-terrain enemy cloak lost shimmer classification");
    unit.detected_flags=1;
    need(!ui->unit_hidden_by_fog(&unit)&&ui->unit_can_be_box_selected121(&unit)&&ui->unit_can_be_selected(&unit),"Detected enemy cloak not inspectable");need(!ui->unit_has_cloak_shimmer(&unit),"Detected enemy wrongly refracts terrain");
    unit.detected_flags=0;ui->st.tiles[5*16+6].visible=1;
    need(!ui->unit_has_cloak_shimmer(&unit),"Terrain reveal extends cloak shimmer beyond actual vision");ui->st.tiles[5*16+6].visible=0;
   }
  }
 }
 // Removing self vision is an authored UMS rule, separate from cloaking.
 ui->fog_player=0;ui->viewer=0;unit.owner=0;ui->st.shared_vision[0]=0;unit.detected_flags=1;sprite.visibility_flags=0;
 need(ui->unit_hidden_by_fog(&unit)&&!ui->unit_can_be_box_selected121(&unit),"Cloak fix bypasses UMS self-vision-off rule");
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"unitTypes\":6,\"hudCoveredBoxPreserved\":true,\"revealedTerrainPreservesDetection\":true}\n";
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
