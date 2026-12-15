// Full OpenBW runtime, real imported assets, actual production GLES renderer.
#include "gpu132_egl.h"
#include "../native/gpu_renderer.h"
#define main retained_toggle127_main
#include "native_hd2_toggle127.cpp"
#undef main
static unsigned frames132=0;
static std::vector<uint8_t> render132(bool accelerated,bool remastered){
 const auto before=world();const auto hash=synchronized_hash();const auto commands=g_ui->outgoing;const int frame=g_ui->st.current_frame;
 const int w=openbw_framebuffer_width(),h=openbw_framebuffer_height(),shown=hd::hud_visible_rows(h,g_ui->hud_bottom_inset>0),scale=remastered?2:1;
 std::vector<uint8_t> pixels;
 if(accelerated){g_ui->external_minimap=true;g_ui->hd2_output_requested=true;g_ui->hd2_visible_height=shown;hd::SceneScope scope(&stardroid::gpu::scene());openbw_render(0);stardroid::gpu::scene().flush();need(stardroid::gpu::valid(),"Full engine GPU frame invalid");pixels=gpu132_read_texture(stardroid::gpu::world_texture(),stardroid::gpu::world_width(),stardroid::gpu::world_height());}
 else{pixels.resize(size_t(w)*h*scale*scale*4);render_world_pixels(pixels.data(),w*scale*4,w*scale,h*scale,0);pixels.resize(size_t(w)*shown*scale*scale*4);}
 need(before==world()&&hash==synchronized_hash()&&commands==g_ui->outgoing&&frame==g_ui->st.current_frame,"Rendering changed synchronized world, hash, commands or tick");++frames132;return pixels;
}
static std::vector<uint8_t> pixels132(const char* name,bool remastered,unsigned tolerance){
 auto cpu=render132(false,remastered),gpu=render132(true,remastered);need(cpu.size()==gpu.size(),"Full engine CPU/GPU dimensions differ");unsigned maximum=0;uint64_t changed=0,sum=0;
 for(size_t i=0;i<cpu.size();++i){unsigned d=std::abs(int(cpu[i])-int(gpu[i]));maximum=std::max(maximum,d);changed+=d!=0;sum+=d;}
 std::cout<<"PIXELS "<<name<<" max="<<maximum<<" changed="<<changed<<" mean="<<double(sum)/cpu.size()<<" tolerance="<<tolerance<<std::endl;
 if(maximum>tolerance){for(size_t i=0,n=0;i<cpu.size()&&n<10;++i)if(unsigned(std::abs(int(cpu[i])-int(gpu[i])))>tolerance){std::cout<<"DIFF "<<i<<" cpu="<<unsigned(cpu[i])<<" gpu="<<unsigned(gpu[i])<<std::endl;++n;}}
 need(maximum<=tolerance,std::string(name)+": CPU/GPU pixel mismatch");
 need(cpu==render132(false,remastered),"GPU frame altered next CPU frame");return cpu;
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need(argc==4,"Usage: gpu_engine132 CLASSIC_DATA HD_PACK MAP");Gpu132Egl egl;const fs::path data=argv[1],map=argv[3];pack_path=argv[2];
 open_archive(0,(data/"StarDat.mpq").string());open_archive(1,(data/"BrooDat.mpq").string());open_archive(2,(data/"patch_rt.mpq").string());local_setup(map);
 g_ui->my_player=0;g_ui->fog_player=-1;g_ui->competitive=false;g_ui->hud_bottom_inset=104;
 const xy center{1032,761};g_ui->screen_pos=center-xy(W/2,H/2);g_ui->clamp_viewport();
 const UnitTypes types[]={UnitTypes::Terran_Marine,UnitTypes::Terran_Medic,UnitTypes::Terran_Ghost,UnitTypes::Terran_Wraith,UnitTypes::Terran_Battlecruiser,UnitTypes::Zerg_Hydralisk,UnitTypes::Zerg_Mutalisk,UnitTypes::Zerg_Defiler,UnitTypes::Protoss_Dragoon,UnitTypes::Protoss_Dark_Templar,UnitTypes::Protoss_Dark_Archon,UnitTypes::Protoss_Carrier};
 std::vector<unit_t*> units;for(int i=0;i<12;++i){auto*u=g_ui->create_completed_unit(g_ui->get_unit_type(types[i]),center+xy((i%4-2)*70,(i/4-1)*70),0);need(u&&u->sprite,"Fixture spawn failed");units.push_back(u);}
 for(int i=0;i<8;++i)native_step();
 need(set_hd2_sprites(pack_path,false)==999,"Cannot prepare HD pack");original_pack=std::atomic_load(&hd::prepared_pack);
 hd::enhanced_effects.store(false);pixels132("classic-all-races",false,0);
 mode(true);pixels132("remastered-all-races-effects-off",true,0);
 hd::enhanced_effects.store(true);pixels132("remastered-all-races-effects-on",true,3);
 g_ui->is_drag_selecting=true;g_ui->drag_select_from_x=31;g_ui->drag_select_from_y=19;g_ui->drag_select_to_x=319;g_ui->drag_select_to_y=402;pixels132("native-selection-outline-crossing-HUD",true,3);g_ui->is_drag_selecting=false;
 auto normalGhost=render132(false,true);for(unsigned modifier:{2u,3u,5u,6u,7u,8u,12u,16u}){auto* image=units[2]->sprite->main_image;auto saved=*image;image->modifier=modifier;image->modifier_data1=modifier==12?20:4;image->modifier_data2=0;auto effectFrame=pixels132(("actual-cloak-warp-hallucination-"+std::to_string(modifier)).c_str(),true,3);size_t ink=0;for(size_t k=0;k<effectFrame.size();++k)ink+=effectFrame[k]!=normalGhost[k];need(ink>0,"Actual effect was not visible");std::cout<<"EFFECT_INK "<<modifier<<" changedChannels="<<ink<<std::endl;*image=saved;}
 // Own stealth must have real visible pixels and survive actual box input in
 // the GPU frame path; synthetic opacity alone does not prove selection.
 auto* ownedCloak=units[9];g_ui->u_set_status_flag(ownedCloak,unit_t::status_flag_cloaked);g_ui->u_set_status_flag(ownedCloak,unit_t::status_flag_requires_detector);ownedCloak->sprite->main_image->modifier=3;ownedCloak->detected_flags|=1;g_ui->set_sprite_visibility(ownedCloak->sprite,255);g_ui->fog_player=0;g_ui->st.shared_vision[0]|=1;for(auto&tile:g_ui->st.tiles){tile.visible=0;tile.explored=0;}
 need(g_ui->u_requires_detector(ownedCloak)&&g_ui->select_get_unit_at(ownedCloak->sprite->position)==ownedCloak&&g_ui->unit_can_be_box_selected121(ownedCloak),"Owned cloak selection predicate failed");
 auto cloakPixels=render132(true,true);auto savedSpriteFlags=ownedCloak->sprite->flags;ownedCloak->sprite->flags|=sprite_t::flag_hidden;auto hiddenPixels=render132(true,true);ownedCloak->sprite->flags=savedSpriteFlags;need(cloakPixels!=hiddenPixels,"Owned cloak has no GPU pixels");
 auto inputFrame=[&](){g_ui->external_minimap=true;g_ui->hd2_output_requested=true;g_ui->hd2_visible_height=hd::hud_visible_rows(H,true);hd::SceneScope scope(&stardroid::gpu::scene());openbw_render(0);stardroid::gpu::scene().flush();need(stardroid::gpu::valid(),"GPU box-input frame invalid");};
 g_ui->current_selection_clear();const xy screenCloak=ownedCloak->sprite->position-g_ui->screen_pos,boxA=screenCloak-xy(22,22),boxB=screenCloak+xy(22,22);openbw_mouse_move(boxA.x,boxA.y);openbw_mouse_button(1,1,boxA.x,boxA.y,1);inputFrame();openbw_mouse_move(boxB.x,boxB.y);inputFrame();openbw_mouse_button(0,1,boxB.x,boxB.y,1);inputFrame();need(g_ui->current_selection_is_selected(ownedCloak),"Own cloaked unit was not selected by GPU box drag");g_ui->current_selection_clear();std::cout<<"PASS actual owned cloak GPU visibility and box selection\n";
 g_ui->fog_player=0;for(auto&tile:g_ui->st.tiles){tile.visible=255;tile.explored=0;}pixels132("explored-fog",true,3);for(auto&tile:g_ui->st.tiles)tile.explored=255;pixels132("unexplored-shroud",true,0);g_ui->fog_player=-1;
 g_ui->st.game->eud_enabled95=true;pixels132("EUD-forced-classic",false,0);g_ui->st.game->eud_enabled95=false;
 mode(false);pixels132("return-classic",false,0);mode(true);pixels132("return-remastered",true,3);
 openbw_resize(1040,480);g_ui->hud_bottom_inset=104;pixels132("widescreen-normal-remastered",true,3);
 openbw_resize(2080,960);g_ui->hud_bottom_inset=208;pixels132("zoomed-out-remastered",true,3);mode(false);pixels132("zoomed-out-classic",false,0);openbw_resize(W,H);g_ui->hud_bottom_inset=104;

 // Rendering preference must not enter saved game/replay state. Compare an
 // identical command and 96 ticks with mixed live renderer choices vs CPU.
 const auto checkpoint=save_game();const auto liveSearchIndex=g_ui->unit_finder_search_index;auto initialCopy=checkpoint;restore_game(initialCopy);const auto initialWorld=world();std::cout<<"RESTORE_SEARCH_EPOCH live="<<liveSearchIndex<<" restored="<<g_ui->unit_finder_search_index<<std::endl;auto* u=worker(0);need(u,"Missing command worker");const uint32_t id=g_ui->get_unit_id(u).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,u->position+xy(64,64),0,false);
 const auto pending=g_ui->outgoing;std::vector<uint64_t> hashes;
 for(int i=0;i<96;++i){native_step();hashes.push_back(synchronized_hash());if(i%8==0){mode(i%16==0);render132(i%24!=0,i%16==0);}}
 const auto expected=world();std::vector<uint8_t> expectedCore;{native_save::Codec c(false,expectedCore,g_ui->st);c.world();}auto copy=checkpoint;restore_game(copy);need(world()==initialWorld,"Comparison branches start from different serialized states");u=worker(0);need(g_ui->get_unit_id(u).raw_value==id,"Restored worker changed");g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,u->position+xy(64,64),0,false);need(g_ui->outgoing==pending,"Command stream changed after renderer toggles");mode(false);
 for(int i=0;i<96;++i){native_step();need(synchronized_hash()==hashes[i],"Renderer choice changed simulation continuation");if(i%8==0)render132(false,false);}auto finalWorld=world();if(finalWorld!=expected){std::vector<uint8_t> finalCore;native_save::Codec c(false,finalCore,g_ui->st);c.world();std::cout<<"STATE_DIFF core="<<(finalCore==expectedCore)<<" coreBytes="<<expectedCore.size()<<" sizes="<<expected.size()<<","<<finalWorld.size()<<std::endl;for(size_t i=0,n=0;i<std::min(expected.size(),finalWorld.size())&&n<12;++i)if(expected[i]!=finalWorld[i]){std::cout<<"WORLD_BYTE "<<i<<" expected="<<unsigned(expected[i])<<" actual="<<unsigned(finalWorld[i])<<std::endl;++n;}}need(finalWorld==expected,"Renderer choice changed final serialized world");
 const auto stats=stardroid::gpu::statistics();close_game();stardroid::gpu::release();
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"renderedFrames\":"<<frames132<<",\"stateCheckedTicks\":96,\"drawCalls\":"<<stats.draws<<",\"textureBytes\":"<<stats.texture_bytes<<",\"readbackPixels\":"<<stats.readback_pixels<<",\"realGLES\":true,\"hardwarePerformanceEvidence\":false}\n";
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
