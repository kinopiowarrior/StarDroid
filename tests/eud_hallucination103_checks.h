// Verify image modifier16 against caller-owned shift.pcx pixel tables.
static void hallucination_pixels103(const std::string& map){
 open_vision100(map,true);g_campaign->eud95_initialize();
 auto* unit=find89(UnitTypes::Terran_Marine,0);check96(unit&&unit->sprite&&unit->sprite->main_image,"Hallucination scene unit missing");
 const auto before=world_bytes89();const auto hash=sync89();
 const auto old_pos=g_ui->screen_pos;const auto old_width=g_ui->screen_width,old_height=g_ui->screen_height;
 const auto old_shift=g_ui->tileset_img.shift_pcx103;
 g_ui->screen_width=40;g_ui->screen_height=16;
 grp_t grp{};grp.width=34;grp.height=8;grp.frames.resize(1);auto& frame=grp.frames[0];frame.size={34,8};frame.offset={0,0};
 for(unsigned y=0;y<8;++y){frame.line_data_offset.push_back(frame.data_container.size());frame.data_container.push_back(0x81);frame.data_container.push_back(32);
  for(unsigned x=0;x<32;++x)frame.data_container.push_back(uint8_t(y*32+x));frame.data_container.push_back(0x81);}
 sprite_t sprite{};sprite.position=unit->sprite->position;sprite.sprite_type=unit->sprite->sprite_type;
 image_t image=*unit->sprite->main_image;image.grp=&grp;image.frame_index=0;image.flags=0;image.offset={0,0};image.modifier=16;image.modifier_data1=0;image.modifier_data2=0;image.sprite=&sprite;
 const char* names[]={"badlands","platform","install","AshWorld","Jungle","Desert","Ice","Twilight"};
 const uint8_t background=37;std::vector<uint8_t> pixels(40*16+1024,background);auto* target=pixels.data()+512;
 for(unsigned tileset=0;tileset<8;++tileset){
  const auto raw=read_asset(-1,std::string("Tileset/")+names[tileset]+"/shift.pcx");
  check96(!raw.empty(),"Original tileset shift.pcx missing");const auto expected=load_pcx_data(raw);
  const auto& loaded=g_ui->all_tileset_img[tileset].shift_pcx103;
  check96(expected.width==256&&expected.height==1&&expected.data==loaded.data,"Native shift palette differs from imported asset");
  g_ui->tileset_img.shift_pcx103=loaded;
  for(unsigned owner:{0u,7u,11u})for(bool flipped:{false,true})for(xy pos:{xy(3,4),xy(-10,4),xy(30,4),xy(3,-3),xy(3,13)}){
   sprite.owner=owner;image.flags=flipped?image_t::flag_horizontally_flipped:0;
   std::fill(pixels.begin(),pixels.end(),background);g_ui->screen_pos=g_ui->get_image_map_position(&image)-pos;
   g_ui->draw_image(&image,target,40,owner);
   for(int y=0;y<16;++y)for(int x=0;x<40;++x){
    const int dy=y-pos.y,dx=x-pos.x;const int sx=flipped?33-dx:dx;
    const uint8_t wanted=dy>=0&&dy<8&&sx>=1&&sx<33?expected.data[dy*32+sx-1]:background;
    check96(target[y*40+x]==wanted,"Hallucination raster differs from exact shift pixel table");
   }
   check96(std::all_of(pixels.begin(),pixels.begin()+512,[&](uint8_t v){return v==background;})&&std::all_of(pixels.end()-512,pixels.end(),[&](uint8_t v){return v==background;}),"Hallucination raster escaped output bounds");
  }
 }
 image.flags=0;g_ui->screen_pos=g_ui->get_image_map_position(&image)-xy(3,4);
 for(auto selector: {std::pair<int,int>{1,0},{0,1},{-1,0}}){
  image.modifier_data1=selector.first;image.modifier_data2=selector.second;
  std::fill(pixels.begin(),pixels.end(),background);
  reject96([&]{g_ui->draw_image(&image,target,40,0);},"Out-of-table hallucination selector was accepted");
  check96(std::all_of(pixels.begin(),pixels.end(),[&](uint8_t v){return v==background;}),"Rejected hallucination selector drew partial pixels");
 }
 g_ui->screen_pos=old_pos;g_ui->screen_width=old_width;g_ui->screen_height=old_height;g_ui->tileset_img.shift_pcx103=old_shift;
 check96(before==world_bytes89()&&hash==sync89(),"Hallucination renderer mutated simulation state");
}
