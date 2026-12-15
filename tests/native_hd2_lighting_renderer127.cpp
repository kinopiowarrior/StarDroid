#define main retained_lighting_renderer126_main
#include "native_hd2_renderer126.cpp"
#undef main
#include <chrono>
static double timing(int frames){auto start=std::chrono::steady_clock::now();for(int i=0;i<frames;++i)frame();return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/frames;}
int main(int argc,char**argv){try{
 require(argc==7,"Usage: lightingrenderer127 STARDAT BROODAT PATCH MAP PACK CAPTURES");
 for(int i=0;i<3;++i)open_archive(i,argv[i+1]);open_archive(3,argv[4]);openbw_init(W,H,1,0);
 g_ui->competitive=false;g_ui->fog_player=-1;g_ui->st.players[1].controller=player_t::controller_computer_game;
 g_ui->st.alliances[0][1]=g_ui->st.alliances[1][0]=1;
 const xy at{1032,761};center(at);load(argv[5],999);
 const UnitTypes types[]={UnitTypes::Terran_Marine,UnitTypes::Terran_Siege_Tank_Tank_Mode,UnitTypes::Protoss_Dragoon,UnitTypes::Protoss_Archon,
  UnitTypes::Zerg_Hydralisk,UnitTypes::Protoss_Carrier,UnitTypes::Terran_Battlecruiser,UnitTypes::Zerg_Ultralisk,
  UnitTypes::Terran_Goliath,UnitTypes::Protoss_Zealot,UnitTypes::Zerg_Overlord,UnitTypes::Zerg_Mutalisk};
 for(int row=0;row<4;++row)for(int col=0;col<6;++col)spawn(types[(row*6+col)%12],at+xy((col-3)*66,(row-2)*72));
 const auto before=world();namespace hd=stardroid::remastered::live;const auto pack=std::atomic_load(&hd::active_pack);
 g_ui->hd2_lighting.enabled=false;auto baked=frame();ppm(fs::path(argv[6])/"lighting-off.ppm",baked,W*2,H*2);const auto off24=timing(12);
 g_ui->hd2_lighting.enabled=true;auto lit=frame();ppm(fs::path(argv[6])/"lighting-on.ppm",lit,W*2,H*2);const auto warm=pack->loads;const auto on24=timing(12);
 require(diff(baked,lit)>1000,"Material lighting did not affect visible units");require(world()==before,"Lighting changed simulation");require(pack->loads==warm,"Lit frames thrash sprite cache");
 // Add an actual animated Scourge explosion near a lit ground unit. Frame0
 // has a .lit emitter. Use a regular image stack to exercise real visibility.
 auto* emitter=spawn(UnitTypes::Zerg_Scourge,at+xy(30,30));auto* image=emitter->sprite->main_image;
 image->image_type=g_ui->get_image_type(ImageTypes(4));image->grp=g_ui->global_st.image_grp[4];image->frame_index=0;image->modifier=0;image->flags=0;
 auto glowing=frame();ppm(fs::path(argv[6])/"lighting-explosion.ppm",glowing,W*2,H*2);require(g_ui->hd2_lighting.count()>0,"Visible explosion emits no light");
 const auto light_count=g_ui->hd2_lighting.count();const auto emitter_world=world();
 // Lighting gathers emitter geometry before sprite drawing. Exercise a cold
 // mapping here: no earlier get() is allowed to conceal a stale Anim pointer.
 hd::trim_memory133();g_ui->release_hd2_memory133();
 require(!pack->memory_stats133().mapped_count&&!pack->memory_stats133().decoded_bytes,"Pressure trim retained emitter resources");
 require(frame()==glowing&&g_ui->hd2_lighting.count()==light_count,"Cold pressure reload changed visible emitter lighting");
 require(world()==emitter_world,"Pressure reload changed simulation");
 require(set_hd2_sprites(argv[5],false)==999,"Emitter Classic switch failed");frame();
 require(!pack->memory_stats133().mapped_count,"Classic frame reopened retained emitter mappings");
 require(set_hd2_sprites(argv[5],true)==999,"Emitter HD switch failed");
 require(frame()==glowing&&g_ui->hd2_lighting.count()==light_count,"Classic-to-HD cold emitter geometry changed lighting");
 require(world()==emitter_world,"Emitter graphics switch changed simulation");
 image->flags|=image_t::flag_hidden;frame();require(g_ui->hd2_lighting.count()<light_count,"Hidden image emits light");
 image->flags&=~image_t::flag_hidden;image->modifier=3;frame();require(g_ui->hd2_lighting.count()<light_count,"Cloaked image emits light");
 image->modifier=0;image->iscript_state.raw_mode98=true;frame();require(g_ui->hd2_lighting.count()<light_count,"Raw EUD image emits light");image->iscript_state.raw_mode98=false;
 g_ui->fog_player=0;fog(true,true);emitter->sprite->visibility_flags=0;frame();require(g_ui->hd2_lighting.count()==0,"Fog-hidden lights leaked");
 g_ui->fog_player=-1;emitter->sprite->visibility_flags=255;
 g_ui->fog_player=0;fog(false,true);frame();require(g_ui->hd2_lighting.count()==0,"Exploration alone exposed emitter lighting");
 g_ui->fog_player=-1;
 // A busy visible battlefield deliberately overlaps many races and effects.
 for(int i=24;i<100;++i)spawn(types[i%12],at+xy((i%10-5)*43,(i/10-5)*38));
 g_ui->hd2_lighting.enabled=false;frame();const auto off100=timing(12);
 g_ui->hd2_lighting.enabled=true;frame();const auto loaded=pack->loads;const auto on100=timing(12);
 require(loaded==pack->loads,"Busy lit scene evicts its working set");require(pack->bytes<=hd::max_pack_bytes,"Material cache exceeds limit");
 const auto effects_world=world();const size_t effects_loads=pack->loads;
 hd::enhanced_effects.store(false);frame();require(g_ui->hd2_lighting.count()==0,"Disabled effects still collect lights");
 hd::enhanced_effects.store(true);frame();
 require(world()==effects_world,"Effects toggle changed simulation");
 require(std::atomic_load(&hd::active_pack)==pack && pack->loads==effects_loads,"Effects toggle rebuilt prepared sprite cache");
 ppm(fs::path(argv[6])/"lighting-100-units.ppm",frame(),W*2,H*2);
 std::cout<<"RESULT {\"passed\":true,\"visibleMaterialPixelChanges\":"<<diff(baked,lit)<<",\"off24Milliseconds\":"<<off24<<",\"on24Milliseconds\":"<<on24<<",\"off100Milliseconds\":"<<off100<<",\"on100Milliseconds\":"<<on100<<",\"cacheBytes\":"<<pack->bytes<<",\"activeLights\":"<<g_ui->hd2_lighting.count()<<"}\n";
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
