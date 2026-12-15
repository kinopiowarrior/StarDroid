// Real-engine cloak visibility and input probe; uses caller-owned game data.
#define main retained_renderer130_main
#include "native_hd2_regression130.cpp"
#undef main
static void input_at131(Pixels& pixels,xy position,bool box){
 g_ui->current_selection_clear();const xy p=position-g_ui->screen_pos;
 const xy a=box?p-xy(22,22):p,b=box?p+xy(22,22):p;
 openbw_mouse_move(a.x,a.y);openbw_mouse_button(1,1,a.x,a.y,1);draw(pixels,640,480);
 openbw_mouse_move(b.x,b.y);draw(pixels,640,480);openbw_mouse_button(0,1,b.x,b.y,1);draw(pixels,640,480);
}
static void input131(Pixels& pixels,unit_t* u,bool box){input_at131(pixels,u->sprite->position,box);}
int main(int argc,char**argv){try{
 need(argc==6,"cloak131 DATA MAP PACK OUTPUT MODE");fs::path data=argv[1],map=argv[2],pack_path=argv[3],out=argv[4];fs::create_directories(out);bool strict=std::string(argv[5])=="check";
 const char* names[]={"StarDat.mpq","BrooDat.mpq","patch_rt.mpq"};for(int i=0;i<3;++i)open_archive(i,(data/names[i]).string());open_archive(3,map.string());openbw_init(640,480,1,0);need(g_ui,"No initialized renderer");g_ui->competitive=false;g_ui->my_player=0;g_ui->fog_player=0;g_ui->st.alliances[0][1]=g_ui->st.alliances[1][0]=1;g_ui->st.shared_vision[0]|=1;g_ui->st.shared_vision[1]|=2;
 std::vector<unit_t*> originals;for(auto* u:ptr(g_ui->st.visible_units))originals.push_back(u);
 std::vector<std::pair<std::string,unit_t*>> units;const UnitTypes types[]={UnitTypes::Protoss_Dark_Templar,UnitTypes::Terran_Ghost,UnitTypes::Terran_Wraith,UnitTypes::Protoss_Observer,UnitTypes::Protoss_Zealot,UnitTypes::Protoss_Arbiter};
 const char* labels[]={"dark-templar","ghost","wraith","observer","arbiter-aura-zealot","arbiter"};
 for(int i=0;i<6;++i){auto* u=g_ui->create_completed_unit(g_ui->get_unit_type(types[i]),xy(900+(i%3)*128,680+(i/3)*128),0);need(u&&u->sprite,"Could not create cloak fixture");u->energy=250_fp8;units.push_back({labels[i],u});}
 for(auto* u:originals)g_ui->destroy_unit(u);
 g_ui->st.tech_researched[0][TechTypes::Personnel_Cloaking]=true;g_ui->st.tech_researched[0][TechTypes::Cloaking_Field]=true;
 g_ui->set_secondary_order(units[1].second,g_ui->get_order_type(Orders::Cloak));g_ui->set_secondary_order(units[2].second,g_ui->get_order_type(Orders::Cloak));
 for(int i=0;i<100;++i)native_step();
 g_ui->cloak_unit(units[1].second);g_ui->u_set_status_flag(units[1].second,unit_t::status_flag_cloaked);for(auto* im:ptr(units[1].second->sprite->images))for(int i=0;i<100&&(im->modifier==2||im->modifier==5);++i)g_ui->image_update_cloak(im);
 Pixels pixels(640*480*4);size_t checks=0;hd::enhanced_effects.store(false);
 for(bool hd_mode:{false,true}){
  if(hd_mode){need(hd::configure(pack_path.string(),true)==999,"Incomplete HD generation");g_ui->prepare_hd2_palette();}else set_hd2_sprites("",false);
  for(auto& pair:units){auto* u=pair.second;center(u->sprite->position,640,480);draw(pixels,640,480);auto* im=u->sprite->main_image;
   if(pair.first!="arbiter")need(g_ui->u_requires_detector(u),"Fixture did not fully cloak "+pair.first);
   bool point=g_ui->select_get_unit_at(u->sprite->position)==u;input131(pixels,u,false);bool click=g_ui->current_selection_is_selected(u);input131(pixels,u,true);bool box=g_ui->current_selection_is_selected(u);g_ui->current_selection_clear();draw(pixels,640,480);
   capture(out/(pair.first+(hd_mode?"-hd.ppm":"-classic.ppm")),pixels,1280,960);
   auto visible=pixels;auto sprite_flags=u->sprite->flags;u->sprite->flags|=sprite_t::flag_hidden;draw(pixels,640,480);size_t ink=0;for(int y=380;y<580;++y)for(int x=540;x<740;++x)ink+=pixels[y*1280+x]!=visible[y*1280+x];u->sprite->flags=sprite_flags;draw(pixels,640,480);need(ink>0,"Owned cloak is invisible "+pair.first);
   std::cout<<"CASE {\"unit\":\""<<pair.first<<"\",\"hd\":"<<hd_mode<<",\"owner\":"<<unsigned(u->owner)<<",\"myPlayer\":"<<g_ui->my_player<<",\"fogPlayer\":"<<g_ui->fog_player<<",\"cloaked\":"<<g_ui->u_cloaked(u)<<",\"requiresDetector\":"<<g_ui->u_requires_detector(u)<<",\"modifier\":"<<unsigned(im->modifier)<<",\"imageFlags\":"<<im->flags<<",\"alwaysVisible\":"<<int(im->image_type->always_visible)<<",\"detectedFlags\":"<<u->detected_flags<<",\"spriteFlags\":"<<u->sprite->flags<<",\"visibility\":"<<unsigned(u->sprite->visibility_flags)<<",\"ownVision\":"<<g_ui->own_vision_enabled(u)<<",\"hidden\":"<<g_ui->unit_hidden_by_fog(u)<<",\"boxPredicate\":"<<g_ui->unit_can_be_box_selected121(u)<<",\"point\":"<<point<<",\"click\":"<<click<<",\"inkPixels\":"<<ink<<",\"box\":"<<box<<"}\n";
   if(strict)need(point&&click&&box&&!g_ui->unit_hidden_by_fog(u),"Owned unit cannot be selected: "+pair.first);checks+=4;
  }
 }
 // Enemy detection and fog remain independent of presentation style.
 auto* enemy=g_ui->create_completed_unit(g_ui->get_unit_type(UnitTypes::Terran_Wraith),xy(1600,1400),1);need(enemy&&enemy->sprite,"Enemy fixture missing");g_ui->u_set_status_flag(enemy,unit_t::status_flag_cloaked);g_ui->u_set_status_flag(enemy,unit_t::status_flag_requires_detector);enemy->sprite->main_image->modifier=3;enemy->sprite->main_image->flags&=~image_t::flag_hidden;g_ui->set_sprite_visibility(enemy->sprite,3);
 for(bool hd_mode:{false,true}){if(hd_mode){need(hd::configure(pack_path.string(),true)==999,"Incomplete HD generation");g_ui->prepare_hd2_palette();}else set_hd2_sprites("",false);
  for(int scenario=0;scenario<3;++scenario){bool detected=scenario==1,hidden=scenario==2;enemy->detected_flags=detected?3:2;for(auto& tile:g_ui->st.tiles){tile.visible=hidden?255:0;tile.explored=0;}center(enemy->sprite->position,640,480);draw(pixels,640,480);bool expected=detected;bool point=g_ui->select_get_unit_at(enemy->sprite->position)==enemy;input131(pixels,enemy,false);bool click=g_ui->current_selection_is_selected(enemy);input131(pixels,enemy,true);bool box=g_ui->current_selection_is_selected(enemy);g_ui->current_selection_clear();draw(pixels,640,480);capture(out/("enemy-"+std::to_string(scenario)+(hd_mode?"-hd.ppm":"-classic.ppm")),pixels,1280,960);
   need(point==expected&&click==expected&&box==expected,"Enemy detection selection boundary changed");need(g_ui->unit_hidden_by_fog(enemy)==!expected,"Enemy fog boundary changed");checks+=4;
  }
 }
 // Complete the queued death order through ordinary simulation before checking
 // the visible unit-finder set. kill_unit alone only schedules Orders::Die.
 auto* hidden_unit=units[2].second;g_ui->hide_unit(hidden_unit);auto* cargo=units[1].second;auto* transport=g_ui->create_completed_unit(g_ui->get_unit_type(UnitTypes::Terran_Dropship),cargo->sprite->position+xy(64,0),0);need(transport,"Missing transport fixture");g_ui->unit_load_target(transport,cargo);auto* dying=units[0].second;
 struct Unavailable{std::string name;unit_id id;xy position;};std::vector<Unavailable> unavailable;
 for(auto pair:{std::pair<const char*,unit_t*>{"hidden",hidden_unit},{"cargo",cargo},{"dead",dying}})unavailable.push_back({pair.first,g_ui->get_unit_id(pair.second),pair.second->sprite->position});
 g_ui->kill_unit(dying);native_step();native_step();
 for(bool hd_mode:{false,true}){if(hd_mode){need(hd::configure(pack_path.string(),true)==999,"Incomplete HD generation");g_ui->prepare_hd2_palette();}else set_hd2_sprites("",false);for(const auto& item:unavailable){center(item.position,640,480);draw(pixels,640,480);auto* picked=g_ui->select_get_unit_at(item.position);need(!picked||g_ui->get_unit_id(picked).raw_value!=item.id.raw_value,"Physically unavailable owned unit was point-selected: "+item.name);for(bool box:{false,true}){input_at131(pixels,item.position,box);need(std::find(g_ui->current_selection.begin(),g_ui->current_selection.end(),item.id)==g_ui->current_selection.end(),"Physically unavailable owned unit was selected: "+item.name);}checks+=3;}}
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<"}\n";close_game();
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
