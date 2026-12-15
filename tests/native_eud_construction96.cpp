// Actual units.dat construction-image records, native building images and saves.
#define main construction96_retained_main
#include "native_ums_integration89.cpp"
#undef main
#include <functional>
static unsigned checks96=0;
static void need96(bool x,const char* message){++checks96;need89(x,message);}
static void reject96(const std::function<void()>& f,const char* message){bool failed=false;try{f();}catch(const std::exception&){failed=true;}need96(failed,message);}
static uint32_t original96(unsigned unit){
 const auto& raw=g_ui->global_st.units_dat;size_t p=1332+unit*4;uint32_t n=0;
 for(unsigned b=0;b<4;b++)n|=uint32_t(raw.at(p+b))<<(8*b);return n;
}
int main(int argc,char** argv){try{
 need96(argc==3,"Usage: native-eud-construction96 CORE EUD_MAP");core89(argv[1]);
 open_archive(3,argv[2]);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),sides=owner_bytes89(chk,"SIDE");
 int races[8]{},controllers[8]{};for(int p=0;p<8;p++){races[p]=sides[p]<3?sides[p]:1;controllers[p]=owners[p]==6||owners[p]==2?(p==0?1:0):owners[p]==5||owners[p]==1?2:0;}
 configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true);
 need96(g_ui->game_st.eud_enabled95,"Fixture is not EUD");g_campaign->eud95_initialize();
 constexpr uint32_t base=0x6610b0;
 const auto rawBefore=g_ui->global_st.units_dat;
 for(unsigned i=0;i<228;i++)need96(g_campaign->eud95_read(base+4*i)==original96(i),"Construction record differs from original units.dat");
 for(unsigned i=0;i<96;i++){
  uint32_t expected=0;for(unsigned b=0;b<4;b++)expected|=uint32_t(rawBefore.at(12196+4*i+b))<<(8*b);
  need96(g_campaign->eud95_read(0x6626e0+4*i)==expected,"Addon position differs from original units.dat");
 }
 // The original Potatos opening trigger adds these values to 14 records.
 const unsigned units[]={120,134,137,138,139,143,144,146,156,162,169,170,171,172};
 const unsigned amounts[]={3,226,226,226,226,225,225,225,330,330,330,330,330,330};
 for(unsigned n=0;n<14;n++){
  uint32_t a=base+4*units[n],value=original96(units[n])+amounts[n];
  g_campaign->eud95_write(a,value);
  need96(uint32_t(ImageTypes(g_ui->get_unit_type(UnitTypes(units[n]))->construction_animation))==value,"Authored construction image edit not applied to native DAT");
 }
 // Signed coordinates are packed, not clamped to positive map coordinates.
 g_campaign->eud95_write(0x6626e4,0xffe0ff9c);
 need96(g_ui->get_unit_type(UnitTypes::Terran_Comsat_Station)->addon_position==xy(-100,-32),"Addon coordinates lost signed 16-bit representation");
 const auto changed=world89();const auto changedSync=sync89();auto saved=save_game();
 for(unsigned i:units)g_campaign->eud95_write(base+4*i,original96(i));
 g_campaign->eud95_write(0x6626e4,0);
 need96(world89()!=changed&&sync89()!=changedSync,"Construction edits missing from save/hash state");
 restore_game(saved);need96(world89()==changed&&sync89()==changedSync,"Construction edits changed on restore");
 need96(g_ui->get_unit_type(UnitTypes::Terran_Comsat_Station)->addon_position==xy(-100,-32),"Signed addon offsets changed on restore");
 for(unsigned n=0;n<14;n++)need96(uint32_t(ImageTypes(g_ui->get_unit_type(UnitTypes(units[n]))->construction_animation))==original96(units[n])+amounts[n],"Restored construction image ID is stale");
 // Use the ordinary building-construction renderer, including no-image fallback.
 auto* type=g_ui->get_unit_type(UnitTypes::Terran_Machine_Shop);unit_t* building=nullptr;
 for(int y=128;y<g_ui->game_st.map_tile_height*32-128&&!building;y+=96)for(int x=128;x<g_ui->game_st.map_tile_width*32-128&&!building;x+=96){
  xy p(x,y);if(!g_ui->unit_type_can_fit_at(type,p))continue;
  bool blocked=false;for(auto* u:g_ui->find_units({p-xy(48,48),p+xy(48,48)})){(void)u;blocked=true;break;}if(blocked)continue;
  building=g_ui->create_initial_unit(type,p,0);
 }
 need96(building&&building->sprite&&building->sprite->main_image,"Could not construct native test building");
 const uint32_t address=base+4*unsigned(UnitTypes::Terran_Machine_Shop);
 uint32_t nativeImage=uint32_t(ImageTypes(type->construction_animation));
 g_ui->set_construction_graphic(building,true);
 need96(uint32_t(building->sprite->main_image->image_type->id)==nativeImage,"Native construction renderer ignored authored image");
 uint32_t barracksImage=uint32_t(ImageTypes(g_ui->get_unit_type(UnitTypes::Terran_Barracks)->construction_animation));
 need96(barracksImage!=0&&barracksImage<999&&barracksImage!=nativeImage,"Alternate construction image fixture is not distinct");
 g_campaign->eud95_write(address,barracksImage);g_ui->set_construction_graphic(building,true);
 need96(uint32_t(building->sprite->main_image->image_type->id)==barracksImage,"Native construction renderer retained old DAT image");
 g_campaign->eud95_write(address,0);g_ui->set_construction_graphic(building,true);
 need96(building->sprite->main_image->image_type==building->sprite->sprite_type->image,"Zero construction ID did not use normal building image");
 g_campaign->eud95_write(address,999);g_ui->set_construction_graphic(building,true);
 need96(!type->construction_animation&&building->sprite->main_image->image_type==building->sprite->sprite_type->image,"None construction ID did not use normal building image");
 auto overlayBefore=g_ui->st.eud95.dat_overrides;
 reject96([&]{g_campaign->eud95_write(address,1000);},"Out-of-range image ID admitted");
 reject96([&]{g_campaign->eud95_write(address,0xffffffff);},"Host-pointer-looking construction ID admitted");
 need96(!type->construction_animation&&g_ui->st.eud95.dat_overrides==overlayBefore,"Rejected construction ID partially changed native state");
 g_campaign->eud95_write(address,0);g_campaign->eud95_write_bytes(address+1,1,1);
 need96(uint32_t(ImageTypes(type->construction_animation))==256,"Masked byte write did not update full native image ID");
 g_campaign->eud95_write_bytes(address,3,1);
 need96(uint32_t(ImageTypes(type->construction_animation))==259,"Masked byte write did not preserve adjacent image ID byte");
 const uint32_t addonAddress=0x6626e0+4*(unsigned(UnitTypes::Terran_Machine_Shop)-106);
 g_campaign->eud95_write(addonAddress,96|(16u<<16));
 g_ui->set_unit_owner(building,11,false);
 unit_t factory{};sprite_t factorySprite{};factory.unit_type=g_ui->get_unit_type(UnitTypes::Terran_Factory);factory.sprite=&factorySprite;
 factorySprite.position=building->sprite->position-type->placement_size/2-xy(96,16)+factory.unit_type->placement_size/2;
 need96(g_ui->find_connecting_addon(&factory)==building,"Native spatial addon attachment ignored edited offsets");
 g_campaign->eud95_write_bytes(addonAddress,64,1);
 need96(type->addon_position==xy(64,16),"Masked addon offset changed adjacent coordinate");
 need96(g_ui->find_connecting_addon(&factory)==nullptr,"Native spatial addon attachment retained stale offsets");
 g_campaign->eud95_write_bytes(addonAddress,96,1);
 need96(g_ui->find_connecting_addon(&factory)==building,"Restored addon offset did not restore native attachment");
 g_campaign->eud95_write(0x6626e0+95*4,0xffff8000);
 need96(g_ui->get_unit_type(UnitTypes(201))->addon_position==xy(-32768,-1),"Final addon entry or negative boundary failed");
 need96(g_ui->global_st.units_dat==rawBefore,"Construction edits mutated shared immutable assets");
 std::cout<<"PASS "<<checks96<<" construction EUD96 checks\n";close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
