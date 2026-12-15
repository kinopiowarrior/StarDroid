#define main retained_hd2_renderer126_main
#include "native_hd2_renderer126.cpp"
#undef main
#include <chrono>
int main(int argc,char**argv){try{
 require(argc==7,"Usage: scene126 STARDAT BROODAT PATCH MAP IMPORT_GENERATION CAPTURES");
 for(int i=0;i<3;++i)open_archive(i,argv[i+1]);open_archive(3,argv[4]);openbw_init(W,H,1,0);
 g_ui->competitive=false;g_ui->fog_player=-1;g_ui->st.players[1].controller=player_t::controller_computer_game;
 g_ui->st.alliances[0][1]=g_ui->st.alliances[1][0]=1;
 const xy at{1032,761};center(at);load(argv[5],999);
 namespace hd=stardroid::remastered::live;const auto pack=std::atomic_load(&hd::active_pack);
 auto* base=spawn(UnitTypes::Terran_Marine,at);image_t image=*base->sprite->main_image;
 std::vector<uint8_t>canvas(W*H,80);
 size_t accepted=0;
 for(unsigned id=0;id<999;++id){
  image.image_type=g_ui->get_image_type(ImageTypes(id));image.grp=g_ui->global_st.image_grp[id];
  image.modifier=hd::bodies[id].modifier;image.modifier_data1=image.modifier==17?32:0;
  image.modifier_data2=0;image.remap_palette104=1;image.flags=0;image.offset={};
  const auto&anim=pack->animations[size_t(pack->source[id])];
  image.frame_index=0;for(size_t i=0;i<anim->frames().size();++i){const auto crop=anim->frame_bounds(i);if(crop.width&&crop.height){image.frame_index=i;break;}}
  auto art=pack->get(id,image.frame_index);require(bool(art),"Missing actual image "+std::to_string(id));
  require(g_ui->hd2_details.begin(true,canvas.data(),W,W,H),"Cannot allocate detail plane");
  bool drew=g_ui->draw_hd2_image(&image,canvas.data(),W,1,nullptr);
  if(image.modifier==11||image.modifier==15)require(!drew,"Texture-only image drawn independently");
  else {require(drew,"Image hook rejected "+std::to_string(id));++accepted;}
 }
 require(accepted==997,"Wrong image hook coverage");
 image=*base->sprite->main_image;
 for(int modifier:{2,3,4,5,6,7,8,9,12,13,14,16,17}){
  image.modifier=modifier;image.modifier_data1=modifier==17?32:0;image.modifier_data2=0;
  g_ui->hd2_details.begin(true,canvas.data(),W,W,H);
  require(g_ui->draw_hd2_image(&image,canvas.data(),W,1,nullptr),"Runtime effect rejected");
 }
 image=*base->sprite->main_image;image.frozen_y_value=g_ui->get_image_map_position(&image).y;image.flags|=image_t::flag_y_frozen;
 g_ui->hd2_details.begin(true,canvas.data(),W,W,H);require(g_ui->draw_hd2_image(&image,canvas.data(),W,1,nullptr),"Frozen shadow/body rejected");
 image.flags|=image_t::flag_hidden;require(!g_ui->draw_hd2_image(&image,canvas.data(),W,1,nullptr),"Hidden image leaked");
 image=*base->sprite->main_image;image.iscript_state.raw_mode98=true;require(!g_ui->draw_hd2_image(&image,canvas.data(),W,1,nullptr),"EUD raw image replaced");
 image.iscript_state.raw_mode98=false;g_ui->st.game->eud_enabled95=true;require(!g_ui->draw_hd2_image(&image,canvas.data(),W,1,nullptr),"EUD map image replaced");g_ui->st.game->eud_enabled95=false;
 // The actual game scene uses all races, large flyers, stacked shadows and
 // Protoss glows. Repeat rendering exercises cache reuse under overlap.
 const UnitTypes types[]={UnitTypes::Terran_Marine,UnitTypes::Terran_Firebat,UnitTypes::Terran_Medic,UnitTypes::Terran_Goliath,
  UnitTypes::Terran_Vulture,UnitTypes::Terran_Siege_Tank_Tank_Mode,UnitTypes::Terran_Wraith,UnitTypes::Terran_Battlecruiser,
  UnitTypes::Zerg_Zergling,UnitTypes::Zerg_Hydralisk,UnitTypes::Zerg_Ultralisk,UnitTypes::Zerg_Mutalisk,
  UnitTypes::Zerg_Guardian,UnitTypes::Zerg_Overlord,UnitTypes::Zerg_Queen,UnitTypes::Zerg_Defiler,
  UnitTypes::Protoss_Zealot,UnitTypes::Protoss_Dragoon,UnitTypes::Protoss_High_Templar,UnitTypes::Protoss_Dark_Templar,
  UnitTypes::Protoss_Archon,UnitTypes::Protoss_Dark_Archon,UnitTypes::Protoss_Scout,UnitTypes::Protoss_Carrier};
 std::vector<unit_t*> units;
 for(int row=0;row<4;++row)for(int col=0;col<6;++col){auto*u=spawn(types[row*6+col],at+xy((col-3)*60,(row-2)*64));units.push_back(u);}
 const auto before=world();auto first=frame();ppm(fs::path(argv[6])/"all-races-hd2.ppm",first,W*2,H*2);
 const size_t warm_loads=pack->loads;
 const auto start=std::chrono::steady_clock::now();for(int i=0;i<12;++i)frame();
 const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
 require(world()==before,"Full rendering changed simulation");
 require(pack->loads==warm_loads,"Stable crowded scene keeps evicting visible textures");
 require(pack->bytes<=hd::max_pack_bytes,"Crowded scene exceeds cache budget");
 classic();ppm(fs::path(argv[6])/"all-races-classic.ppm",frame(),W*2,H*2);
 // Capture real model variants on a full-color terrain underneath them.
 load(argv[5],999);auto*ghost=spawn(UnitTypes::Terran_Ghost,at+xy(-80,100));auto*im=ghost->sprite->main_image;
 im->modifier=3;ppm(fs::path(argv[6])/"cloak-hd2.ppm",frame(),W*2,H*2);
 im->modifier=12;im->modifier_data1=20;ppm(fs::path(argv[6])/"warp-hd2.ppm",frame(),W*2,H*2);
 im->modifier=16;im->modifier_data1=im->modifier_data2=0;ppm(fs::path(argv[6])/"hallucination-hd2.ppm",frame(),W*2,H*2);
 std::cout<<"RESULT {\"passed\":true,\"imageHooks\":"<<accepted<<",\"directImages\":868,\"aliases\":131,\"visibleUnits\":24,\"stableFrames\":12,\"warmDrawMillisecondsPerFrame\":"<<double(ms)/12<<",\"cacheBytes\":"<<pack->bytes<<",\"cachePeakBytes\":"<<pack->peak_bytes<<",\"cacheLoads\":"<<pack->loads<<"}\n";
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
