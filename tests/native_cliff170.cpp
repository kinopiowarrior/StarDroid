// Read-only retail map inspection and targeted combat validation.
#include "../native/runtime.cpp"
#include <fstream>
#include <iostream>
using namespace bwgame;
static unsigned checks=0;
static void need(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}

static void reset_vision(){for(auto&t:g_ui->st.tiles){t.visible=255;t.explored=255;}}
static void refresh_target(unit_t* target){g_ui->set_sprite_visibility(target->sprite,g_ui->tile_visibility(target->sprite->position));}
static void aim_ready(unit_t* source,unit_t* target){
 source->order_target.unit=target;source->order_target.pos=target->sprite->position;source->auto_target_unit=nullptr;
 source->heading=g_ui->xy_direction(target->sprite->position-source->sprite->position);
 source->ground_weapon_cooldown=source->air_weapon_cooldown=0;
 g_ui->u_unset_movement_flag(source,8);g_ui->u_set_status_flag(source,unit_t::status_flag_ready_to_attack);
}
static void visible_fire(unit_t* source,unit_t* target){
 target->hp=fp8::integer(1000);target->shield_points=fp8::integer(1000);target->sprite->visibility_flags|=1<<source->owner;
 aim_ready(source,target);need(g_ui->unit_target_in_weapon_movement_range(source,target),"Positive target not in range");
 std::vector<bullet_t*> existing;for(auto*b:ptr(g_ui->st.active_bullets))existing.push_back(b);
 auto before=g_ui->st.random_counts[12];
 need(g_ui->try_attack_something(source),"Visible, in-range, facing-ready shot rejected");
 need(source->ground_weapon_cooldown>0&&g_ui->st.random_counts[12]==before+1,"Positive result only turned/waited instead of firing");
 bool fired=false;
 for(int i=0;i<12&&!fired;++i){
  for(auto*b:ptr(g_ui->st.active_bullets))if(b->bullet_owner_unit==source&&b->bullet_target==target&&std::find(existing.begin(),existing.end(),b)==existing.end())fired=true;
  if(!fired)native_step();
 }
 need(fired,"Attack animation did not create a new bullet for the target");
}
static unsigned shots(unit_t* source,unit_t* target){
 const auto* weapon=g_ui->unit_ground_weapon(source);need(weapon&&weapon->bullet_heading_offset==0_dir,"Expected unmodified Gauss rifle");
 source->order_target.unit=target;source->order_target.pos=target->sprite->position;
 std::array<uint32_t,256> seeds{};std::array<bool,256> seen{};unsigned count=0;
 for(uint32_t seed=0;count<256&&seed<100000;++seed){uint32_t after=seed*22695477u+1u;unsigned roll=(after>>16)&255;
  if(!seen[roll]){seen[roll]=true;seeds[roll]=seed;++count;}}
 need(count==256,"Could not cover every random byte");unsigned misses=0;
 for(unsigned roll=0;roll<256;++roll){
  target->hp=fp8::integer(1000);target->shield_points=fp8::integer(1000);auto health=target->hp+target->shield_points;
  g_ui->st.lcg_rand_state=seeds[roll];auto previous=g_ui->st.random_counts[1];
  auto*b=g_ui->create_bullet(weapon,source,target->sprite->position,source->owner,0_dir);need(b,"Bullet allocation failed");
  need(g_ui->st.random_counts[1]==previous+1,"Unexpected miss-roll path");
  bool miss=b->hit_flags&1;need(miss==(roll<=119),"Uphill miss threshold differs from 120/256");misses+=miss;
  g_ui->bullet_hit(b);need(miss?(target->hp+target->shield_points==health):(target->hp+target->shield_points<health),"Hit/miss applied wrong damage");
  g_ui->destroy_sprite(b->sprite);b->sprite=nullptr;state_functions::execute_movement_struct ems;g_ui->bullet_state_dying(b,ems);
 }
 return misses;
}
static void combat(){
 const xy low{1296,2944},high{1176,3080};
 need(g_ui->get_ground_height_at(low)==1&&g_ui->get_ground_height_at(high)==2,"Retail location heights changed");
 auto*marine=g_ui->create_completed_unit(g_ui->get_unit_type(UnitTypes::Terran_Marine),low,6);
 auto*target=g_ui->create_completed_unit(g_ui->get_unit_type(UnitTypes::Protoss_Zealot),high,1);
 need(marine&&target,"Combat unit setup failed");
 const auto*weapon=g_ui->unit_ground_weapon(marine);auto&upgrade=g_ui->st.upgrade_levels[6][UpgradeTypes::U_238_Shells];
 const int campaignUpgrade=upgrade;upgrade=0;need(g_ui->weapon_max_range(marine,weapon)==128,"Base marine range changed");
 upgrade=1;need(g_ui->weapon_max_range(marine,weapon)==160,"Marine upgrade range changed");
 need(g_ui->unit_target_miss_chance(marine,target)==119_fp8,"Uphill penalty missing");
 need(g_ui->unit_target_miss_chance(target,marine)==0_fp8,"Downhill wrongly penalized");
 reset_vision();g_ui->reveal_sight_at(low,7,1<<6,false);refresh_target(target);
 need(!g_ui->unit_can_see_target(marine,target),"Low ground sees uphill without spotter");
 aim_ready(marine,target);need(!g_ui->try_attack_something(marine),"Invisible high-ground target can be fired on");
 g_ui->reveal_sight_at(high,2,1<<6,true);refresh_target(target);
 need(g_ui->unit_can_see_target(marine,target),"Air spotting failed to reveal high ground");visible_fire(marine,target);
 reset_vision();g_ui->on_unit_damage(marine,target,true);refresh_target(target);
 need(g_ui->unit_can_see_target(marine,target),"High-ground attack did not reveal attacker for retaliation");
 unsigned ordinaryMisses=shots(marine,target);need(ordinaryMisses==120,"Marine uphill miss count wrong");
 unit_t*bunker=nullptr;for(auto*u:ptr(g_ui->st.player_units[6]))if(g_ui->unit_is(u,UnitTypes::Terran_Bunker)&&u->sprite->position==low)bunker=u;
 need(bunker,"Screenshot bunker not found");need(g_ui->unit_can_load_target(bunker,marine),"Cannot load probe marine into original bunker");
 g_ui->unit_load_target(bunker,marine);need(g_ui->u_in_bunker(marine)&&marine->sprite->position==low,"Bunker occupant position/role wrong");
 upgrade=0;need(g_ui->weapon_max_range(marine,weapon)==192,"Base bunker range differs from original +64px");
 upgrade=1;need(g_ui->weapon_max_range(marine,weapon)==224,"Upgraded bunker range differs from original");
 need(g_ui->unit_target_miss_chance(marine,target)==119_fp8,"Bunker wrongly ignores uphill miss penalty");
 target->sprite->visibility_flags|=1<<6;need(g_ui->unit_target_in_weapon_movement_range(marine,target),"Visible screenshot-region target outside upgraded bunker reach");
 const int distance=g_ui->units_distance(g_ui->unit_main_unit(marine),target);
 unsigned bunkerMisses=shots(marine,target);need(bunkerMisses==120,"Bunker uphill miss count wrong");
 // Exhaust the exact horizontal range boundary with native bounding-box distance.
 for(int upgraded=0;upgraded<2;++upgraded){upgrade=upgraded;int range=g_ui->weapon_max_range(marine,weapon);bool inside=false,outside=false;
  for(int offset=range;offset<range+100;++offset){g_ui->move_unit(target,low+xy(offset,0));target->sprite->visibility_flags|=1<<6;
   int d=g_ui->units_distance(g_ui->unit_main_unit(marine),target);
   if(d==range){inside=true;need(g_ui->unit_target_in_weapon_movement_range(marine,target),"Exact range boundary rejected");}
   if(d==range+1){outside=true;need(!g_ui->unit_target_in_weapon_movement_range(marine,target),"One pixel beyond range accepted");break;}
  }need(inside&&outside,"Range boundary not exercised");
 }
 upgrade=campaignUpgrade;g_ui->move_unit(target,high);visible_fire(marine,target);target->sprite->visibility_flags&=~(1<<6);aim_ready(marine,target);
 need(!g_ui->try_attack_something(marine),"Bunker ignored hidden target after sight expired");
 std::cout<<"COMBAT {\"ordinaryUphillMisses\":"<<ordinaryMisses<<",\"bunkerUphillMisses\":"<<bunkerMisses<<",\"rollsEach\":256,\"sampleDistancePx\":"<<distance<<",\"campaignMarineUpgrade\":"<<campaignUpgrade<<"}\n";
}
int main(int argc,char**argv){try{
 need(argc==3,"DATA OUTPUT required");
 for(int i=0;i<4;++i)open_archive(i,std::string(argv[1])+"/"+(i==0?"StarDat.mpq":i==1?"BrooDat.mpq":i==2?"patch_rt.mpq":"BroodWar.mpq"));
 openbw_init_campaign(640,480,305);
 need(g_ui->game_st.tileset_index==1&&!g_ui->game_st.eud_enabled95,"Expected original non-EUD Space Platform campaign");
 for(int f=0;f<8;++f)native_step();
 std::cout<<"MAP "<<g_ui->game_st.scenario_name<<" "<<g_ui->game_st.map_width<<" "<<g_ui->game_st.map_height<<"\n";
 for(int p=0;p<12;++p)for(auto*u:ptr(g_ui->st.player_units[p]))
   if(g_ui->unit_is(u,UnitTypes::Terran_Bunker)||p==g_ui->my_player||p==11)
    std::cout<<"UNIT "<<int(u->unit_type->id)<<" "<<p<<" "<<u->sprite->position.x<<" "<<u->sprite->position.y<<" h="<<g_ui->get_ground_height_at(u->sprite->position)<<"\n";

 for(auto pos:{xy{1296,2944},xy{1072,2816},xy{1140,3050},xy{1170,3090},xy{1200,3120},xy{1260,3120},xy{1340,3180},xy{980,3070}})
   std::cout<<"POINT "<<pos.x<<" "<<pos.y<<" h="<<g_ui->get_ground_height_at(pos)<<" tile="<<g_ui->game_st.gfx_tiles[g_ui->tile_index(pos)].raw_value<<"\n";
 std::ofstream height(std::string(argv[2])+"/height.csv");
 for(int y=2800;y<3400;y+=8)for(int x=800;x<1600;x+=8)height<<x<<","<<y<<","<<g_ui->get_ground_height_at({x,y})<<"\n";
 g_ui->fog_player=-1;g_ui->hud_bottom_inset=0;g_ui->external_minimap=true;
 int w=g_ui->game_st.map_width,h=g_ui->game_st.map_height;openbw_resize(w,h);g_ui->screen_pos={0,0};
 std::vector<uint8_t> pixels(size_t(w)*h*4);render_world_pixels(pixels.data(),w*4,w,h,0);
 std::ofstream out(std::string(argv[2])+"/retail-map.ppm",std::ios::binary);out<<"P6\n"<<w<<" "<<h<<"\n255\n";
 for(size_t i=0;i<pixels.size();i+=4)out.write(reinterpret_cast<char*>(pixels.data()+i),3);
 combat();
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"uphillMissesEach\":120,\"rollsEach\":256,\"mapHeightBunker\":1,\"mapHeightWalkway\":2,\"combatBehaviorChanged\":false}\n";close_game();return 0;
}catch(std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
