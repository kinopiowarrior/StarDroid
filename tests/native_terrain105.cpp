// Retained terrain99 scenarios, freshly built for105 with movement through live edited VF4.
// Kept standalone because the retained suite also owns its integration-main alias.
#define main terrain97_retained_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==105,"Terrain recheck requires ENGINE105");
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

static void terrain_stores99(const std::string& map) {
 load97(map);auto& c=*g_campaign;const auto& raw=c.eud99_vf4_asset99();
 const auto originalVf=raw;const auto decodedVf=c.game_st.vf4;
 check97(c.eud95_read(0x5993d0u)==0x72200000u,"VF4 pointer incorrect");
 check97(c.eud95_read(0x628494u)==0x72300000u&&c.eud95_read(0x6d1260u)==0x72320000u,"Tile pointers incorrect");
 for(size_t at=0;at<raw.size();at+=4)check97(c.eud95_read(0x72200000u+uint32_t(at))==c.eud95_le(raw.data()+at),"VF4 source bytes differ");
 for(size_t n=0;n<c.st.tiles.size();++n) {
  const auto t=c.st.tiles[n];const uint32_t expected=uint32_t(t.visible)|(uint32_t(t.explored)<<8)|(uint32_t(t.flags)<<16);
  check97(c.eud95_read(0x72320000u+uint32_t(n*4))==expected,"Packed tile-state bytes differ");
 }
 for(size_t n=0;n+1<c.st.tiles_mega_tile_index.size();n+=2)
  check97(c.eud95_read(0x72300000u+uint32_t(n*2))==(uint32_t(c.st.tiles_mega_tile_index[n])|(uint32_t(c.st.tiles_mega_tile_index[n+1])<<16)),"Cached megatile bytes differ");
 for(uint32_t at:{0x72200000u+uint32_t(raw.size()),0x72300000u+uint32_t(c.st.tiles_mega_tile_index.size()*2),0x72320000u+uint32_t(c.st.tiles.size()*4)}) {
  reject97([&]{c.eud95_read(at);},"Terrain allocation overread accepted");reject97([&]{c.eud95_write(at,0);},"Terrain allocation overflow accepted");
 }
 for(uint32_t pointer:{0x5993d0u,0x628494u,0x6d1260u}) {
  const auto before=c.eud95_read(pointer);c.eud95_write(pointer,before-1);check97(c.eud95_read(pointer)==before-1,"Pointer reader shadow lost");
  c.eud95_write(pointer,before);check97(c.eud95_read_shadow.empty(),"Restored terrain pointer shadow remains");
 }
 const size_t tile=20*c.game_st.map_tile_width+20;const xy pos(20*32+16,20*32+16);
 const auto id=c.resolve_terrain_tile(c.game_st.gfx_tiles[tile]);const auto mega=c.terrain_cv5_megatile97(id.group_index(),id.subtile_index());
 const uint32_t vfAddress=0x72200000u+uint32_t(mega*32+10*2),tileAddress=0x72320000u+uint32_t(tile*4),cacheAddress=0x72300000u+uint32_t(tile*2);
 auto initial=save_game();const auto regionIndex=c.game_st.regions.tile_region_index;
 const auto regionCount=c.game_st.regions.regions.size();const auto splitCount=c.game_st.regions.split_regions.size();
 const auto* region=c.get_region_at(pos);const auto currentFlags=c.st.tiles[tile].flags;
 const auto* type=c.get_unit_type(UnitTypes::Terran_Marine);
 c.screen_pos={20*32,20*32};const auto pixelsBefore=terrain97(),minimapBefore=minimap97();
 const auto hashBefore=sync89();c.eud95_write(tileAddress,0xa5,0xff);check97(c.st.tiles[tile].visible==0xa5&&sync89()!=hashBefore,"Tile visibility bytes ignored or omitted from hash");
 c.eud95_write(tileAddress,0x5a00,0xff00);check97(c.st.tiles[tile].explored==0x5a,"Tile exploration byte ignored");
 c.eud95_write(tileAddress,uint32_t(tile_t::flag_partially_walkable)<<16,0xffff0000u);
 c.eud95_write_bytes(vfAddress,4,2);c.eud97_finish_terrain97();
 check97(c.get_ground_height_at(pos)==2&&!c.is_walkable(pos),"VF4 height/walkability ignores live source");
 check97(!c.unit_type_can_fit_at(type,pos),"Native placement accepted explicitly unwalkable VF4 cell");
 c.eud95_write_bytes(vfAddress,3,2);c.eud97_finish_terrain97();
 check97(c.get_ground_height_at(pos)==1&&c.is_walkable(pos)&&c.unit_type_can_fit_at(type,pos),"Live VF4 cell did not become placeable");
 check97(c.st.tiles[tile].flags==tile_t::flag_partially_walkable,"VF4 edit rewrote independent cached tile flags");
 check97(c.game_st.regions.tile_region_index==regionIndex&&c.game_st.regions.regions.size()==regionCount&&c.game_st.regions.split_regions.size()==splitCount&&c.get_region_at(pos)==region,"Terrain edit rebuilt or invalidated independent regions");
 check97(raw==originalVf&&c.game_st.vf4[mega].flags==decodedVf[mega].flags,"VF4 overlay mutated immutable imported/decoded baseline");
 check97(terrain97()==pixelsBefore&&minimap97()==minimapBefore,"VF4 flags unexpectedly changed graphic pixels");
 const auto oldCache=c.eud95_read(cacheAddress&~3u);const auto beforeCacheHash=sync89();
 // A marked cached megatile uses the low15 bits in both retail walkability
 // and rendering. Its high bit remains readable and survives snapshots.
 c.eud95_write_bytes(cacheAddress,uint32_t(mega)|0x8000u,2);c.eud97_finish_terrain97();
 check97(sync89()!=beforeCacheHash&&c.is_walkable(pos),"Cached megatile marker ignored by hash or not masked by walkability");
 check97(terrain97()==pixelsBefore&&minimap97()==minimapBefore,"Cached high bit became an out-of-range renderer index");
 const size_t replacement=mega?0:1;auto replacementPixels=tile97(replacement);
 c.eud95_write_bytes(cacheAddress,uint32_t(replacement),2);c.eud97_finish_terrain97();
 const auto substituted=terrain97();for(size_t y=0;y<32;++y)for(size_t x=0;x<32;++x)
  check97(substituted[y*c.screen_width+x]==replacementPixels[y*32+x],"Cached megatile edit not consumed by native world renderer");
 check97(c.game_st.gfx_tiles[tile].raw_value==id.raw_value&&c.get_ground_height_at(pos)==1,"Cache edit overwrote independent logical terrain/height");
 // Complete raw state and live arrays survive save rewind, including changes
 // to fields the original unit-only synchronization checksum did not cover.
 auto edited=save_game();const auto editedWorld=world_bytes89();const auto editedHash=sync89();
 restore_game(initial);check97(c.st.eud95.terrain_words97.empty()&&c.st.tiles[tile].flags==currentFlags,"Terrain rewind retained changed attributes");
 restore_game(edited);compare_world89(editedWorld,"Terrain99 snapshot roundtrip changed exact canonical world");check97(sync89()==editedHash&&terrain97()==substituted,"Terrain99 snapshot lost live cache/hash");
 c.eud95_write_bytes(cacheAddress,0xffff,2);reject97([&]{c.eud97_finish_terrain97();},"Invalid cached megatile survived pass boundary");
 reject97([&]{c.is_walkable(pos);},"Invalid cached megatile reached an unchecked VF4 read");
 reject97([&]{terrain97();},"Invalid cached megatile reached an unchecked renderer read");
 c.eud95_write_bytes(cacheAddress,uint32_t(replacement),2);c.eud97_finish_terrain97();
 auto good=save_game();const auto goodWorld=world_bytes89();const auto goodHash=sync89();
 c.st.tiles_mega_tile_index[tile]=0xffff;auto bad=save_game();restore_game(good);
 reject97([&]{restore_game(bad);},"Invalid saved cache reference admitted");compare_world89(goodWorld,"Rejected terrain save changed live world");check97(sync89()==goodHash,"Rejected terrain save changed sync hash");
 c.st.eud95.terrain_words97[0x72200000u+uint32_t(raw.size())]=0;
 reject97([&]{c.eud97_validate_terrain97();},"Saved VF4 address beyond imported asset admitted");c.st.eud95.terrain_words97.erase(0x72200000u+uint32_t(raw.size()));
 const auto beforeZero=c.eud95_read(tileAddress);c.eud95_write(tileAddress,0x12345678,0);check97(c.eud95_read(tileAddress)==beforeZero,"Zero mask changed tile state");
 restore_game(initial);auto* marine=find89(UnitTypes::Terran_Marine,0);check97(marine&&marine->sprite,"Missing movement test marine");
 const xy start=marine->sprite->position;
 const size_t motionTile=size_t(start.y/32)*c.game_st.map_tile_width+start.x/32;
 const auto motionId=c.resolve_terrain_tile(c.game_st.gfx_tiles[motionTile]);
 const size_t motionMega=c.terrain_cv5_megatile97(motionId.group_index(),motionId.subtile_index());
 for(unsigned cell=0;cell<16;++cell){const uint32_t at=0x72200000u+uint32_t(motionMega*32+cell*2);const uint32_t flags=c.eud95_read_bytes(at,2);c.eud95_write_bytes(at,(flags&~6u)|3u,2);}
 c.eud97_finish_terrain97();check97(c.get_ground_height_at(start)==1&&c.is_walkable(start),"Movement route does not consume edited VF4 height/walkability");
 check97(c.game_st.regions.tile_region_index==regionIndex&&c.game_st.regions.regions.size()==regionCount&&c.game_st.regions.split_regions.size()==splitCount,"Live route edit rebuilt cached regions");
 uint32_t unit=g_ui->get_unit_id(marine).raw_value;
 g_ui->cmds.select(&unit,1);g_ui->cmds.order(Orders::Move,start+xy(192,0),0,false);
 for(unsigned frame=0;frame<120;++frame)native_step();check97(marine->sprite->position.x>start.x+100,"Actual movement failed through live terrain edits with preserved path regions");
 std::cout<<"PASS terrain99 original VF4, live tile flags/cache, native placement, rendering, bounded writes, graph independence, save and movement\n";
}
static void terrain_odd99(const std::string& map) {
 load97(map);auto& c=*g_campaign;check97(c.st.tiles_mega_tile_index.size()==33*33,"Odd-area fixture dimensions lost");
 const uint32_t last=0x72300000u+uint32_t((33*33-1)*2);const auto original=c.st.tiles_mega_tile_index.back();
 check97(c.eud95_read_bytes(last,2)==original&&c.eud95_read_bytes(last+1,1)==uint8_t(original>>8),"Odd-area finalWORD/byte inaccessible");
 reject97([&]{c.eud95_read(last);},"FullDWORD invented odd-area padding");
 c.eud95_write_bytes(last,uint32_t(original)|0x8000u,2);c.eud97_finish_terrain97();
 check97(c.eud95_read_bytes(last,2)==(uint32_t(original)|0x8000u),"Odd-area finalWORD write lost");
 auto marked=save_game();c.eud95_write(last,original,65535u);c.eud97_finish_terrain97();
 check97(c.st.tiles_mega_tile_index.back()==original,"Bounded masked tail write failed");
 restore_game(marked);check97(c.st.tiles_mega_tile_index.back()==(uint32_t(original)|0x8000u),"Odd-area saved tail lost");
 const auto before=c.st.tiles_mega_tile_index.back();
 reject97([&]{c.eud95_read_bytes(last,3);},"Odd-area byte read crossed allocation");
 reject97([&]{c.eud95_write_bytes(last,0,3);},"Odd-area byte write crossed allocation");
 check97(c.st.tiles_mega_tile_index.back()==before,"Rejected tail byte write partially mutated live state");
 reject97([&]{c.eud95_write(last,0);},"Unmasked tailDWORD write crossed allocation");
 check97(c.st.tiles_mega_tile_index.back()==before,"Rejected tailDWORD write mutated valid half");
 c.eud95_write_bytes(last,original,2);c.eud97_finish_terrain97();
 std::cout<<"PASS odd33x33 map tailWORD/byte access, exact masked writes, save and atomic boundary rejection\n";
}
static void terrain_tick99() {
 if(native_replay::is_active()){native_step();return;}
 if(g_ui->st.current_frame%native_network_turn_frames97==0){collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;
  batch[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);}
 net_step();
}
static void terrain_replay99(const std::string& map) {
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true);
 auto* marine=find89(UnitTypes::Terran_Marine,0);check97(marine&&marine->sprite,"Missing authored fixture marine");
 const xy origin=marine->sprite->position;uint32_t id=g_ui->get_unit_id(marine).raw_value;
 g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,origin+xy(192,0),0,false);
 std::vector<uint64_t> hashes;std::vector<uint8_t> checkpoint;
 for(int frame=0;frame<240;++frame){terrain_tick99();hashes.push_back(sync89());if(frame==79)checkpoint=net_save();}
 check97(marine->sprite->position.x>origin.x+100,"Authored terrain fixture did not exercise normal movement");
 check97(g_campaign->st.eud95.terrain_words97.count(0x72200000u)>0,"Authored VF4 trigger did not execute");
 const auto expected=world_bytes89();const auto replay=native_replay::save();net_restore(checkpoint);
 for(int frame=80;frame<240;++frame){terrain_tick99();check97(sync89()==hashes[frame],"Authored terrain save continuation diverged");}
 compare_world89(expected,"Authored terrain continuation changed world");
 for(int viewer:{-1,0,1}){native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);
  for(int frame=0;frame<240;++frame){terrain_tick99();check97(sync89()==hashes[frame],"Authored terrain replay/hash differs by viewpoint");}
  compare_world89(expected,"Authored terrain replay final world differs");
 }
 std::cout<<"PASS authored terrain writes, normal movement,160-frame save continuation and720 exact replay-viewpoint frames\n";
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
 terrain_stores99(map);terrain_odd99(std::string(argv[2])+"/eud99-terrain-odd.scx");terrain_replay99(std::string(argv[2])+"/eud99-terrain-runtime.scx");
 close_game();std::cout<<"RESULT {\"engineVersion\":105,\"savedFrames\":160,\"nativeMovement\":true,\"rawWritesPreservePathGraph\":true,\"checks\":"<<checks97<<",\"importedTerrainWords\":"<<words<<",\"nativePixels\":true,\"minimap\":true,\"liveHeight\":true,\"cachedPathingPreserved\":true,\"saveRewind\":true,\"boundedWrites\":true,\"vf4\":true,\"tileState\":true,\"cachedMegatiles\":true,\"replayFrames\":720}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
