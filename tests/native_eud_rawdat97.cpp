// Imported column layout, raw bootstrap values, native-use bounds and snapshots.
#define EUD_CAMERA95_NO_MAIN
#include "native_eud_camera95.cpp"
#undef EUD_CAMERA95_NO_MAIN
#include <functional>

static uint32_t byte97(uint32_t address){return g_campaign->eud95_read_bytes(address,1);}
static void byte97(uint32_t address,uint8_t value){g_campaign->eud95_write_bytes(address,value,1);}
static void reject97(const std::function<void()>& operation,const char* why){
 bool rejected=false;try{operation();}catch(const std::exception&){rejected=true;}require95(rejected,why);
}
static void rawdat97(const std::string& map){
 load95(map);g_campaign->eud95_initialize();
 const auto imported=g_campaign->global_st.techdata_dat;
 require95(!g_campaign->st.eud95.legacy_tech_flags97,"Fresh test97 map inherited legacy tech layout");
 require95(imported.size()==836,"Unexpected original techdata.dat length");
 auto decoded=data_loading::load_techdata_dat(imported);
 for(unsigned i=0;i<44;++i){
  unsigned expected=unsigned(imported[0x2ec+i])|(unsigned(imported[0x318+i])<<8);
  require95(unsigned(decoded.vec[i].flags)==expected,"Loader interleaved original tech flag columns");
  require95(unsigned(g_campaign->game_st.tech_types.vec[i].flags)==expected,"Native map tech flags differ from original bytes");
  require95(byte97(0x656350+i)==imported[0x2ec+i],"EUD low tech flag differs from original byte");
  require95(byte97(0x6564b4+i)==imported[0x318+i],"EUD high tech flag differs from original byte");
 }
 // Distinct bytes catch pairwise-interleaving even when stock data is zero.
 auto synthetic=imported;
 for(unsigned i=0;i<44;++i){synthetic[0x2ec+i]=uint8_t(0x80+i);synthetic[0x318+i]=uint8_t(0xe0-i);}
 auto unique=data_loading::load_techdata_dat(synthetic);
 for(unsigned i=0;i<44;++i)require95(unique.vec[i].flags==int((0x80+i)|((0xe0-i)<<8)),"Synthetic planar flag columns were interleaved");
 auto shortFile=imported;shortFile.pop_back();reject97([&]{data_loading::load_techdata_dat(shortFile);},"Truncated tech flag column admitted");
 auto longFile=imported;longFile.push_back(0);reject97([&]{data_loading::load_techdata_dat(longFile);},"Trailing techdata byte admitted");

 auto clean=net_save();auto cleanWorld=world89();auto cleanSync=sync89();
 for(unsigned column=0;column<2;++column)for(unsigned i=0;i<44;++i){
  uint32_t base=column?0x6564b4:0x656350,address=base+i,original=g_campaign->eud95_read(address&~3u);
  unsigned shift=(address&3u)*8;uint32_t other=byte97((column?0x656350:0x6564b4)+i);
  g_campaign->eud95_write(address&~3u,0xa5u<<shift,0xffu<<shift);
  require95(g_campaign->eud95_read(address&~3u)==((original&~(255u<<shift))|(0xa5u<<shift)),"Packed tech flag changed adjacent IDs");
  require95(byte97((column?0x656350:0x6564b4)+i)==other,"Tech flag edit changed the opposite column");
  g_campaign->eud95_write(address&~3u,0x30u<<shift,0xf0u<<shift);
  require95(byte97(address)==0x35,"Masked tech flag write did not preserve low nibble");
  require95(((g_campaign->game_st.tech_types.vec[i].flags>>(column*8))&255)==0x35,"Tech EUD bytes did not reach native map-local fields");
  g_campaign->eud95_write(address&~3u,original);
  require95(g_campaign->eud95_read(address&~3u)==original,"Temporary tech flag write failed to restore");
 }
 for(unsigned i=0;i<228;++i){
  uint8_t original=byte97(0x663238+i);byte97(0x663238+i,255);
  require95(byte97(0x663238+i)==255&&g_campaign->game_st.unit_types.vec[i].sight_range==255,"Encoded sight byte was normalized or rejected");
  byte97(0x663238+i,original);require95(byte97(0x663238+i)==original,"Temporary sight byte failed to restore");
 }
 // Has-shield is a raw byte, not a normalized bool. Every entry keeps all
 // bits through packed writes, native nonzero use, snapshots and reset.
 auto unitsRaw=read_asset(-1,"arr\\units.dat");constexpr size_t shieldOffset=228*(1+2+2+4+1)+96*2;
 auto shieldSynthetic=unitsRaw;
 for(unsigned i=0;i<228;++i)shieldSynthetic[shieldOffset+i]=uint8_t(2+i);
 auto shieldDecoded=data_loading::load_units_dat(shieldSynthetic);
 std::array<uint8_t,228> shieldsBefore{};
 for(unsigned i=0;i<228;++i){
  const uint32_t address=0x6647b0+i;uint32_t packed=g_campaign->eud95_read(address&~3u);unsigned shift=(address&3u)*8;
  shieldsBefore[i]=uint8_t(byte97(address));require95(shieldDecoded.vec[i].has_shield==uint8_t(2+i),"Imported nonboolean shield byte was normalized");
  require95(g_campaign->global_st.units_dat[shieldOffset+i]==unitsRaw[shieldOffset+i],"Imported immutable shield byte differs from asset");
  for(uint8_t value:{uint8_t(0),uint8_t(2),uint8_t(128),uint8_t(255)}){
   g_campaign->eud95_write(address&~3u,uint32_t(value)<<shift,255u<<shift);
   require95(g_campaign->eud95_read(address&~3u)==((packed&~(255u<<shift))|(uint32_t(value)<<shift)),"Shield byte write changed adjacent IDs");
   require95(byte97(address)==value&&g_campaign->game_st.unit_types.vec[i].has_shield==value,"Shield raw byte did not reach native map type");
   unit_t probe{};probe.unit_type=&g_campaign->game_st.unit_types.vec[i];probe.hp=fp8::integer(17);probe.shield_points=fp8::integer(9);
   require95(g_campaign->visible_hp_plus_shields(&probe)==(value?26:17),"Native shield test failed nonzero byte semantics");
  }
  g_campaign->eud95_write(address&~3u,0x30u<<shift,0xf0u<<shift);require95(byte97(address)==0x3f,"Shield nibble write lost unmasked bits");
  g_campaign->eud95_write(address&~3u,packed);require95(byte97(address)==shieldsBefore[i],"Shield temporary write failed to restore");
 }
 const uint32_t originalScript=g_campaign->eud95_read(0x66ec48),originalSight=g_campaign->eud95_read(0x663238);
 for(uint32_t value:{0u,0x80000000u,0xffffffffu,0x12345678u}){
  g_campaign->eud95_write(0x66ec48,value);
  require95(g_campaign->eud95_read(0x66ec48)==value&&uint32_t(g_campaign->game_st.image_types.vec[0].iscript_id)==value,"Raw script DWORD lost its bit pattern");
  g_campaign->eud95_write(0x66ec48,originalScript);
  require95(g_campaign->eud95_read(0x66ec48)==originalScript,"Temporary script DWORD failed to restore");
 }
 // A checkpoint may legitimately occur while bootstrap storage is encoded.
 byte97(0x656350,0xa5);byte97(0x6564b4,0x5a);byte97(0x663238,255);g_campaign->eud95_write(0x66ec48,0xffffffffu);
 for(unsigned i=0;i<228;++i)byte97(0x6647b0+i,uint8_t(2+i));
 require95(sync89()!=cleanSync,"Raw DAT writes absent from synchronization hash");
 auto encoded=net_save();auto encodedWorld=world89();auto encodedSync=sync89();
 net_restore(clean);require95(world89()==cleanWorld&&sync89()==cleanSync,"Clean snapshot retained later encoded DAT values");
 net_restore(encoded);require95(world89()==encodedWorld&&sync89()==encodedSync,"Encoded DAT snapshot changed canonical world/hash");
 require95(byte97(0x656350)==0xa5&&byte97(0x6564b4)==0x5a&&byte97(0x663238)==255&&g_campaign->eud95_read(0x66ec48)==0xffffffffu,"Encoded values did not survive save/restore");
 for(unsigned i=0;i<228;++i)require95(byte97(0x6647b0+i)==uint8_t(2+i)&&g_campaign->game_st.unit_types.vec[i].has_shield==uint8_t(2+i),"Saved raw shield byte changed during restore");
 auto beforeInvalid=world89();auto syncInvalid=sync89();
 image_t image{};g_campaign->iscript_set_script(&image,int(originalScript));auto previous=image.iscript_state.current_script;
 reject97([&]{g_campaign->iscript_set_script(&image,g_campaign->game_st.image_types.vec[0].iscript_id);},"Missing script reached native selector");
 require95(image.iscript_state.current_script==previous,"Missing script changed current animation before rejection");
 reject97([&]{g_campaign->reveal_sight_at({1024,1024},g_campaign->game_st.unit_types.vec[0].sight_range,1,true);},"Encoded sight range reached native vision");
 reject97([&]{g_campaign->reveal_sight_at({1024,1024},-1,1,true);},"Negative sight range reached native vision");
 require95(world89()==beforeInvalid&&sync89()==syncInvalid,"Failed raw DAT use changed simulation");
 g_campaign->eud95_write(0x66ec48,originalScript);g_campaign->iscript_set_script(&image,g_campaign->game_st.image_types.vec[0].iscript_id);
 require95(image.iscript_state.current_script==previous,"Restored script ID no longer selects imported script");
 g_campaign->eud95_write(0x663238,originalSight);
 auto beforeTiles=g_campaign->st.tiles;for(auto& tile:g_campaign->st.tiles)tile.visible|=1;
 g_campaign->reveal_sight_at({1024,1024},g_campaign->game_st.unit_types.vec[0].sight_range,1,true);
 require95(!(g_campaign->st.tiles[32+32*g_campaign->game_st.map_tile_width].visible&1),"Restored sight byte did not reveal native vision");
 g_campaign->st.tiles=std::move(beforeTiles);
 require95(g_campaign->global_st.techdata_dat==imported,"Map tech flag edit contaminated imported bytes");
 load95(map);g_campaign->eud95_initialize();
 require95(g_campaign->eud95_read(0x66ec48)==originalScript&&g_campaign->eud95_read(0x663238)==originalSight,"New map inherited encoded DAT values");
 for(unsigned i=0;i<44;++i)require95(byte97(0x656350+i)==imported[0x2ec+i]&&byte97(0x6564b4+i)==imported[0x318+i],"New map inherited tech flag overlays");
 for(unsigned i=0;i<228;++i)require95(byte97(0x6647b0+i)==shieldsBefore[i]&&g_campaign->global_st.units_dat[shieldOffset+i]==unitsRaw[shieldOffset+i],"New map or immutable asset retained raw shield overlays");
 std::cout<<"PASS "<<checks95<<" raw DAT97 checks\n";
}
int main(int argc,char** argv){try{
 require95(argc==3,"Usage: native-eud-rawdat97 CORE EUD_MAP");core89(argv[1]);rawdat97(argv[2]);close_game();return 0;
}catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<'\n';return 1;}}
