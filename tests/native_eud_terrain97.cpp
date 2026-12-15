// Real imported terrain bytes, native pixels/height queries, bounded overlays.
#define main terrain97_retained_main
#include "native_ums_integration89.cpp"
#undef main
#include <functional>
static unsigned checks97=0;
static void check97(bool value,const char* why){++checks97;need89(value,why);}
static void reject97(const std::function<void()>& action,const char* why){
 bool rejected=false;try{action();}catch(const std::exception&){rejected=true;}check97(rejected,why);
}
static void load97(const std::string& path){
 close_game();open_archive(3,path);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,0,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,false,nullptr,false,false,true);
 check97(g_campaign&&g_ui->game_st.eud_enabled95,"EUD fixture failed to launch");
 g_campaign->eud95_initialize();g_ui->st.trigger_timer=1000000;g_ui->fog_player=-1;
}
static std::vector<uint8_t> tile97(size_t tile){
 g_ui->apply_terrain_images97();std::vector<uint8_t> out(32*32);
 bwgame::draw_tile(g_ui->tileset_img,tile,out.data(),32,0,0,32,32);return out;
}
static std::vector<uint8_t> terrain97(){
 std::vector<uint8_t> out(g_ui->screen_width*g_ui->screen_height);
 g_ui->draw_tiles(out.data(),g_ui->screen_width);return out;
}
static std::vector<uint8_t> minimap97(){
 std::vector<uint8_t> out(128*128);g_ui->draw_minimap_pixels(out.data(),128,{{0,0},{128,128}},false);return out;
}
int main(int argc,char** argv){try{
 check97(argc==3,"Usage native-eud-terrain97 CORE_DIR FIXTURE_DIR");core89(argv[1]);
 std::string map=std::string(argv[2])+"/eud95-arithmetic.scx";load97(map);auto& c=*g_campaign;
 const auto& raw=c.eud96_terrain_assets96();
 const a_vector<uint8_t>* files[]={&c.global_st.tileset_cv5.at(c.game_st.tileset_index),&raw[0],&raw[1]};
 std::array<a_vector<uint8_t>,3> originalFiles{{*files[0],*files[1],*files[2]}};
 const uint32_t pointers[]={0x6d5ec8u,0x628458u,0x628444u},bases[]={0x72000000u,0x72100000u,0x72400000u};
 uint64_t words=0;
 for(unsigned kind=0;kind<3;++kind){
  const auto& bytes=*files[kind];check97(!bytes.empty()&&bytes.size()%4==0,"Invalid original terrain fixture");
  check97(c.eud95_read(pointers[kind])==bases[kind],"Terrain pointer differs");
  for(size_t i=0;i<bytes.size();i+=4){check97(c.eud95_read(bases[kind]+uint32_t(i))==c.eud95_le(bytes.data()+i),"Original terrain byte mismatch");++words;}
  reject97([&]{c.eud95_read(bases[kind]+uint32_t(bytes.size()));},"Terrain read crossed asset boundary");
  reject97([&]{c.eud95_write(bases[kind]+uint32_t(bytes.size()),1);},"Terrain write crossed asset boundary");
  const uint32_t pointer=c.eud95_read(pointers[kind]);c.eud95_write(pointers[kind],pointer-1);
  check97(c.eud95_read(pointers[kind])==pointer-1,"Pointer subtraction shadow lost");c.eud95_write(pointers[kind],pointer);
 }
 check97(c.eud95_read_shadow.empty(),"Restored terrain pointer shadow remains");
 constexpr size_t tx=20,ty=20;size_t tileIndex=ty*c.game_st.map_tile_width+tx;
 const size_t mega=c.st.tiles_mega_tile_index.at(tileIndex);
 c.screen_pos={int(tx*32),int(ty*32)};
 auto originalTile=tile97(mega),originalTerrain=terrain97(),originalMinimap=minimap97();
 auto originalSave=save_game();auto originalWorld=world89();auto originalHash=sync89();
 const uint32_t vxAddress=bases[1]+uint32_t(mega*32),vxOriginal=c.eud95_read(vxAddress);
 // Give minitile0 an asymmetric, known 8x8 palette-index pattern and map it
 // through a horizontally flipped VX4 reference. Check the native renderer.
 for(unsigned i=0;i<64;i+=4){uint32_t value=0;for(unsigned j=0;j<4;++j)value|=uint32_t(1+i+j)<<(8*j);c.eud95_write(bases[2]+i,value);}
 c.eud95_write(vxAddress,1,65535);c.eud97_finish_terrain97();
 auto editedTile=tile97(mega);
 for(unsigned y=0;y<8;++y)for(unsigned x=0;x<8;++x)check97(editedTile[y*32+x]==1+y*8+7-x,"VR4 pixels or VX4 horizontal inversion ignored");
 auto editedTerrain=terrain97(),editedMinimap=minimap97();
 check97(editedTerrain!=originalTerrain&&editedMinimap!=originalMinimap,"Native world/minimap ignored terrain overlay");
 for(unsigned y=0;y<8;++y)for(unsigned x=0;x<8;++x)check97(editedTerrain[y*c.screen_width+x]==editedTile[y*32+x],"World terrain renderer differs from edited native tile");
 // Retail minimap0x4A3D40 samples VR4 byte55 regardless of the VX4 flip bit.
 const size_t minimapX=tx*128/c.game_st.map_tile_width,minimapY=ty*128/c.game_st.map_tile_height;
 check97(editedMinimap[minimapY*128+minimapX]==56,"Minimap did not consume authored palette byte55");
 check97(world89()!=originalWorld&&sync89()!=originalHash,"Terrain overlay omitted from canonical state/hash");
 const auto beforeRender=world89(),beforeRenderHash=sync89();terrain97();minimap97();tile97(mega);
 check97(world89()==beforeRender&&sync89()==beforeRenderHash,"Terrain rendering modified simulation state");
 auto editedSave=save_game();auto editedWorld=world89();
 restore_game(originalSave);check97(c.st.eud95.terrain_words97.empty()&&tile97(mega)==originalTile,"Save rewind retained future terrain pixels");
 restore_game(editedSave);check97(world89()==editedWorld&&tile97(mega)==editedTile,"Saved terrain overlay was lost or rendered stale");
 // CV5 is queried live for ground height, while the existing movement graph
 // and cached walkability remain separate retail data; do not invent a rebuild.
 const auto id=c.resolve_terrain_tile(c.game_st.gfx_tiles.at(tileIndex));const xy point(int(tx*32+4),int(ty*32+4));
 int oldHeight=c.get_ground_height_at(point);size_t different=c.game_st.vf4.size();
 for(size_t i=0;i<std::min(raw[0].size()/32,c.game_st.vf4.size());++i){unsigned flags=c.game_st.vf4[i].flags[0];int height=flags&vf4_entry::flag_high?2:flags&vf4_entry::flag_middle?1:0;if(height!=oldHeight){different=i;break;}}
 check97(different<c.game_st.vf4.size(),"Fixture has no contrasting terrain height");
 const uint32_t cvAddress=bases[0]+uint32_t(id.group_index()*52+20+id.subtile_index()*2);
 const auto cachedMega=c.st.tiles_mega_tile_index[tileIndex],cachedFlags=c.st.tiles[tileIndex].flags;const bool walkable=c.is_walkable(point);
 const auto stableWorldPixels=terrain97();const auto originalDecodedCv=c.game_st.cv5.at(id.group_index()).mega_tile_index;
 c.eud95_write_bytes(cvAddress,uint32_t(different),2);c.eud97_finish_terrain97();
 unsigned flags=c.game_st.vf4[different].flags[0];int expectedHeight=flags&vf4_entry::flag_high?2:flags&vf4_entry::flag_middle?1:0;
 check97(c.get_ground_height_at(point)==expectedHeight,"Native ground height ignored live CV5 reference");
 check97(c.st.tiles_mega_tile_index[tileIndex]==cachedMega&&c.st.tiles[tileIndex].flags==cachedFlags&&c.is_walkable(point)==walkable,"CV5 edit invented cached walkability changes");
 check97(terrain97()==stableWorldPixels,"CV5 edit bypassed the separate background megatile cache");
 check97(c.game_st.cv5.at(id.group_index()).mega_tile_index==originalDecodedCv,"CV5 overlay mutated immutable decoded baseline");
 // Creep's displayed tile also reads CV5 live in this engine. Show an explicit
 // substitution without changing the ordinary cached map tile underneath it.
 const unsigned variant=c.creep_random_tile_indices.at(tileIndex);const uint32_t creepAddress=bases[0]+52+20+variant*2;
 c.eud95_write_bytes(creepAddress,uint32_t(mega),2);c.eud97_finish_terrain97();c.st.tiles[tileIndex].flags|=tile_t::flag_has_creep;
 check97(c.terrain_cv5_megatile97(1,variant)==mega,"Live creep CV5 substitution lost");
 check97(minimap97()[minimapY*128+minimapX]==56,"Creep minimap ignored live CV5/VX4/VR4 chain");
 c.st.tiles[tileIndex].flags=cachedFlags;
 // Validate completed reference updates, allow subtract/restore intermediate
 // values, reject non-runtime CV5 editor bytes and neighboring memory.
 const uint32_t cvWord=cvAddress&~3u,cvBefore=c.eud95_read(cvWord);
 c.eud95_write_bytes(cvAddress,65535,2);reject97([&]{c.eud97_finish_terrain97();},"Out-of-range CV5 megatile admitted");
 c.eud95_write(cvWord,cvBefore);c.eud97_finish_terrain97();
 if(raw[1].size()/64<32768){uint32_t before=c.eud95_read(vxAddress);c.eud95_write(vxAddress,uint32_t(raw[1].size()/64*2),65535);reject97([&]{c.eud97_finish_terrain97();},"Out-of-range VX4 minitile admitted");c.eud95_write(vxAddress,before);c.eud97_finish_terrain97();}
 uint32_t metadata=c.eud95_read(bases[0]);c.eud95_write(bases[0],metadata^1u);reject97([&]{c.eud97_finish_terrain97();},"CV5 editor group identifier write admitted");c.eud95_write(bases[0],metadata);c.eud97_finish_terrain97();
 auto good=c.st.eud95.terrain_words97;c.st.eud95.terrain_words97[bases[0]+4]=c.eud95_le(files[0]->data()+4);reject97([&]{c.eud97_validate_terrain97();},"Saved metadata-only overlay address admitted");c.st.eud95.terrain_words97=good;
 c.st.eud95.terrain_words97[bases[2]+1]=0;reject97([&]{c.eud97_validate_terrain97();},"Unaligned saved terrain overlay admitted");c.st.eud95.terrain_words97=good;
 for(unsigned kind=0;kind<3;++kind)check97(*files[kind]==originalFiles[kind],"Terrain writes modified original imported bytes");
 check97(c.all_tileset_img.at(c.game_st.tileset_index).vx4.at(mega).images[0]==uint16_t(vxOriginal),"Terrain write leaked to shared decoded image baseline");
 load97(map);check97(g_campaign->st.eud95.terrain_words97.empty()&&tile97(mega)==originalTile,"Terrain changes leaked into a new game");
 close_game();std::cout<<"RESULT {\"checks\":"<<checks97<<",\"importedTerrainWords\":"<<words<<",\"nativePixels\":true,\"minimap\":true,\"liveHeight\":true,\"cachedPathingPreserved\":true,\"saveRewind\":true,\"boundedWrites\":true}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
