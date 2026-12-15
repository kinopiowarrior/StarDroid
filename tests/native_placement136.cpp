// Real engine placement anchors, imported sprites and production CPU/GLES.
#include "gpu132_egl.h"
#include "../native/gpu_renderer.h"
#define main retained_toggle127_main
#include "native_hd2_toggle127.cpp"
#undef main
static unsigned render_count136=0,anchor_cases136=0;
static std::vector<uint8_t> render136(bool gpu,bool hdMode) {
 const auto before=world();const auto commands=g_ui->outgoing;const int frame=g_ui->st.current_frame;
 const int w=openbw_framebuffer_width(),h=openbw_framebuffer_height(),shown=hd::hud_visible_rows(h,true),scale=hdMode?2:1;
 std::vector<uint8_t> pixels;
 if(gpu){g_ui->external_minimap=true;g_ui->hd2_output_requested=true;g_ui->hd2_visible_height=shown;hd::SceneScope scope(&stardroid::gpu::scene());openbw_render(0);stardroid::gpu::scene().flush();need(stardroid::gpu::valid(),"Placement GPU frame invalid");pixels=gpu132_read_texture(stardroid::gpu::world_texture(),stardroid::gpu::world_width(),stardroid::gpu::world_height());}
 else {pixels.resize(size_t(w)*h*scale*scale*4);render_world_pixels(pixels.data(),w*scale*4,w*scale,h*scale,0);pixels.resize(size_t(w)*shown*scale*scale*4);}
 need(before==world()&&commands==g_ui->outgoing&&frame==g_ui->st.current_frame,"Placement rendering changed simulation or orders");++render_count136;return pixels;
}
static void compare136(bool hdMode,const char* name){
 auto cpu=render136(false,hdMode),gpu=render136(true,hdMode);need(cpu.size()==gpu.size(),"Placement CPU/GPU dimensions mismatch");unsigned maximum=0;for(size_t i=0;i<cpu.size();i++)maximum=std::max(maximum,unsigned(std::abs(int(cpu[i])-int(gpu[i]))));
 need(maximum<=(hdMode?3u:0u),std::string(name)+" CPU/GPU pixels mismatch max="+std::to_string(maximum));
 std::cout<<"PIXELS "<<name<<" hd="<<hdMode<<" max="<<maximum<<'\n';
}
static unit_t* spawn136(UnitTypes type,xy center,int owner){auto*u=g_ui->create_completed_unit(g_ui->get_unit_type(type),center,owner);need(u&&u->sprite,"Placement fixture spawn failed");g_ui->set_sprite_visibility(u->sprite,255);return u;}
static void select136(unit_t*u,UnitTypes type,bool landing){g_ui->current_selection_clear();g_ui->current_selection_add(u);g_ui->clear_pending();g_ui->pending_build=g_ui->get_unit_type(type);g_ui->pending_land=landing;g_ui->outgoing.clear();}
static void visible136(){g_ui->fog_player=0;g_ui->my_player=0;g_ui->hud_bottom_inset=104;g_ui->host_controls_edge_scroll=true;openbw_set_external_cursor(1);for(auto&t:g_ui->st.tiles){t.visible=0;t.explored=0;}for(auto*u:ptr(g_ui->st.visible_units))g_ui->set_sprite_visibility(u->sprite,255);}
static void anchor_pixels136(unit_t*target,unit_t*builder,xy origin,const char*name){
 int tx=-1,ty=-1;need(g_ui->placement_anchor136(target,builder,tx,ty),"Eligible target omitted");need(tx*32==origin.x&&ty*32==origin.y,"Anchor footprint differs from target geometry");
 const auto*build=g_ui->pending_build;const xy center=origin+build->placement_size/2;need(g_ui->can_place_building(builder,0,build,center,false,false),"Expected usable target is blocked");
 g_ui->screen_pos=center-xy(320,180);g_ui->clamp_viewport();openbw_mouse_move(32,32);
 for(bool hdMode:{false,true}){
  mode(hdMode);const auto*pending=g_ui->pending_build;g_ui->pending_build=nullptr;auto before=render136(false,hdMode);g_ui->pending_build=pending;auto after=render136(false,hdMode);need(before!=after,"Anchor has no visible guide");
  const int scale=hdMode?2:1,shown=hd::hud_visible_rows(H,true);unsigned ink=0;const xy top=origin-g_ui->screen_pos;
  for(int y=std::max(0,top.y+2);y<std::min(shown,top.y+build->placement_size.y-2);y++)for(int x=std::max(0,top.x+2);x<std::min(W,top.x+build->placement_size.x-2);x++)for(int sy=0;sy<scale;sy++)for(int sx=0;sx<scale;sx++)for(int k=0;k<3;k++){size_t at=((y*scale+sy)*W*scale+x*scale+sx)*4+k;ink+=before[at]!=after[at];}
  need(ink>100,"Ghost guide missing at target while cursor elsewhere");compare136(hdMode,name);
 }
 // Native input cancellation releases buttons/queued clicks, never the pending order.
 g_ui->mouse_x=320;g_ui->mouse_y=180;const auto*pending=g_ui->pending_build;const auto commands=g_ui->outgoing;
 command(0,320,180,0,0);command(33,1,1,1,0);command(34,0,0,0,0);command(5,0,0,0,0);command(0,320,180,0,0);render136(false,true);
 need(g_ui->pending_build==pending&&g_ui->outgoing==commands,"Input reset committed/cancelled placement");
 auto flags=target->sprite->visibility_flags;target->sprite->visibility_flags=0;need(!g_ui->placement_anchor136(target,builder,tx,ty),"Guide exposed a fogged target");target->sprite->visibility_flags=flags;
 auto spriteFlags=target->sprite->flags;target->sprite->flags|=sprite_t::flag_hidden;need(!g_ui->placement_anchor136(target,builder,tx,ty),"Guide exposed hidden target");target->sprite->flags=spriteFlags;++anchor_cases136;
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need(argc==4,"Usage: placement136 DATA PACK MAP");Gpu132Egl egl;fs::path data=argv[1],map=argv[3];pack_path=argv[2];
 open_archive(0,(data/"StarDat.mpq").string());open_archive(1,(data/"BrooDat.mpq").string());open_archive(2,(data/"patch_rt.mpq").string());
 need(set_hd2_sprites(pack_path,false)==999,"Expected complete supplied graphics pack");original_pack=std::atomic_load(&hd::prepared_pack);hd::enhanced_effects.store(false);
 for(auto type:{UnitTypes::Terran_Refinery,UnitTypes::Protoss_Assimilator,UnitTypes::Zerg_Extractor}){
  local_setup(map);visible136();auto*builder=worker(0);need(builder,"No builder");auto*geyser=spawn136(UnitTypes::Resource_Vespene_Geyser,xy(1056,832),11);select136(builder,type,false);
  const xy origin=geyser->sprite->position-geyser->unit_type->placement_size/2;anchor_pixels136(geyser,builder,origin,"gas");
  int tx,ty;g_ui->placement_tile(geyser->sprite->position,tx,ty);need(xy(tx*32,ty*32)==origin,"Refinery no longer snaps to geyser");
  need(!g_ui->placement_valid(32,32),"Gas preview away from geyser incorrectly valid");
 }
 const std::pair<UnitTypes,UnitTypes> pairs[]={
  {UnitTypes::Terran_Command_Center,UnitTypes::Terran_Comsat_Station},{UnitTypes::Terran_Command_Center,UnitTypes::Terran_Nuclear_Silo},
  {UnitTypes::Terran_Factory,UnitTypes::Terran_Machine_Shop},{UnitTypes::Terran_Starport,UnitTypes::Terran_Control_Tower},
  {UnitTypes::Terran_Science_Facility,UnitTypes::Terran_Covert_Ops},{UnitTypes::Terran_Science_Facility,UnitTypes::Terran_Physics_Lab}};
 for(auto pair:pairs){
  local_setup(map);visible136();auto*builder=spawn136(pair.first,xy(800,700),0);g_ui->u_set_status_flag(builder,unit_t::status_flag_flying);g_ui->u_unset_status_flag(builder,unit_t::status_flag_grounded_building);
  auto*type=g_ui->get_unit_type(pair.second);xy origin{-1,-1};
  for(int y=12;y<48&&origin.x<0;y++)for(int x=12;x<48&&origin.x<0;x++){
    xy candidate{x*32,y*32};
    if(g_ui->can_place_building(builder,0,builder->unit_type,candidate+builder->unit_type->placement_size/2,false,false)
       &&g_ui->can_place_building(builder,0,type,candidate+type->addon_position+type->placement_size/2,false,false))origin=candidate;
  }
  need(origin.x>=0,"No free fixture landing site");auto*addon=spawn136(pair.second,origin+type->addon_position+type->placement_size/2,11);select136(builder,pair.first,true);
  anchor_pixels136(addon,builder,origin,"addon");int tx,ty;g_ui->placement_tile(addon->sprite->position,tx,ty);need(xy(tx*32,ty*32)==origin,"Landing did not snap to compatible addon");
  addon->owner=1;need(!g_ui->placement_anchor136(addon,builder,tx,ty),"Enemy/attached addon exposed guide");addon->owner=11;
  auto*wrong=spawn136(UnitTypes::Terran_Barracks,xy(700,700),0);need(!g_ui->placement_anchor136(addon,wrong,tx,ty),"Incompatible landing got guide");
  auto*blocker=spawn136(UnitTypes::Terran_Supply_Depot,origin+g_ui->pending_build->placement_size/2,1);need(!g_ui->can_place_building(builder,0,g_ui->pending_build,origin+g_ui->pending_build->placement_size/2,false,false),"Occupied landing not blocked");
  for(bool hdMode:{false,true}){mode(hdMode);compare136(hdMode,"blocked-addon");}
 }
 close_game();stardroid::gpu::release();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"anchorCases\":"<<anchor_cases136<<",\"frames\":"<<render_count136<<",\"realGLES\":true}\n";
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
