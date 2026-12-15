// Original CC0 minimap memory/rendering/save/replay regression.
#define main minimap101_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
#include <functional>
static unsigned miniChecks101=0;
static void mini_need101(bool value,const char* message){++miniChecks101;need89(value,message);}
template<class F> static void mini_reject101(F fn,const char* why){bool caught=false;try{fn();}catch(const std::exception&){caught=true;}mini_need101(caught,why);}
static void mini_load101(const std::string& path){
 close_game();open_archive(3,path);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,2,2,2,2,2,2};
 configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true);
 mini_need101(g_campaign&&g_ui->game_st.eud_enabled95,"Minimap fixture did not start EUD UMS");
}
static void mini_step101(){
 if(native_replay::is_active()){native_step();return;}
 if(g_ui->st.current_frame%4==0){collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;batch[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);}
 net_step();
}
static uint32_t mini_word101(uint32_t at){uint32_t value=0;mini_need101(g_ui->eud101_read_minimap101(at,value),"Minimap probe rejected valid DWORD");return value;}
static uint8_t mini_byte101(unsigned owner){const uint32_t at=0x581dd6u+owner;return uint8_t(mini_word101(at&~3u)>>(8*(at&3)));}
static unsigned mini_pixel101(unit_t* unit,const std::vector<uint8_t>& pixels,unsigned pitch=132,unsigned inset=2){
 const unsigned x=unsigned(unit->sprite->position.x)*128/unsigned(g_ui->game_st.map_width);
 const unsigned y=unsigned(unit->sprite->position.y)*128/unsigned(g_ui->game_st.map_height);
 return pixels[(y+inset)*pitch+x+inset];
}
static std::vector<uint8_t> mini_render101(){
 std::vector<uint8_t> pixels(132*132,0xa5);g_ui->draw_minimap_pixels(pixels.data(),132,{{2,2},{130,130}},false);
 mini_need101(pixels[0]==0xa5&&pixels[131]==0xa5&&pixels.back()==0xa5,"Minimap renderer wrote outside supplied rectangle");return pixels;
}
static void mini_memory_pixels101(const std::string& path){
 mini_load101(path);g_campaign->eud95_initialize();g_ui->fog_player=-1;g_ui->minimap_terrain=false;
 std::array<unit_t*,12> units{};std::array<uint8_t,12> initial{};
 for(unsigned p=0;p<12;p++){
  units[p]=find89(UnitTypes::Terran_Marine,p);mini_need101(units[p]!=nullptr,"Minimap scene lost one of twelve owners");
  initial[p]=g_ui->img.player_minimap_colors[g_ui->display_player_color(g_ui->st.players[p].color,p)];
  mini_need101(mini_byte101(p)==initial[p],"Default minimap memory does not follow imported PCX/COLR");
 }
 const unsigned c11=g_ui->display_player_color(g_ui->st.players[11].color,11);
 mini_need101((mini_word101(0x581dd4)&0xffffu)==uint32_t(g_ui->img.player_unit_colors[c11][6])+(uint32_t(g_ui->img.player_unit_colors[c11][7])<<8),"Leading mixed word fabricated owner11 unit-palette bytes");
 mini_need101((mini_word101(0x581de0)>>16)==0,"Trailing classic zero-fill padding differs");
 const auto originalUnitPalettes=g_ui->img.player_unit_colors;
 for(unsigned p=0;p<12;p++)for(unsigned value=0;value<256;value++){
  const uint32_t at=0x581dd6u+p;g_campaign->eud95_write_bytes(at,value,1);
  mini_need101(g_campaign->eud95_read_bytes(at,1)==value,"Raw palette byte was clamped to army-color range");
  const auto pixels=mini_render101();mini_need101(mini_pixel101(units[p],pixels)==value,"Actual minimap pixel ignored raw palette byte");
  if(p==11){const auto* rgba=g_ui->minimap_rgba();const size_t offset=(64*128+88)*4;
   for(unsigned channel=0;channel<3;channel++)mini_need101(rgba[offset+channel]==g_ui->tileset_img.wpe[value*4+channel],"Independent HUD minimap RGBA did not use raw palette index");
   mini_need101(rgba[offset+3]==255,"HUD minimap pixel lost opaque alpha");}
  g_ui->eud101_validate_minimap101();
 }
 for(unsigned p=0;p<12;p++)for(unsigned bit=0;bit<8;bit++){
  const uint32_t at=0x581dd6u+p,shift=(at&3)*8;g_campaign->eud95_write_bytes(at,0x55,1);
  const auto before=mini_word101(at&~3u);const uint32_t mask=1u<<(shift+bit);
  g_campaign->eud95_write(at&~3u,before^mask,mask);
  mini_need101(mini_word101(at&~3u)==(before^mask),"Masked palette bit write changed neighboring bytes/bits");
 }
 mini_need101(g_ui->img.player_unit_colors==originalUnitPalettes,"Minimap writes altered unit sprite palettes");
 // A complete-word destructive reader may temporarily touch immutable neighbors,
 // but must restore them before a pass/save. Test both nonzero prefix and suffix.
 for(uint32_t at:{0x581d74u,0x581dd4u,0x581de0u}){
  const uint32_t before=mini_word101(at);g_campaign->eud95_write(at,0);
  mini_need101(mini_word101(at)==0,"Mixed-word destructive read did not observe transient bytes");
  g_campaign->eud95_write(at,before);g_ui->eud101_validate_minimap101();
 }
 for(unsigned p=0;p<12;p++)g_campaign->eud95_write_bytes(0x581dd6u+p,initial[p],1);
 mini_need101(g_ui->st.eud95.minimap_words101.empty(),"Restoring palette baseline retained redundant overlay");
 const auto hash=sync89();g_ui->eud101_write_minimap101(0x581dd8,mini_word101(0x581dd8)^0x100u,0xffffffffu);
 mini_need101(sync89()!=hash,"Palette override was omitted from synchronization hash");
 g_ui->eud101_write_minimap101(0x581dd8,g_ui->eud101_minimap_original_word101(0x581dd8),0xffffffffu);
 mini_need101(sync89()==hash,"Restoring raw palette changed synchronization hash");
 // Existing own-unit and resource colors take precedence over player entries.
 for(int i=0;i<3;i++)mini_step101();g_ui->fog_player=0;
 g_campaign->eud95_write_bytes(0x581dd6,211,1);
 auto pixels=mini_render101();mini_need101(mini_pixel101(units[0],pixels)==unsigned(g_ui->tileset_img.own_minimap_color),"Own unit lost its separate green minimap color");
 auto* resource=find89(UnitTypes::Resource_Mineral_Field,0);mini_need101(resource!=nullptr,"Minimap scene resource missing");
 mini_need101(mini_pixel101(resource,pixels)==unsigned(g_ui->tileset_img.resource_minimap_color),"Mineral resource lost its separate cyan minimap color");
 std::cout<<"PASS twelve owners, all256 byte values, masked bits, actual indexed/RGBA pixels, own/resource rules, palette isolation and hash\n";
}
static void mini_unit_pixels101(const std::string& path){
 mini_load101(path);g_campaign->eud95_initialize();const auto immutable=g_ui->img.player_unit_colors;
 std::array<std::array<uint8_t,8>,12> initial{};
 for(unsigned owner=0;owner<12;owner++)initial[owner]=g_ui->unit_player_colors101(owner,g_ui->st.players[owner].color);
 // Original literal GRP exercises the production sprite decoder and palette
 // remapping, with every shade represented regardless of original sprite art.
 grp_t grp;grp.width=8;grp.height=1;grp.frames.resize(1);
 auto& frame=grp.frames[0];frame.size={8,1};frame.offset={0,0};frame.line_data_offset.push_back(0);
 frame.data_container={8,8,9,10,11,12,13,14,15};
 const uint8_t background=37;std::vector<uint8_t> pixels(32*32,background);
 auto draw=[&](image_t& image){
  std::fill(pixels.begin(),pixels.end(),background);g_ui->screen_pos=g_ui->get_image_map_position(&image)-xy(8,8);
  g_ui->draw_image(&image,pixels.data(),32,g_ui->st.players[image.sprite->owner].color);
  mini_need101(pixels[8*32+7]==background&&pixels[8*32+16]==background&&pixels.front()==background&&pixels.back()==background,"Unit palette renderer escaped eight-pixel fixture");
 };
 for(unsigned owner=0;owner<12;owner++){
  auto* unit=find89(UnitTypes::Terran_Marine,owner);mini_need101(unit&&unit->sprite&&unit->sprite->main_image,"Unit palette scene missing owner sprite");
  image_t image=*unit->sprite->main_image;image.grp=&grp;image.frame_index=0;image.flags=0;image.offset={0,0};image.modifier=0;
  auto expected=initial[owner];
  for(unsigned shade=0;shade<8;shade++)for(unsigned value=0;value<256;value++){
   const uint32_t at=0x581d76+8*owner+shade;g_campaign->eud95_write_bytes(at,value,1);expected[shade]=uint8_t(value);
   mini_need101(g_campaign->eud95_read_bytes(at,1)==value,"Unit ramp byte clamped or read from wrong owner");draw(image);
   for(unsigned pixel=0;pixel<8;pixel++)mini_need101(pixels[8*32+8+pixel]==expected[pixel],"Actual sprite pixel ignored unit ramp or changed neighboring shade");
  }
  for(unsigned shade=0;shade<8;shade++)for(unsigned bit=0;bit<8;bit++){
   const uint32_t at=0x581d76+8*owner+shade,word=at&~3u,mask=1u<<((at&3u)*8+bit),before=mini_word101(word);
   g_campaign->eud95_write(word,before^mask,mask);mini_need101(mini_word101(word)==(before^mask),"Masked unit-ramp write changed adjacent bits");
  }
  for(unsigned shade=0;shade<8;shade++)g_campaign->eud95_write_bytes(0x581d76+8*owner+shade,20+owner+shade,1);
  expected=g_ui->unit_player_colors101(owner,g_ui->st.players[owner].color);
  image.modifier=1;draw(image);for(unsigned pixel=0;pixel<8;pixel++)mini_need101(pixels[8*32+8+pixel]==expected[pixel],"Draw function1 ignored unit ramp");
  const auto& light=g_ui->tileset_img.light_pcx[4].data;
  for(int modifier:{2,3,4,5,6,7}){
   image.modifier=modifier;image.modifier_data1=255;draw(image);
   for(unsigned pixel=0;pixel<8;pixel++){
    const unsigned index=uint8_t(expected[pixel]-1);const uint8_t want=index>=light.size()/256?0:light[256*index+background];
    mini_need101(pixels[8*32+8+pixel]==want,"Cloak/translucent renderer did not remap mutable unit palette before blending");
   }
  }
  const unsigned target=(owner+1)%12;image.modifier=14;image.modifier_data1=target;draw(image);
  const auto overrideRamp=g_ui->unit_player_colors101(target,g_ui->st.players[target].color);
  for(unsigned pixel=0;pixel<8;pixel++)mini_need101(pixels[8*32+8+pixel]==overrideRamp[pixel],"Flag OverrideColor used sprite owner instead of palette owner");
 }
 const uint32_t mixed=mini_word101(0x581dd4);g_campaign->eud95_write(0x581dd4,0x44332211);
 auto last=g_ui->unit_player_colors101(11,g_ui->st.players[11].color);
 mini_need101(last[6]==0x11&&last[7]==0x22&&mini_byte101(0)==0x33&&mini_byte101(1)==0x44,"Shared unit/minimap DWORD did not update all four bytes");
 g_campaign->eud95_write(0x581dd4,mixed);
 for(unsigned owner=0;owner<12;owner++)for(unsigned shade=0;shade<8;shade++)g_campaign->eud95_write_bytes(0x581d76+8*owner+shade,initial[owner][shade],1);
 mini_need101(g_ui->st.eud95.minimap_words101.empty(),"Restored unit ramps left redundant overlay");
 mini_need101(g_ui->img.player_unit_colors==immutable,"Mutable unit ramps modified immutable imported palettes");
 g_ui->eud101_validate_minimap101();
 std::cout<<"PASS all96 unit-ramp bytes/all256 values and768 masked bits through actual sprite pixels, blend paths, OverrideColor and shared DWORD\n";
}
static void mini_prefix101(const std::string& path){
 mini_load101(path);g_campaign->eud95_initialize();auto& e=g_ui->st.eud95;e.owner=0;
 const uint32_t original=mini_word101(0x581d74);const auto alliance=g_ui->st.alliances[1][10];
 const uint32_t changed=(original^0x55000000u);g_campaign->eud95_write(0x581d74,changed);
 mini_need101((e.minimap_words101.at(0x581d74)&0xffffu)==0,"Viewer prefix leaked into synchronized canonical palette state");
 e.owner=1;g_ui->st.alliances[1][10]=1;
 mini_need101((mini_word101(0x581d74)&0xffu)==1,"Palette prefix did not follow actual current-owner alliances");g_ui->eud101_validate_minimap101();
 g_ui->st.alliances[1][10]=alliance;e.owner=0;g_campaign->eud95_write(0x581d74,original);
 auto valid=net_save();g_campaign->eud95_write(0x581d74,0);
 mini_need101(g_ui->eud101_palette_prefix_pending101&&mini_word101(0x581d74)==0,"Destructive prefix reader was not retained transiently");
 mini_need101(e.minimap_words101.empty(),"Incomplete prefix reader leaked into canonical state");
 mini_reject101([&]{net_save();},"Public save accepted an incomplete prefix reader");
 g_campaign->eud95_write(0x581d74,original);mini_need101(!g_ui->eud101_palette_prefix_pending101,"Restored prefix reader remained pending");
 g_campaign->eud95_write(0x581d74,0);net_restore(valid);
 mini_need101(!g_ui->eud101_palette_prefix_pending101&&mini_word101(0x581d74)==original,"Successful restore retained pending prefix transaction");
 std::cout<<"PASS viewer-derived immutable prefix, canonical low16, pending reader public-save rejection and restore reset\n";
}
static std::vector<uint8_t> mini_unchecked_save101(unsigned version=14){
 std::vector<uint8_t> bytes;native_save::Codec c(false,bytes,g_ui->st);c.version=version;native_save::header(c,*g_ui,g_campaign);
 native_save::HostState host;c.io(host);c.world();c.presentation(*g_ui,g_campaign);auto checksum=native_save::hash(bytes);c.io(checksum);return bytes;
}
static void mini_malformed101(const std::string& path){
 mini_load101(path);g_campaign->eud95_initialize();auto& e=g_ui->st.eud95;
 const auto good=world_bytes89();const auto baseline=e.minimap_words101;
 auto reject=[&](const char* why){
  mini_reject101([&]{g_ui->eud101_validate_minimap101();},why);
  native_save::HostState host;mini_reject101([&]{native_save::save(*g_ui,g_campaign,host);},"Malformed palette was serialized by public save path");
  auto bad=mini_unchecked_save101();e.minimap_words101=baseline;
  mini_reject101([&]{native_save::restore(*g_ui,g_campaign,bad);},why);compare_world89(good,"Rejected palette snapshot changed live world");
 };
 e.minimap_words101[0x581d70]=17;reject("Unknown saved palette address accepted");
 e.minimap_words101[0x581dd5]=17;reject("Unaligned saved palette address accepted");
 e.minimap_words101[0x581d74]=g_ui->eud101_minimap_original_word101(0x581d74);reject("Persistent preceding palette byte accepted");
 e.minimap_words101[0x581de0]=g_ui->eud101_minimap_original_word101(0x581de0)^0x10000;reject("Persistent trailing padding byte accepted");
 e.minimap_words101[0x581dd8]=g_ui->eud101_minimap_original_word101(0x581dd8);reject("Redundant palette overlay accepted");
 for(unsigned i=0;i<29;i++)e.minimap_words101[0x581d74+4*i]=i;
 mini_reject101([&]{g_ui->eud101_validate_minimap101();},"Unbounded palette table accepted");
 mini_reject101([&]{mini_unchecked_save101();},"Unbounded palette table bypassed serializer limit");e.minimap_words101=baseline;
 // Forge duplicate and oversized collections while retaining a valid outer
 // checksum; failures must occur before the live world is committed.
 e.minimap_words101[0x581dd8]=0x73625140u;e.minimap_words101[0x581ddc]=0x78675645u;
 auto two=mini_unchecked_save101();e.minimap_words101=baseline;
 auto bytes64=[](uint64_t value){std::array<uint8_t,8> out{};for(unsigned i=0;i<8;i++)out[i]=uint8_t(value>>(8*i));return out;};
 std::vector<uint8_t> pattern;for(uint64_t value:{2ull,0x581dd8ull,0x73625140ull,0x581ddcull,0x78675645ull}){auto b=bytes64(value);pattern.insert(pattern.end(),b.begin(),b.end());}
 auto found=std::search(two.begin(),two.end(),pattern.begin(),pattern.end());mini_need101(found!=two.end(),"Cannot locate serialized minimap collection");
 const size_t offset=found-two.begin();mini_need101(std::search(found+1,two.end(),pattern.begin(),pattern.end())==two.end(),"Serialized minimap collection locator is ambiguous");
 for(bool duplicate:{true,false}){
  auto bad=two;auto replacement=bytes64(duplicate?0x581dd8ull:29ull);std::copy(replacement.begin(),replacement.end(),bad.begin()+offset+(duplicate?24:0));
  const auto checksum=bytes64(native_save::hash_bytes(bad.data(),bad.size()-8));std::copy(checksum.begin(),checksum.end(),bad.end()-8);
  mini_reject101([&]{native_save::restore(*g_ui,g_campaign,bad);},"Malformed palette collection accepted");compare_world89(good,"Malformed palette collection changed live world");
 }
 e.minimap_words101[0x581dd8]=0x73625140u;e.initialized=false;
 mini_reject101([&]{g_ui->eud101_validate_minimap101();},"Uninitialized runtime accepted palette state");e.initialized=true;
 auto old=mini_unchecked_save101(13);native_save::restore(*g_ui,g_campaign,old);
 mini_need101(g_ui->st.eud95.minimap_words101.empty(),"Schema13 retained unsupported new palette state");
 std::cout<<"PASS malformed key/alignment/adjacent bytes/redundant/excess/uninitialized state, public save and atomic restore rejection, schema13 clearing\n";
}
static void mini_cycle_state101(){
 const unsigned passes=g_campaign->deaths[0][100];mini_need101(passes>0,"Palette cycle never ran");
 for(unsigned p=0;p<12;p++)mini_need101(mini_byte101(p)==uint8_t(64+p+passes),"Authored palette byte Add or restoring bit reader changed value");
 mini_need101(g_campaign->deaths[0][105]==0,"Destructive boundary reader failed to restore its accumulator");
 for(unsigned owner=0;owner<12;owner++){auto ramp=g_ui->unit_player_colors101(owner,g_ui->st.players[owner].color);for(unsigned shade=0;shade<8;shade++)mini_need101(ramp[shade]==uint8_t(32+8*owner+shade+passes),"Authored unit palette cycle lost a ramp byte");}
 g_ui->eud101_validate_minimap101();
}
static void mini_cycle101(const std::string& path){
 mini_load101(path);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,savedWorld;
 for(int frame=0;frame<120;frame++){mini_step101();hashes.push_back(sync89());if(frame==19){mini_cycle_state101();saved=net_save();savedWorld=world_bytes89();}}
 mini_cycle_state101();const auto final=world_bytes89(),replay=native_replay::save();
 net_restore(saved);compare_world89(savedWorld,"Palette save restore changed full state");
 for(int frame=20;frame<120;frame++)mini_step101();compare_world89(final,"Palette saved continuation diverged");
 native_replay::open(replay.data(),replay.size());for(int frame=0;frame<120;frame++){mini_step101();mini_need101(sync89()==hashes[frame],"Palette exact replay diverged");}
 mini_cycle_state101();compare_world89(final,"Palette replay final world differs");
 std::cout<<"PASS authored108-byte cycles, complete prefix/suffix DWORD bit readers, saved continuation and120-frame exact replay\n";
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);mini_need101(argc==3,"Usage native-eud-minimap101 CORE_DIR FIXTURE_DIR");core89(argv[1]);const std::string dir=argv[2];
 mini_memory_pixels101(dir+"/eud101-minimap-inert.scx");mini_unit_pixels101(dir+"/eud101-minimap-inert.scx");mini_prefix101(dir+"/eud101-minimap-inert.scx");mini_malformed101(dir+"/eud101-minimap-inert.scx");mini_cycle101(dir+"/eud101-minimap-cycle.scx");
 for(const char* kind:{"bad-prefix","bad-suffix"}){mini_load101(dir+"/eud101-minimap-"+kind+".scx");mini_reject101([&]{for(int i=0;i<4;i++)mini_step101();},"Player pass/Wait accepted persistent adjacent-byte edit");}
 close_game();std::cout<<"RESULT {\"checks\":"<<miniChecks101<<",\"owners\":12,\"rawValues\":256,\"indexedPixels\":3072,\"rgbaValues\":256,\"maskedBits\":864,\"unitRampByteValues\":24576,\"unitPixelAssertions\":196608,\"spriteBlendPaths\":true,\"overrideColor\":true,\"prefixCanonicalization\":true,\"ownAndResourceRules\":true,\"boundaryBitReaders\":true,\"saveContinuation\":true,\"replayFrames\":120,\"malformedState\":true}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
