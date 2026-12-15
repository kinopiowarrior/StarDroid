// Original-asset rendering/lifecycle regression. Game archives remain external.
#include "../native/runtime.cpp"
#include <fstream>
#include <iostream>
using namespace bwgame;
static int checks=0;
static void need(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
static std::vector<uint8_t> world_state(){std::vector<uint8_t> bytes;native_save::Codec codec(false,bytes,g_ui->st);codec.world();return bytes;}
static void step(int frames){for(int i=0;i<frames;++i)native_step();}
static std::vector<uint8_t> pixels(){openbw_render(0);auto* p=openbw_framebuffer();return {p,p+640*480*4};}
static void ppm(const std::string& name,const std::vector<uint8_t>& data){std::ofstream f(name,std::ios::binary);f<<"P6\n640 480\n255\n";for(int i=0;i<640*480;++i)f.write((const char*)data.data()+i*4,3);}
static std::vector<uint8_t> region(const std::vector<uint8_t>& p,xy world){
 xy at=world-g_ui->screen_pos;std::vector<uint8_t> out;
 for(int y=at.y-64;y<at.y+64;++y)for(int x=at.x-64;x<at.x+64;++x)if(x>=0&&x<640&&y>=0&&y<350){size_t i=(y*640+x)*4;out.insert(out.end(),p.begin()+i,p.begin()+i+3);}
 return out;
}
// Render the source GRP's closed pose through the ordinary visible-unit path.
// This independently exercises positioning, flip, palette and sprite ordering.
static std::vector<uint8_t> visible_closed_reference(unit_t* u){
 const auto order=u->order_type;const auto flags=u->status_flags;const auto detected=u->detected_flags;
 const auto elevation=u->sprite->elevation_level;const auto visibility=u->sprite->visibility_flags;
 const auto body=*u->sprite->main_image;
 std::vector<std::pair<image_t*,unsigned>> overlays;for(auto* im:ptr(u->sprite->images))if(im!=u->sprite->main_image){overlays.push_back({im,im->flags});im->flags|=image_t::flag_hidden;}
 unsigned subflags=0;if(u->subunit){subflags=u->subunit->sprite->flags;u->subunit->sprite->flags|=sprite_t::flag_hidden;}
 u->order_type=g_ui->get_order_type(Orders::Nothing);u->status_flags&=~(unit_t::status_flag_cloaked|unit_t::status_flag_requires_detector);u->detected_flags=~0u;
 u->sprite->visibility_flags=255;
 if(g_ui->unit_is(u,UnitTypes::Special_Floor_Gun_Trap)||g_ui->unit_is(u,UnitTypes::Special_Floor_Missile_Trap))u->sprite->elevation_level=0;
 u->sprite->main_image->frame_index=1;u->sprite->main_image->modifier=0;
 auto result=pixels();
 *u->sprite->main_image=body;u->order_type=order;u->status_flags=flags;u->detected_flags=detected;u->sprite->elevation_level=elevation;u->sprite->visibility_flags=visibility;
 for(auto row:overlays)row.first->flags=row.second;if(u->subunit)u->subunit->sprite->flags=subflags;
 return result;
}
static void fog(int state){g_ui->fog_player=0;for(auto& t:g_ui->st.tiles){t.visible=state?255:0;t.explored=state==2?255:0;}}
static void cover(unit_t* u,const char* label){
 need(g_ui->unit_hidden_by_fog(u),"Retracted trap became targetable");
 need(!g_ui->unit_can_be_box_selected121(u),"Box selected retracted trap");
 need(!g_ui->unit_can_be_selected(u),"Point selected retracted trap");
 need(!g_ui->unit_visble_on_minimap(u),"Retracted trap appeared on minimap");
 pixels(); const auto before=world_state();auto actual=pixels();need(world_state()==before,"Cover rendering changed synchronized world/image/iscript state");
 auto expected=visible_closed_reference(u);need(region(actual,u->position)==region(expected,u->position),label);
 const auto old=u->sprite->flags;u->sprite->flags|=sprite_t::flag_hidden;auto missing=pixels();u->sprite->flags=old;
 need(region(actual,u->position)!=region(missing,u->position),"Closed cover absent (terrain-only leak)");
}
static void mission(const std::string& archive,const std::string& output){
 open_archive(3,archive);openbw_init_campaign(640,480,407);g_ui->competitive=false;g_ui->fog_player=-1;
 g_ui->screen_pos={280,400};g_ui->clamp_viewport();
 std::vector<unit_t*> traps;for(auto& l:g_ui->st.player_units)for(auto* u:ptr(l))if(g_ui->unit_is_trap(u)&&((u->position==xy(416,688))||(u->position==xy(544,624))))traps.push_back(u);
 need(traps.size()==2,"Screenshot's two authored traps absent");
 // The old terrain-only renderer also advances local notification lifetimes;
 // those presentation counters are serialized by save_game, but not simulation.
 for(auto* u:traps)u->sprite->flags|=sprite_t::flag_hidden;
 pixels();auto baseline=world_state();const int event_tick=g_ui->event_tick;pixels();
 need(world_state()==baseline,"Terrain-only baseline renderer changed simulation");
 need(g_ui->event_tick==event_tick+1,"Baseline render did not exercise existing UI tick bookkeeping");
 for(auto* u:traps)u->sprite->flags&=~sprite_t::flag_hidden;
 for(auto* u:traps){need(g_ui->u_disabled(u),"Screenshot traps are not initially disabled");need(u->sprite->main_image->iscript_state.animation==iscript_anims::Disable,"Original disabled animation not exercised");cover(u,"Initial disabled mission trap did not show closed plate");}
 ppm(output+"/patriots-blood-fixed.ppm",pixels());
 // Reproduce the pre-fix omission without altering terrain or simulation.
 for(auto* u:traps)u->sprite->flags|=sprite_t::flag_hidden;
 ppm(output+"/patriots-blood-terrain-only.ppm",pixels());
 for(auto* u:traps)u->sprite->flags&=~sprite_t::flag_hidden;
 for(int mode:{0,1}){fog(mode);for(auto* u:traps)cover(u,"Visible/explored fog lost mission trap cover");}
 fog(2);auto black=pixels();for(auto* u:traps){const auto old=u->sprite->flags;u->sprite->flags|=sprite_t::flag_hidden;auto hidden=pixels();u->sprite->flags=old;need(region(black,u->position)==region(hidden,u->position),"Trap cover leaks through unexplored shroud");}
 // A troop over an initially disabled floor trap remains above the plate.
 fog(0);auto* t=traps.front();auto* marine=g_ui->create_completed_unit(g_ui->get_unit_type(UnitTypes::Terran_Marine),t->position,0);need(marine,"Standing troop fixture missing");cover(t,"Closed plate incorrectly painted over standing troop");
 // A saved initially disabled animation still renders its closed cover on load.
 auto saved=save_game();auto before=pixels();restore_game(saved);need(pixels()==before,"Saved disabled trap cover changed after restore");
 close_game();std::cout<<"PASS original Patriot's Blood: both screenshot traps, initial Disable pose, visibility/fog/shroud, troop depth, save restore\n";
}
static void lifecycle(UnitTypes id,const std::string& map){
 open_archive(3,map);openbw_init(640,480,1,0);g_ui->competitive=false;g_ui->st.players[1].controller=player_t::controller_computer_game;
 const xy approach=int(id)>=212?xy(-32,0):xy(32,0);xy position;bool found=false;
 const auto* type=g_ui->get_unit_type(id);const auto* marine=g_ui->get_unit_type(UnitTypes::Terran_Marine);
 for(int y=256;y<1700&&!found;y+=64)for(int x=256;x<1700&&!found;x+=64){xy at{x,y};if(!g_ui->unit_type_can_fit_at(type,at)||!g_ui->unit_type_can_fit_at(marine,at+approach))continue;bool free=true;for(auto* u:g_ui->find_units(g_ui->square_at(at,240)))if(!g_ui->unit_dying(u))free=false;if(free){position=at;found=true;}}
 need(found,"No free trap lifecycle position");auto* u=g_ui->create_initial_unit(type,position,1);need(u,"Trap creation failed");
 g_ui->screen_pos=position-xy(320,200);g_ui->clamp_viewport();g_ui->fog_player=-1;cover(u,"Fresh enabled trap differs from original closed frame");
 // Initial-disabled uses real Disable animation, which begins on a raised frame.
 g_ui->set_doodad_state(u,false,true);cover(u,"Initial-disabled trap differs from original closed frame");
 for(int f=0;f<32;++f){native_step();need(g_ui->unit_hidden_by_fog(u),"Initially disabled trap revealed");}
 cover(u,"Settled disabled trap lost cover");g_ui->set_doodad_state(u,true);step(90);cover(u,"Enabled idle trap lost cover");
 for(int mode:{0,1}){fog(mode);cover(u,"Closed variant missing under visible/explored fog");}
 fog(2);auto black=pixels();auto oldflags=u->sprite->flags;u->sprite->flags|=sprite_t::flag_hidden;auto hidden=pixels();u->sprite->flags=oldflags;need(region(black,u->position)==region(hidden,u->position),"Trap variant leaked through shroud");g_ui->fog_player=-1;
 // A swapped EUD image or GRP does not reinterpret frame 1 as a trap plate.
 const auto* oldtype=u->sprite->main_image->image_type;u->sprite->main_image->image_type=g_ui->get_image_type(ImageTypes::IMAGEID_Marine);need(!g_ui->unit_has_closed_trap_cover122(u),"Replacement image interpreted as stock trap cover");u->sprite->main_image->image_type=oldtype;
 const auto* oldgrp=u->sprite->main_image->grp;u->sprite->main_image->grp=g_ui->global_st.image_grp[size_t(ImageTypes::IMAGEID_Marine)];need(!g_ui->unit_has_closed_trap_cover122(u),"Replacement GRP interpreted as stock trap cover");u->sprite->main_image->grp=oldgrp;
 auto* target=g_ui->create_initial_unit(marine,position+approach,0);need(target,"Trap target missing");target->hp=fp8::integer(10000);target->lockdown_timer=1000;
 bool opened=false,damaged=false,closed=false;
 for(int f=0;f<300;++f){native_step();if(u->order_type->id==Orders::RevealTrap){opened=true;need(!g_ui->unit_has_closed_trap_cover122(u),"Closed cover replaced reveal animation");need(!g_ui->unit_hidden_by_fog(u),"Reveal animation invisible");}if(target->hp<fp8::integer(10000))damaged=true;}
 need(opened&&damaged,"Trap failed to reveal and deal real weapon damage");
 need(!g_ui->unit_dying(target),"Protected target died before deactivation fixture");g_ui->kill_unit(target);for(int f=0;f<300;++f){native_step();if(u->order_type->id==Orders::HideTrap){closed=true;need(!g_ui->unit_has_closed_trap_cover122(u),"Closed cover replaced closing animation");}}
 need(closed&&u->order_type->id==Orders::HiddenGun,"Trap failed to close after target departed");cover(u,"Retracted trap lost cover after combat");
 auto original_world=world_state();auto saved=save_game();step(120);auto expected=world_state();restore_game(saved);need(world_state()==original_world,"Saved trap world did not restore exactly");step(120);need(world_state()==expected,"Trap save world continuation diverged");
 // Restore invalidates raw unit pointers; resolve by the saved ID before death.
 u=nullptr;for(auto* v:ptr(g_ui->st.player_units[1]))if(v->unit_type->id==id&&!g_ui->unit_dying(v)){u=v;break;}need(u,"Restored trap absent");
 auto alive=region(pixels(),u->position);g_ui->kill_unit(u);need(!g_ui->unit_has_closed_trap_cover122(u),"Dead trap retained a live closed plate");step(80);auto dead=region(pixels(),position);need(alive!=dead,"Death remains concealed by closed plate");
 close_game();std::cout<<"PASS trap "<<int(id)<<": original cover, initial disabled, enabled, fog/shroud, EUD replacement guards, real activation/damage/retraction, death, deterministic save\n";
}
int main(int argc,char** argv){try{std::cout.setf(std::ios::unitbuf);need(argc==7,"Usage: traps122 STARDAT BROODAT PATCH BROODWAR MAP OUTPUT");open_archive(0,argv[1]);open_archive(1,argv[2]);open_archive(2,argv[3]);mission(argv[4],argv[6]);for(auto id:{UnitTypes::Special_Floor_Missile_Trap,UnitTypes::Special_Floor_Gun_Trap,UnitTypes::Special_Wall_Missile_Trap,UnitTypes::Special_Wall_Flame_Trap,UnitTypes::Special_Right_Wall_Missile_Trap,UnitTypes::Special_Right_Wall_Flame_Trap})lifecycle(id,argv[5]);std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"trapTypes\":6,\"originalMission\":\"Patriot's Blood\"}\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
