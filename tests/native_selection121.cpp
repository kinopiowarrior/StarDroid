// Real native selection predicates against asset-free synthetic unit state.
#include "../native-engine/ui/ui.h"
#include <iostream>
#include <stdexcept>
// No renderer/audio operation is expected in this predicate fixture.
namespace bwgame { namespace ui { void log_str(a_string s){std::cerr<<s;} } }
extern "C" {
int js_sound_load(const void*,unsigned){throw std::runtime_error("Unexpected audio");}
void js_sound_free(int){}void js_sound_play(int,int,int,int){throw std::runtime_error("Unexpected audio");}
int js_sound_is_playing(int){return 0;}void js_sound_stop(int){}void js_sound_set_volume(int,int){}
}
using namespace bwgame;
static int checks;
static void need(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
int main(){try{
 auto global=std::make_unique<global_state>();auto game=std::make_unique<game_state>();auto world=std::make_unique<state>();world->global=global.get();world->game=game.get();
 game_player player;player.set_st(*world);auto ui=std::make_unique<ui_functions>(std::move(player));
 ui->screen_pos=xy(0,0);ui->screen_width=640;ui->screen_height=480;ui->view_scale=fp16::integer(1);ui->fog_player=-1;
 unit_type_t type{};type.id=UnitTypes::Terran_Marine;unit_t unit{};sprite_t sprite{};unit.unit_type=&type;unit.sprite=&sprite;sprite.position=xy(350,280);
 for(double zoom:{.5,1.,2.,3.}){
  ui->screen_width=int(640/zoom);ui->screen_height=int(480/zoom);sprite.position=xy(int(350/zoom),int(280/zoom));
  ui->selection_occlusion113.clear();ui->selection_occlusion113.push_back({xy(int(320/zoom),int(250/zoom)),xy(int(380/zoom),int(310/zoom))});
  need(ui->unit_under_ui113(&unit),"Covered unit missing from local HUD mask");need(!ui->unit_can_be_selected(&unit),"Point selection reaches through HUD");need(ui->unit_can_be_box_selected121(&unit),"Rectangle cannot select beneath HUD");
  sprite.position=xy(int(200/zoom),int(200/zoom));need(ui->unit_can_be_selected(&unit)&&ui->unit_can_be_box_selected121(&unit),"Exposed unit selection changed");
  sprite.position=xy(int(350/zoom),int(280/zoom));ui->fog_player=0;unit.owner=1;sprite.visibility_flags=0;need(!ui->unit_can_be_box_selected121(&unit),"Box reveals unit hidden by fog");
  sprite.visibility_flags=1;need(ui->unit_can_be_box_selected121(&unit),"Visible unit remains blocked under HUD");
  for(auto status:{unit_t::status_flag_cloaked,unit_t::status_flag_requires_detector}){
   unit.status_flags=status;unit.detected_flags=0;need(!ui->unit_can_be_box_selected121(&unit),"Box reveals undetected unit");unit.detected_flags=1;need(ui->unit_can_be_box_selected121(&unit),"Detected unit under HUD not selectable");
  }
  unit.status_flags=0;unit.detected_flags=0;ui->fog_player=-1;
  for(auto id:{UnitTypes::Terran_Nuclear_Missile,UnitTypes::Protoss_Scarab,UnitTypes::Spell_Disruption_Web,UnitTypes::Spell_Dark_Swarm,UnitTypes::Special_Upper_Level_Door,UnitTypes::Special_Right_Upper_Level_Door,UnitTypes::Special_Pit_Door,UnitTypes::Special_Right_Pit_Door}){type.id=id;need(!ui->unit_can_be_box_selected121(&unit),"Box admits normally unselectable unit");}
  type.id=UnitTypes::Terran_Marine;unit.sprite=nullptr;need(!ui->unit_can_be_box_selected121(&unit)&&!ui->unit_can_be_selected(&unit),"Missing sprite accepted");unit.sprite=&sprite;
 }
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
