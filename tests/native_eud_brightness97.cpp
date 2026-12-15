// Real palette/world rendering; logical fog and the independent minimap remain
// unchanged by the map's raw GameBrightness byte and neighboring padding.
#define EUD_CAMERA95_NO_MAIN
#include "native_eud_camera95.cpp"
#undef EUD_CAMERA95_NO_MAIN

static std::vector<uint8_t> minimap97(){
 std::vector<uint8_t> out(128*128);g_ui->draw_minimap_pixels(out.data(),128,{{0,0},{128,128}},false);return out;
}
static std::vector<uint8_t> unshaded97(){
 std::vector<uint8_t> out(g_ui->screen_width*g_ui->screen_height);
 g_ui->draw_tiles(out.data(),g_ui->screen_width);g_ui->draw_sprites(out.data(),g_ui->screen_width);return out;
}
static std::vector<uint8_t> frame97(){
 auto world=world89(),hash=sync89();openbw_render(0);
 require95(world89()==world&&sync89()==hash,"Brightness render changed simulation state");
 auto& surface=*g_ui->indexed_surface;auto* bytes=static_cast<uint8_t*>(surface.lock());
 std::vector<uint8_t> out;out.reserve(surface.w*surface.h);
 for(int y=0;y<surface.h;++y)out.insert(out.end(),bytes+y*surface.pitch,bytes+y*surface.pitch+surface.w);
 surface.unlock();return out;
}
static void brightness97(const std::string& map){
 load95(map);auto& c=*g_campaign;c.eud95_initialize();c.st.trigger_timer=1000000;
 c.current_selection_clear();c.draw_ui_elements=false;c.external_minimap=true;c.mouse_x=c.mouse_y=-100;
 c.clear_pending();c.targeting=false;c.screen_pos={64,64};c.fog_blur_radius=0;c.fog_level=11;
 require95(c.eud95_read(0x657a9c)==31,"New map brightness differs from retail initialization");
 uint32_t expected=0x89abcdef;c.eud95_write(0x657a9c,expected);
 for(uint32_t mask:{0u,0xffu,0xff00u,0xff0000u,0xff000000u,0x0f0ff0f0u,0xffffffffu}){
  c.eud95_write(0x657a9c,0xa5c35a1f,mask);expected=(expected&~mask)|(0xa5c35a1f&mask);
  require95(c.eud95_read(0x657a9c)==expected,"Raw brightness/padding masked write lost unrelated bits");
 }
 uint32_t untouched=0xfeedbeef;
 require95(!c.eud97_read_brightness97(0x657a9d,untouched)&&untouched==0xfeedbeef,"Unaligned brightness accessor admitted");
 require95(!c.eud97_write_brightness97(0x657aa0,0,~0u),"Brightness write escaped its DWORD");
 // Exhaust every byte: visible uses B, explored B>>1, unexplored zero. Each
 // palette index is independently bounded; B32..63 still has valid half-level.
 auto& tile=c.st.tiles[4+4*c.game_st.map_tile_width];sprite_t sprite{};sprite.position={144,144};c.fog_player=0;
 for(unsigned byte=0;byte<256;++byte){
  c.eud95_write(0x657a9c,0xa5c35a00u|byte);
  tile.visible=0;tile.explored=0;
  require95(c.fog_tile_level(4,4,1,true)==(byte<32?int(byte):0),"Visible brightness level differs");
  require95(c.fog_tile_level(4,4,1)==31&&c.sprite_position_explored(&sprite),"Visible logical fog depends on brightness");
  tile.visible=255;tile.explored=0;
  require95(c.fog_tile_level(4,4,1,true)==(byte/2<32?int(byte/2):0),"Explored brightness was clamped before halving");
  require95(c.fog_tile_level(4,4,1)==11&&c.sprite_position_explored(&sprite),"Explored logical fog depends on brightness");
  tile.explored=255;
  require95(c.fog_tile_level(4,4,1,true)==0&&c.fog_tile_level(4,4,1)==0&&!c.sprite_position_explored(&sprite),"Brightness revealed unexplored terrain");
 }
 require95(c.fog_tile_level(-1,4,1,true)==0&&c.fog_tile_level(4,int(c.game_st.map_tile_height),1,true)==0,"Brightness lookup crossed map bounds");
 // Compare the complete native indexed framebuffer with the imported palette
 // transform of real terrain and sprites. No synthetic image data substitutes.
 for(int mode=0;mode<4;++mode){
  c.fog_player=mode==3?-1:0;
  for(auto& t:c.st.tiles){t.visible=mode==0?0:255;t.explored=mode==2?255:0;}
  c.eud95_write(0x657a9c,31);frame97();auto plain=unshaded97();auto mini=minimap97();
  require95(std::any_of(plain.begin(),plain.end(),[](uint8_t b){return b!=0;}),"Brightness fixture lacks real terrain pixels");
  const bool logical=c.sprite_position_explored(&sprite);
  for(unsigned byte:{0u,1u,7u,15u,16u,30u,31u,32u,47u,63u,64u,255u}){
   c.eud95_write(0x657a9c,0x12345600u|byte);unsigned raw=mode==1?byte/2:mode==2?0:byte;unsigned level=raw<32?raw:0;
   auto expectedFrame=plain;if(level<31)for(auto& pixel:expectedFrame)pixel=c.tileset_img.dark_pcx.data[256*level+pixel];
   auto actual=frame97();require95(actual==expectedFrame,"Native framebuffer ignored brightness, used wrong palette row, or changed unshaded content");
   require95(minimap97()==mini,"World brightness changed independent minimap pixels");
   require95(c.sprite_position_explored(&sprite)==logical,"World brightness changed sprite exploration");
  }
 }
 // Local no-fog presentation still receives authored darkness. A non-EUD
 // game retains its normal fog-level preference and ignores the VM field.
 c.fog_player=-1;c.eud95_write(0x657a9c,0);auto dark=frame97();c.eud95_write(0x657a9c,31);auto bright=frame97();
 require95(dark!=bright,"Omniscient view skipped authored darkness");
 c.st.game->eud_enabled95=false;c.st.eud95.game_brightness97=0;require95(frame97()==bright,"Non-EUD game used authored brightness");c.st.game->eud_enabled95=true;
 for(auto& t:c.st.tiles){t.visible=0;t.explored=0;}
 c.fog_player=0;c.screen_pos={64,64};c.eud95_write(0x657a9c,31);auto clean=net_save();auto cleanWorld=world89(),cleanHash=sync89();
 c.eud95_write(0x657a9c,0xfeedc007);auto changed=net_save();auto changedWorld=world89(),changedHash=sync89();
 require95(changedWorld!=cleanWorld&&changedHash!=cleanHash,"Raw brightness absent from saved/hash state");
 net_restore(clean);require95(c.st.eud95.game_brightness97==31&&world89()==cleanWorld&&sync89()==cleanHash,"Brightness snapshot failed to rewind");
 net_restore(changed);require95(c.st.eud95.game_brightness97==0xfeedc007&&world89()==changedWorld&&sync89()==changedHash,"Raw brightness/padding did not round-trip");
 auto changedPixels=frame97();net_restore(clean);require95(frame97()!=changedPixels,"Restored brightness did not change native pixels");
 net_restore(changed);require95(frame97()==changedPixels,"Restored brightness retained stale native pixels");
 load95(map);g_campaign->eud95_initialize();require95(g_campaign->st.eud95.game_brightness97==31,"New map retained prior authored brightness");
 std::cout<<"PASS "<<checks95<<" EUD brightness97 checks\n";
}
int main(int argc,char** argv){try{require95(argc==3,"Usage: native-eud-brightness97 CORE EUD_MAP");core89(argv[1]);brightness97(argv[2]);close_game();return 0;}
catch(const std::exception& e){std::cerr<<"FAIL after "<<checks95<<" checks: "<<e.what()<<'\n';return 1;}}
