// Retained test104 palette assertions with an actual engine105 guard.
// Real per-map DAT tables, native sprite/image use, bounds, saves and isolation.
#define EUD_CAMERA95_NO_MAIN
#include "native_eud_camera95.cpp"
#undef EUD_CAMERA95_NO_MAIN

static uint32_t read_byte96(campaign_ui& c,uint32_t address){return(c.eud95_read(address&~3u)>>(8*(address&3u)))&255u;}
static void write_byte96(campaign_ui& c,uint32_t address,uint8_t value){c.eud95_write(address&~3u,uint32_t(value)<<(8*(address&3u)),255u<<(8*(address&3u)));}
static void check_sprites96(const std::string& map){
 load95(map);auto& c=*g_campaign;c.eud95_initialize();auto& g=const_cast<game_state&>(c.game_st);
 require95(g.sprite_types.vec.data()!=c.global_st.sprite_types.vec.data(),"Sprite DAT aliases global templates");
 require95(g.image_types.vec.data()!=c.global_st.image_types.vec.data(),"Image DAT aliases global templates");
 for(unsigned i=0;i<517;++i){
  const auto& local=g.sprite_types.vec[i];const auto& original=c.global_st.sprite_types.vec[i];
  require95(local.image==c.get_image_type(ImageTypes(original.image)),"Sprite image pointer was not rebound locally");
  require95(((c.eud95_read(0x666160u+(i&~1u)*2)>>(16*(i&1)))&65535u)==uint32_t(ImageTypes(original.image)),"Sprite image ID differs from imported table");
  require95(read_byte96(c,0x665c48u+i)==original.visible,"Sprite visibility byte differs");
  require95(read_byte96(c,0x666570u+i)==uint32_t(original.unk0),"Sprite unknown byte differs");
  if(i>=130){
   require95(read_byte96(c,0x665ac0u+i-130)==uint32_t(original.selection_circle),"Sprite selection circle differs");
   require95(read_byte96(c,0x665e50u+i-130)==uint32_t(original.health_bar_size),"Sprite health-bar length differs");
   require95(read_byte96(c,0x665fd8u+i-130)==uint32_t(original.selection_circle_vpos),"Sprite selection height differs");
  }
 }
 for(unsigned i=0;i<209;++i)require95(g.flingy_types.vec[i].sprite==c.get_sprite_type(SpriteTypes(c.global_st.flingy_types.vec[i].sprite)),"Flingy sprite pointer was not rebound locally");
 for(unsigned i=0;i<999;++i){
  const auto& original=c.global_st.image_types.vec[i];
  require95(c.eud95_read(0x66ec48u+i*4)==uint32_t(original.iscript_id),"Image script ID differs from imported table");
  require95(read_byte96(c,0x667718u+i)==original.always_visible,"Image visibility byte differs");
  require95(read_byte96(c,0x66c150u+i)==original.is_clickable,"Image clickable byte differs");
  require95(read_byte96(c,0x66d4d8u+i)==original.has_iscript_animations,"Image script-enable byte differs");
  require95(read_byte96(c,0x66e860u+i)==original.has_directional_frames,"Image directional byte differs");
  require95(read_byte96(c,0x669e28u+i)==uint32_t(original.modifier),"Image drawing function differs");
  require95(read_byte96(c,0x669a40u+i)==uint32_t(original.color_shift),"Image remapping byte differs");
 }
 const auto originalSprite=c.eud95_read(0x6663bcu),originalScript=c.eud95_read(0x66ec48u);
 const auto originalVisible=c.eud95_read(0x665d74u),originalRemap=c.eud95_read(0x669a40u);
 const auto originalFlags=c.eud95_read(0x66c150u);
 auto clean=net_save();const auto originalSync=sync89();
 // These are real native fields: a newly created sprite now gets a Marine image.
 c.eud95_write(0x6663bcu,0,0xffffu);
 require95(g.sprite_types.vec[302].image==c.get_image_type(ImageTypes(0)),"Sprite image edit did not reach native table");
 auto* sprite=c.create_sprite(c.get_sprite_type(SpriteTypes(302)),xy(1000,1000),0);
 require95(sprite&&sprite->main_image->image_type==c.get_image_type(ImageTypes(0)),"Native sprite creation ignored DAT image edit");
 c.destroy_sprite(sprite);
 // Nonzero bytes are flags; preserve their byte values while using native gates.
 write_byte96(c,0x665c48u+302,0xff);
 require95(g.sprite_types.vec[302].visible==255,"Sprite flag byte was normalized");
 write_byte96(c,0x66c150u,0xff);
 image_t image{};sprite_t parent{};parent.owner=0;
 c.initialize_image(&image,c.get_image_type(ImageTypes(0)),&parent,{});
 require95(c.i_flag(&image,image_t::flag_clickable),"Image byte edit did not affect native initialization");
 write_byte96(c,0x66c150u,2);
 c.initialize_image(&image,c.get_image_type(ImageTypes(0)),&parent,{});
 require95(!c.i_flag(&image,image_t::flag_clickable)&&g.image_types.vec[0].is_clickable==2,"Native image flags did not use bit0 of raw bytes");
 // An alternate imported script must reach the native iscript selector.
 unsigned script=0;for(const auto& pair:c.global_st.iscript.scripts)if(pair.first!=int(originalScript)){script=unsigned(pair.first);break;}
 c.eud95_write(0x66ec48u,script);c.iscript_set_script(&image,image.image_type->iscript_id);
 require95(image.iscript_state.current_script->id==int(script),"Native image script selector ignored DAT edit");
 require95(sync89()!=originalSync,"Sprite/image DAT changes absent from synchronization hash");
 auto changed=net_save();auto changedWorld=world89();
 net_restore(clean);
 require95(g_campaign->eud95_read(0x6663bcu)==originalSprite&&g_campaign->eud95_read(0x66ec48u)==originalScript,"Clean snapshot retained later sprite/image DAT changes");
 net_restore(changed);
 require95(world89()==changedWorld&&g_campaign->eud95_read(0x66ec48u)==script,"Saved image DAT edits did not restore");
 auto& restored=*g_campaign;
 auto old=restored.eud95_read(0x6663bcu);bool rejected=false;
 try{restored.eud95_write(0x6663bcu,0xffff0000u|17);}catch(const std::exception&){rejected=true;}
 require95(rejected&&restored.eud95_read(0x6663bcu)==old,"Invalid second image ID partially changed first image ID");
 // Test97 allows an encoded DWORD until native script selection consumes it.
 restored.eud95_write(0x66ec48u,0xffffffffu);
 require95(restored.eud95_read(0x66ec48u)==0xffffffffu,"Encoded script ID lost raw bits");
 image_t guarded{};restored.iscript_set_script(&guarded,int(script));auto previousScript=guarded.iscript_state.current_script;
 rejected=false;try{restored.iscript_set_script(&guarded,restored.get_image_type(ImageTypes(0))->iscript_id);}catch(const std::exception&){rejected=true;}
 require95(rejected&&guarded.iscript_state.current_script==previousScript,"Invalid script ID reached native animation or changed selected script");
 restored.eud95_write(0x66ec48u,script);require95(restored.eud95_read(0x66ec48u)==script,"Encoded script ID failed to restore");
 for(uint32_t tail:{0x665c40u,0x665e4cu,0x665fd0u,0x666158u,0x666568u,0x666774u,0x667afcu,0x669e24u,0x66a20cu,0x66c534u,0x66d8bcu,0x66ec44u}){
  auto before=restored.eud95_read(tail);rejected=false;
  try{restored.eud95_write(tail,before|0xff000000u);}catch(const std::exception&){rejected=true;}
  require95(rejected&&restored.eud95_read(tail)==before,"DAT padding write was not rejected atomically");
 }
 // Render remapping0 with modifier9 through the actual software image renderer.
 net_restore(clean);auto& renderer=*g_campaign;
 write_byte96(renderer,0x669a40u,0);
 auto* rendered=renderer.create_sprite(renderer.get_sprite_type(SpriteTypes(0)),xy(1000,1000),0);
 require95(rendered!=nullptr,"Could not create image renderer fixture");
 const auto renderId=unsigned(rendered->main_image->image_type->id);
 write_byte96(renderer,0x669a40u+renderId,0);rendered->main_image->modifier=9;
 renderer.screen_pos={960,960};std::vector<uint8_t> pixels(renderer.screen_width*renderer.screen_height,1);
 renderer.draw_image(rendered->main_image,pixels.data(),renderer.screen_width,0);
 require95(std::any_of(pixels.begin(),pixels.end(),[](uint8_t pixel){return pixel!=1;}),"Remapping0 did not render native pixels");
 renderer.destroy_sprite(rendered);
 // Every global template is untouched, and a later map starts from originals.
 require95(uint32_t(ImageTypes(renderer.global_st.sprite_types.vec[302].image))==(originalSprite&65535u),"Sprite edit contaminated global assets");
 require95(uint32_t(renderer.global_st.image_types.vec[0].iscript_id)==originalScript,"Image edit contaminated global assets");
 load95(map);
 require95(g_campaign->eud95_read(0x6663bcu)==originalSprite&&g_campaign->eud95_read(0x66ec48u)==originalScript,"New map inherited sprite/image DAT changes");
 require95(g_campaign->eud95_read(0x665d74u)==originalVisible&&g_campaign->eud95_read(0x669a40u)==originalRemap&&g_campaign->eud95_read(0x66c150u)==originalFlags,"New map inherited raw image/sprite flags");
 std::cout<<"PASS "<<checks95<<" sprite/image DAT96 checks: all native entries, pointer isolation, native creation/rendering/scripts, atomic bounds, save and next-map reset\n";
}
#include <functional>
#include "eud_palette104_checks.h"

int main(int argc,char** argv){try{
 require95(native_replay::ENGINE==105,"Retained palette tests require engine105 sources");
 require95(argc==3,"Usage: native-eud-sprites96 CORE EUD_MAP");core89(argv[1]);check_sprites96(argv[2]);palette104(argv[2]);close_game();return 0;
}catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<'\n';return 1;}}

static_assert(native_replay::ENGINE==105,"Retained checks require engine105");
