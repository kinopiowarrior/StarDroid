#define main selection105_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==105,"Selection renderer evidence requires ENGINE105");
static unsigned checks105=0,pixelCases105=0,saveFrames105=0,replayFrames105=0;
static void need105(bool ok,const char*why){++checks105;need89(ok,why);}
static void load105(const std::string&file,int viewer=0,unsigned timing=1,int interfaceMode=0){
 close_game();open_archive(3,file);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,interfaceMode,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
}
static void tick105(){if(g_ui->st.current_frame%native_network_turn_frames97==0){std::array<std::vector<uint8_t>,8>batch;net_apply_all(batch);}net_step();}
static std::vector<uint8_t> render_image105(image_t*image){
 auto&c=*g_campaign;c.screen_pos=c.get_image_map_position(image)-xy(40,40);
 std::vector<uint8_t>pixels(c.screen_width*c.screen_height,37);c.draw_image(image,pixels.data(),c.screen_width,c.st.players[image->sprite->owner].color);return pixels;
}
static void pixels105(const std::string&file){
 load105(file);auto&c=*g_campaign;c.eud95_initialize();c.st.trigger_timer=1000000;
 auto palette=load_pcx_data(read_asset(-1,"game/tselect.pcx"));auto team=load_pcx_data(read_asset(-1,"game/tunit.pcx"));
 need105(palette.width==24&&palette.height==1&&std::equal(palette.data.begin(),palette.data.end(),c.img.selection_colors.begin()),"Selection palette does not match imported24byte asset");
 const auto originalSelection=c.img.selection_colors;const auto originalTeam=c.img.player_unit_colors;const auto before=world_bytes89();
 c.screen_width=48;c.screen_height=18;
 grp_t grp{};grp.width=47;grp.height=13;grp.frames.resize(1);auto&frame=grp.frames[0];frame.size={36,8};frame.offset={3,2};
 // Every byte appears once. Both transparent skips and repeated-color runs
 // exercise actual RLE consumers; asymmetric margins expose an illicit flip.
 for(unsigned y=0;y<8;++y){frame.line_data_offset.push_back(frame.data_container.size());frame.data_container.push_back(0x81);frame.data_container.push_back(32);for(unsigned x=0;x<32;++x)frame.data_container.push_back(uint8_t(y*32+x));frame.data_container.push_back(0x42);frame.data_container.push_back(uint8_t(y+1));frame.data_container.push_back(0x81);}
 sprite_t parent{};parent.position={1000,1000};parent.sprite_type=c.get_sprite_type(SpriteTypes(0));
 image_t image{};c.initialize_image(&image,c.get_image_type(ImageTypes(0)),&parent,xy(7,-3));image.grp=&grp;image.modifier=13;
 for(unsigned selector=0;selector<3;++selector)for(unsigned owner:{0u,1u,7u,11u})for(bool flipped:{false,true})for(xy anchor:{xy(4,5),xy(-15,5),xy(40,5),xy(4,-2),xy(4,15)}){
  parent.owner=owner;image.modifier_data1=int(selector);image.modifier_data2=255;image.flags=flipped?image_t::flag_horizontally_flipped:0;
  // Position is calculated independently from the image header, including
  // retail flipped geometry, while pixel rows deliberately remain unflipped.
  const xy expectedMap=parent.position+image.offset+xy(flipped?int(grp.width/2)-int(frame.offset.x+frame.size.x):int(frame.offset.x)-int(grp.width/2),int(frame.offset.y)-int(grp.height/2));
  need105(c.get_image_map_position(&image)==expectedMap,"Image flip placement differs from GRP geometry");c.screen_pos=expectedMap-anchor;
  std::vector<uint8_t>guard(48*18+2048,37);auto*out=guard.data()+1024;const auto hash=sync89();c.draw_image(&image,out,48,owner);
  for(int y=0;y<18;++y)for(int x=0;x<48;++x){uint8_t want=37;const int dx=x-anchor.x,dy=y-anchor.y;
   if(dy>=0&&dy<8&&dx>=1&&dx<=34){const unsigned raw=dx<=32?unsigned(dy*32+dx-1):unsigned(dy+1);want=uint8_t(raw);if(raw>=1&&raw<=8)want=palette.data[selector*8+raw-1];else if(raw>=9&&raw<16)want=team.data[owner*8+raw-8];}
   need105(out[y*48+x]==want,"SelectionCircle raster differs from independent imported-palette oracle");
  }
  need105(std::all_of(guard.begin(),guard.begin()+1024,[](uint8_t x){return x==37;})&&std::all_of(guard.end()-1024,guard.end(),[](uint8_t x){return x==37;}),"SelectionCircle clipping escaped output guards");
  need105(sync89()==hash&&c.img.selection_colors==originalSelection&&c.img.player_unit_colors==originalTeam,"SelectionCircle drawing mutated simulation or shared palettes");++pixelCases105;
 }
 image.flags=0;image.modifier_data1=1;image.modifier_data2=0;c.screen_pos=c.get_image_map_position(&image)-xy(4,5);std::vector<uint8_t>expected(48*18,37);c.draw_image(&image,expected.data(),48,0);
 image.modifier_data1=257;image.modifier_data2=123;std::vector<uint8_t>same(48*18,37);c.draw_image(&image,same.data(),48,0);need105(same==expected,"Selection handler did not use only low coloringData BYTE");
 for(int selector:{3,127,255}){image.modifier_data1=selector;std::vector<uint8_t>pixels(48*18,37);bool failed=false;try{c.draw_image(&image,pixels.data(),48,0);}catch(const std::runtime_error&){failed=true;}need105(failed&&std::all_of(pixels.begin(),pixels.end(),[](uint8_t x){return x==37;}),"Out-of-asset selection palette read accepted or partially rendered");}
 image.modifier=0;image.modifier_data1=255;std::vector<uint8_t>normal(48*18,37);c.draw_image(&image,normal.data(),48,0);need105(std::any_of(normal.begin(),normal.end(),[](uint8_t x){return x!=37;}),"Unused selection selector blocked ordinary renderer");
 compare_world89(before,"Selection raster tests changed canonical world");std::cout<<"PASS all256 source pixels, three imported selection rows, team overlap, lowBYTE, nonflip dispatch, clipped guards and unchanged palettes\n";
}
static void saved105(const std::string&file){
 load105(file);auto&c=*g_campaign;c.eud95_initialize();c.st.trigger_timer=1000000;auto*u=find89(UnitTypes::Terran_Marine,0);need105(u&&u->sprite,"Missing live image fixture");
 c.eud95_write_bytes(0x669e28+233,13,1);auto*dot=c.create_image(c.get_image_type(ImageTypes(233)),u->sprite,xy(0,0),c.image_order_top);
 need105(dot&&dot->modifier==13&&dot->grp->frames.size()==2,"Authored image233 Nuke Target Dot failed native creation");
 const std::array<size_t,2>targets{{u->sprite->main_image->index,dot->index}};
 // Native image state is saved already; verify all three palette selectors
 // with nonzero high coloringData and the ordinary next draw after restore.
 for(size_t id:targets)for(int selector=0;selector<3;++selector){auto*i=g_ui->st.images_container.try_get(id);i->modifier=13;i->modifier_data1=selector;i->modifier_data2=173;auto saved=net_save();const auto world=world_bytes89();auto pixels=render_image105(i);i->modifier_data1=(selector+1)%3;net_restore(saved);i=g_ui->st.images_container.try_get(id);need105(i&&i->modifier==13&&i->modifier_data1==selector&&i->modifier_data2==173,"Saved SelectionCircle parameters were lost");compare_world89(world,"Selection image save changed world");need105(render_image105(i)==pixels,"Saved SelectionCircle raster differs");}
 std::cout<<"PASS live SelectionCircle image parameters and exact pixel save restoration\n";
}
static std::vector<uint64_t> authored105(const std::string&file,int viewer,unsigned timing,int interfaceMode){
 load105(file,viewer,timing,interfaceMode);std::vector<uint64_t>hashes;std::vector<uint8_t>saved,pixels;size_t imageId=0;
 for(unsigned n=0;n<96;++n){tick105();hashes.push_back(sync89());if(n==3){image_t*found=nullptr;for(auto*u:ptr(g_ui->st.player_units[0]))if(u->sprite&&u->sprite->main_image&&u->sprite->main_image->modifier==13)found=u->sprite->main_image;need105(found,"Authored Images.dat13 failed native trigger creation");imageId=found->index;saved=net_save();pixels=render_image105(found);need105(std::any_of(pixels.begin(),pixels.end(),[](uint8_t x){return x!=37;}),"Authored modifier13 image produced no native pixels");render89();}}
 const auto end=world_bytes89(),replay=native_replay::save();net_restore(saved);need105(render_image105(g_ui->st.images_container.try_get(imageId))==pixels,"Authored image saved pixels differ");
 for(unsigned n=4;n<96;++n){tick105();need105(sync89()==hashes[n],"Selection save continuation hash differs");++saveFrames105;}compare_world89(end,"Selection save final world differs");
 native_replay::open(replay.data(),replay.size());for(unsigned n=0;n<96;++n){native_step();need105(sync89()==hashes[n],"Selection replay frame differs");if(n==3){need105(render_image105(g_ui->st.images_container.try_get(imageId))==pixels,"Selection replay pixels differ");render89();}++replayFrames105;}compare_world89(end,"Selection replay final world differs");return hashes;
}
int main(int argc,char**argv){try{std::cout<<std::unitbuf;need105(argc==3,"Usage DATA FIXTURES");core89(argv[1]);std::string file=std::string(argv[2])+"/selection105-image-modifier.scx";pixels105(file);saved105(file);for(int mode:{0,2})for(unsigned timing:{1u,2u}){auto a=authored105(file,0,timing,mode),b=authored105(file,1,timing,mode);need105(a==b,"Local viewer changed selection simulation");}close_game();std::cout<<"RESULT {\"engineVersion\":105,\"checks\":"<<checks105<<",\"pixelCases\":"<<pixelCases105<<",\"saveFrames\":"<<saveFrames105<<",\"replayFrames\":"<<replayFrames105<<",\"passed\":true}\n";return 0;}catch(const std::exception&ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}
