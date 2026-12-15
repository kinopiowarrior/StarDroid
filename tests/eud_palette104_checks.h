// Original fixtures exercise raw Images.dat remapping and native blend pixels.
static void reject_palette104(const std::function<void()>& f,const char* why){bool threw=false;try{f();}catch(const std::exception&){threw=true;}require95(threw,why);}
static void palette104(const std::string& map){
 load95(map);auto& c=*g_campaign;c.eud95_initialize();
 const auto clean=net_save();const uint32_t original=c.eud95_read(0x669a40u);
 for(unsigned value=0;value<256;++value){
  c.eud95_write(0x669a40u,value*0x01010101u);
  require95(c.eud95_read(0x669a40u)==value*0x01010101u,"Packed remap staging lost raw bytes");
 }
 c.eud95_write(0x669a40u,0xa8a8a8a8u);require95(c.eud95_read(0x669a40u)==0xa8a8a8a8u,"Random Hero raw remap staging rejected");
 c.eud95_write(0x669a40u,0x07060504u,0x0f0f0f0fu);
 require95(c.eud95_read(0x669a40u)==0xa7a6a5a4u,"Masked remap staging overwrote unrelated bits");
 c.eud95_write(0x669a40u,original);
 const uint32_t last=c.eud95_read(0x669e24u);
 reject_palette104([&]{c.eud95_write(0x669e24u,0xff123456u);},"Remap alignment padding overwrite admitted");
 require95(c.eud95_read(0x669e24u)==last,"Rejected packed remap write partially mutated table");
 // The imported blend palette is selected once when each image initializes.
 c.eud95_write(0x6663bcu,0,0xffffu); // Sprite302 now explicitly selects image0.
 write_byte96(c,0x669e28u,9);write_byte96(c,0x669a40u,1);
 auto* first=c.create_sprite(c.get_sprite_type(SpriteTypes(302)),xy(700,700),0);require95(first&&first->main_image,"Missing first captured-remap sprite");
 const size_t first_id=first->main_image->index;require95(first->main_image->remap_palette104==1,"Image did not capture blend1");
 write_byte96(c,0x669a40u,7);
 auto* second=c.create_sprite(c.get_sprite_type(SpriteTypes(302)),xy(800,700),0);require95(second&&second->main_image,"Missing second captured-remap sprite");
 const size_t second_id=second->main_image->index;require95(first->main_image->remap_palette104==1&&second->main_image->remap_palette104==7,"DAT change retroactively changed old image or missed new image");
 auto saved=net_save();const auto saved_world=world_bytes89();const auto saved_hash=sync89();
 first->main_image->remap_palette104=6;require95(sync89()!=saved_hash,"Captured palette missing from deterministic hash");
 write_byte96(c,0x669a40u,2);net_restore(saved);
 require95(world_bytes89()==saved_world,"Captured-remap save roundtrip changed world");
 require95(g_ui->st.images_container.try_get(first_id)->remap_palette104==1&&g_ui->st.images_container.try_get(second_id)->remap_palette104==7,"Save failed to preserve distinct captured remaps");
 require95(read_byte96(*g_campaign,0x669a40u)==7,"Saved DAT selector failed to restore independently");
 auto& g=*g_campaign;const auto old_pos=g.screen_pos;const auto old_w=g.screen_width,old_h=g.screen_height;const auto old_light=g.tileset_img.light_pcx;
 g.screen_width=40;g.screen_height=16;
 grp_t grp{};grp.width=34;grp.height=8;grp.frames.resize(1);auto& frame=grp.frames[0];frame.size={34,8};frame.offset={0,0};
 for(unsigned y=0;y<8;++y){frame.line_data_offset.push_back(frame.data_container.size());frame.data_container.push_back(0x81);frame.data_container.push_back(32);for(unsigned x=0;x<32;++x)frame.data_container.push_back(uint8_t(y*32+x));frame.data_container.push_back(0x81);}
 sprite_t parent{};parent.position={500,500};parent.sprite_type=g.get_sprite_type(SpriteTypes(0));parent.owner=0;
 image_t image{};g.initialize_image(&image,g.get_image_type(ImageTypes(0)),&parent,{});image.grp=&grp;image.frame_index=0;image.offset={0,0};image.sprite=&parent;image.modifier=9;
 const char* tilesets[]={"badlands","platform","install","AshWorld","Jungle","Desert","Ice","Twilight"};
 const char* palettes[]={"ofire","gfire","bfire","bexpl","trans50","red","green"};
 for(unsigned tileset=0;tileset<8;++tileset){
  std::array<pcx_image,7> expected;
  for(unsigned k=0;k<7;++k){expected[k]=load_pcx_data(read_asset(-1,std::string("Tileset/")+tilesets[tileset]+"/"+palettes[k]+".pcx"));require95(expected[k].width==256&&expected[k].data==g.all_tileset_img[tileset].light_pcx[k].data,"Imported blend palette differs from native backing");}
  g.tileset_img.light_pcx=g.all_tileset_img[tileset].light_pcx;
  for(unsigned selector=0;selector<=7;++selector)for(uint8_t background:{uint8_t(0),uint8_t(37),uint8_t(255)})for(bool flipped:{false,true})for(xy pos:{xy(3,4),xy(-10,4),xy(30,4),xy(3,-3),xy(3,13)}){
   write_byte96(g,0x669a40u,uint8_t(selector));g.initialize_image(&image,g.get_image_type(ImageTypes(0)),&parent,{});
   image.grp=&grp;image.frame_index=0;image.offset={0,0};image.modifier=9;image.flags=flipped?image_t::flag_horizontally_flipped:0;
   require95(image.remap_palette104==selector,"Image selected wrong blend palette");
   // An unrelated later DAT write must not change this existing image.
   write_byte96(g,0x669a40u,uint8_t((selector+1)%8));
   std::vector<uint8_t> pixels(40*16+1024,background);auto* target=pixels.data()+512;g.screen_pos=g.get_image_map_position(&image)-pos;
   const auto before=sync89();g.draw_image(&image,target,40,0);require95(sync89()==before,"Blend rendering changed canonical simulation");
   for(int y=0;y<16;++y)for(int x=0;x<40;++x){
    const int dy=y-pos.y,dx=x-pos.x,sx=flipped?33-dx:dx;uint8_t want=background;
    if(dy>=0&&dy<8&&sx>=1&&sx<33){const unsigned pixel=unsigned(dy*32+sx-1);if(!selector)want=uint8_t(pixel);else {const auto& table=expected[selector-1].data;const size_t row=uint8_t(pixel-1);want=row<table.size()/256?table[row*256+background]:0;}}
    require95(target[y*40+x]==want,"Native blend raster differs from imported palette pixels");
   }
   require95(std::all_of(pixels.begin(),pixels.begin()+512,[&](uint8_t v){return v==background;})&&std::all_of(pixels.end()-512,pixels.end(),[&](uint8_t v){return v==background;}),"Blend renderer escaped output guards");
  }
 }
 g.screen_pos=g.get_image_map_position(&image)-xy(3,4);image.flags=0;
 for(unsigned selector:{8u,168u,255u}){
  write_byte96(g,0x669a40u,uint8_t(selector));g.initialize_image(&image,g.get_image_type(ImageTypes(0)),&parent,{});image.grp=&grp;image.frame_index=0;image.modifier=9;image.flags=0;
  std::vector<uint8_t> pixels(40*16,37);reject_palette104([&]{g.draw_image(&image,pixels.data(),40,0);},"Undefined blend selector rendered as supported");
  require95(std::all_of(pixels.begin(),pixels.end(),[](uint8_t p){return p==37;}),"Unsupported blend selector drew partial pixels");
  image.modifier=0;g.draw_image(&image,pixels.data(),40,0);require95(std::any_of(pixels.begin(),pixels.end(),[](uint8_t p){return p!=37;}),"Unused raw palette byte blocked normal image rendering");
 }
 g.screen_pos=old_pos;g.screen_width=old_w;g.screen_height=old_h;g.tileset_img.light_pcx=old_light;
 auto clean_copy=clean;net_restore(clean_copy);
 require95(g_campaign->eud95_read(0x669a40u)==original,"Palette fixture leaked DAT state across restore");
 std::cout<<"PASS "<<checks95<<" palette104 checks: raw staging, eight selectors, all tilesets, clipping/flips, captures, save and hash\n";
}
