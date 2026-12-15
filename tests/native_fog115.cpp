// Real software sprite rendering with original iscript/GRP data.
#define main fog115_retained_main
#include "native_ums_integration89.cpp"
#undef main
static bool expect_leak115=false;
static int trails115=0,leaked_frames115=0;static size_t leaked_pixels115=0;
static int visible_transition_frames115=0,hidden_transition_frames115=0;
static std::string captures115;
static void begin115(const std::string& path) {
 close_game();open_archive(3,path);int races[8]={1,1},players[8]={1,2};
 configured_init(640,480,0,races,players,1,true,false,false,nullptr,false,false,true);
 need89(g_campaign&&!g_campaign->melee_ai,"Fog fixture must use authored UMS without skirmish AI");
 g_ui->rep_on=false;g_ui->fog_player=0;g_ui->screen_pos={896,864};
 for(int i=0;i<3;i++)native_step();
}
static unit_t* add115(UnitTypes type,xy pos,int owner=1) {
 auto*u=g_ui->create_completed_unit(g_ui->get_unit_type(type),pos,owner);
 need89(u&&u->sprite,"Cannot create fog fixture unit");
 if(g_ui->ut_building(u))g_ui->u_set_status_flag(u,unit_t::status_flag_grounded_building);
 g_ui->update_unit_sprite(u);return u;
}
static std::vector<uint8_t> sprites115() {
 auto before=sync89();std::vector<uint8_t> pixels(g_ui->screen_width*g_ui->screen_height,42);
 g_ui->draw_sprites(pixels.data(),g_ui->screen_width);
 need89(sync89()==before,"Sprite rendering mutated simulation");return pixels;
}
static size_t ink115(const std::vector<uint8_t>& p){return std::count_if(p.begin(),p.end(),[](uint8_t x){return x!=42;});}
static void capture115(const char* name) {
 if(captures115.empty())return;
 auto before=sync89();openbw_render(g_ui->st.current_frame*42.0);need89(sync89()==before,"Framebuffer rendering changed simulation");
 std::ofstream f(captures115+"/"+name+".ppm",std::ios::binary);
 int w=openbw_framebuffer_width(),h=openbw_framebuffer_height();auto*p=openbw_framebuffer();
 f<<"P6\n"<<w<<" "<<h<<"\n255\n";for(int i=0;i<w*h;++i)f.write(reinterpret_cast<const char*>(p+4*i),3);
 need89(f.good(),"Cannot write fog comparison capture");
}
static void moving_templar115(const std::string& path) {
 begin115(path);auto*ht=add115(UnitTypes::Protoss_High_Templar,{1100,1100});
 auto uid=g_ui->get_unit_id(ht);g_ui->issue_order(ht,false,g_ui->get_order_type(Orders::Move),xy(1400,1100));
 bool captured=false;
 for(int frame=0;frame<120;++frame) {
  native_step();ht=g_ui->get_unit(uid);need89(ht&&!g_ui->unit_dying(ht),"Moving Templar disappeared");
  need89(g_ui->unit_hidden_by_fog(ht),"Enemy unit body visible outside vision");
  need89(!(ht->sprite->visibility_flags&1),"Fixture accidentally revealed enemy");
  int effects=0;for(auto*t:ptr(g_ui->st.active_thingies))if(t->sprite&&!(t->sprite->visibility_flags&1)&&!g_ui->sprite_is_doodad(t->sprite->sprite_type))effects++;
  trails115+=effects;auto count=ink115(sprites115());
  if(count){++leaked_frames115;leaked_pixels115+=count;}
  if(effects&&!captured){capture115("templar-in-fog");captured=true;}
  if(!expect_leak115)need89(count==0,"Unseen moving Templar afterimages leak into explored fog");
 }
 need89(trails115>0,"Original High Templar iscript never produced afterimages");
 need89(ht->sprite->position.x>1100,"Templar never moved");
 if(expect_leak115){need89(leaked_frames115>0&&leaked_pixels115>0,"Baseline did not reproduce reported leak");return;}
 // Native shared vision refresh reveals body/effects together, then removes both.
 g_ui->st.shared_vision[1]|=1;g_ui->st.update_tiles_countdown=1;native_step();
 need89(!g_ui->unit_hidden_by_fog(ht)&&ink115(sprites115())>0,"Shared vision did not reveal enemy and its artwork");capture115("templar-shared-vision");
 g_ui->st.shared_vision[1]&=~1;g_ui->st.update_tiles_countdown=1;native_step();
 need89(g_ui->unit_hidden_by_fog(ht)&&ink115(sprites115())==0,"Shared vision removal left enemy pixels");
 g_ui->fog_player=-1;need89(ink115(sprites115())>0,"Map reveal stopped drawing ordinary units/effects");
 g_ui->spectator=true;need89(ink115(sprites115())>0,"Observer view lost units/effects");g_ui->spectator=false;g_ui->fog_player=0;
 auto saved=save_game();restore_game(saved);need89(ink115(sprites115())==0,"Restore leaked hidden sprites");
}
static void categories115(const std::string& path) {
 for(double zoom:{.5,1.,2.,3.}) {
  begin115(path);openbw_resize(int(640/zoom),int(480/zoom));openbw_set_view_scale(zoom);
  xy at(1100,1100);g_ui->screen_pos=at-xy(g_ui->screen_width/2,g_ui->screen_height/2);
  auto*ht=add115(UnitTypes::Protoss_High_Templar,at);
  // A native iscript effect whose artwork looks like a unit must respect the
  // engine's visibility mask, independent of ownership (effects often use0).
  auto*t=g_ui->create_thingy_at_image(ht->sprite->main_image,g_ui->get_sprite_type(SpriteTypes::SPRITEID_High_Templar_Glow),xy(),5);
  need89(t&&t->sprite,"Cannot create original Templar glow");g_ui->set_sprite_visibility(t->sprite,0);
  need89(ink115(sprites115())==0,"Effect visible through explored fog at a zoom level");
  g_ui->set_sprite_visibility(t->sprite,1);need89(ink115(sprites115())>0,"Visible effect suppressed");
  g_ui->set_sprite_visibility(t->sprite,2);g_ui->fog_player=1;need89(ink115(sprites115())>0,"Different player perspective lost effect");g_ui->fog_player=0;
  need89(ink115(sprites115())==0,"Other player's visibility leaked to viewer");
  // Doodad all-player visibility still needs exploration, not current sight.
  auto*d=g_ui->create_thingy(g_ui->get_sprite_type(SpriteTypes::SPRITEID_1_6_Badlands11),at,0);
  need89(d&&d->sprite,"Cannot create original doodad");g_ui->set_sprite_visibility(d->sprite,255);
  need89(ink115(sprites115())>0,"Explored doodad disappeared");
  for(auto&tile:g_ui->st.tiles){tile.visible=255;tile.explored=255;}
  need89(ink115(sprites115())==0,"Unexplored area leaked doodad/effect");
 }
 begin115(path);auto*b=add115(UnitTypes::Terran_Barracks,{1100,1100});
 need89(ink115(sprites115())==0,"Never-seen building appeared in fog");
 g_ui->set_sprite_visibility(b->sprite,1);auto visible=sprites115();need89(ink115(visible)>0,"Visible building missing");
 need89(g_ui->fog_snapshots[b->sprite->index].valid,"Seen building snapshot not captured");
 g_ui->set_sprite_visibility(b->sprite,0);auto frozen=sprites115();need89(frozen==visible,"Last-seen building was lost to generic sprite gate");
 need89(g_ui->unit_frozen_by_fog(b),"Building was not frozen in explored fog");
 capture115("remembered-building");
 begin115(path);auto*m=add115(UnitTypes::Terran_Marine,{1100,1100});g_ui->kill_unit(m);native_step();
 need89(!g_ui->st.dead_units.empty(),"No dying-unit fixture");need89(ink115(sprites115())==0,"Unseen death sprite exposed enemy activity");
 // Own units retain normal self vision, while a map's lights-off rule hides them.
 begin115(path);auto*own=add115(UnitTypes::Terran_Marine,{1100,1100},0);
 need89(!g_ui->unit_hidden_by_fog(own)&&ink115(sprites115())>0,"Own-unit rendering regressed");
 g_ui->st.shared_vision[0]=0;g_ui->st.update_tiles_countdown=1;native_step();
 need89(g_ui->unit_hidden_by_fog(own)&&ink115(sprites115())==0,"UMS self-vision-off was bypassed");
}
static void spatial_transition115(const std::string& path) {
 begin115(path);g_ui->screen_pos={1024,864};
 // The viewer is outside the viewport, but sees the start of the route.
 // Both unit and trail visibility come from the regular vision update.
 auto*viewer=add115(UnitTypes::Terran_Marine,{900,1100},0);
 g_ui->issue_order(viewer,false,g_ui->get_order_type(Orders::HoldPosition),viewer->sprite->position);
 auto*ht=add115(UnitTypes::Protoss_High_Templar,{1100,1100});auto uid=g_ui->get_unit_id(ht);
 g_ui->st.update_tiles_countdown=1;native_step();
 need89(!g_ui->unit_hidden_by_fog(ht),"Spatial transition did not start visible");
 g_ui->issue_order(ht,false,g_ui->get_order_type(Orders::Move),xy(1450,1100));
 for(int frame=0;frame<200;++frame){
  native_step();ht=g_ui->get_unit(uid);need89(ht&&viewer,"Spatial fixture lost unit");
  need89(viewer->sprite->position==xy(900,1100),"Sight source chased the moving enemy");
  bool visible=!g_ui->unit_hidden_by_fog(ht),visible_effect=false;
  for(auto*t:ptr(g_ui->st.active_thingies))if(t->sprite&&!g_ui->s_hidden(t->sprite)
    &&!g_ui->sprite_is_doodad(t->sprite->sprite_type)&&(t->sprite->visibility_flags&1))visible_effect=true;
  auto count=ink115(sprites115());
  if(visible){++visible_transition_frames115;need89(count>0,"Visible moving unit disappeared");}
  else if(!visible_effect){++hidden_transition_frames115;need89(count==0,"Mobile unit or trail retained a moving fog memory");}
  if(frame==0)capture115("templar-visible-route");
 }
 need89(visible_transition_frames115>0&&hidden_transition_frames115>0,"Unit never crossed current vision boundary");
 need89(ht->sprite->position.x>1250,"Spatial transition did not move far enough");
 capture115("templar-hidden-route");
}
int main(int argc,char**argv){try{std::cout<<std::unitbuf;need89(argc>=3,"DATA MAP [CAPTURE_DIR] [baseline]");core89(argv[1]);if(argc>3)captures115=argv[3];expect_leak115=argc>4&&std::string(argv[4])=="baseline";
 moving_templar115(argv[2]);if(!expect_leak115){categories115(argv[2]);spatial_transition115(argv[2]);}
 std::cout<<"RESULT {\"build\":115,\"passed\":true,\"baseline\":"<<(expect_leak115?"true":"false")<<",\"checks\":"<<checks89<<",\"afterimagesObserved\":"<<trails115<<",\"leakedFrames\":"<<leaked_frames115<<",\"leakedPixels\":"<<leaked_pixels115<<",\"visibleTransitionFrames\":"<<visible_transition_frames115<<",\"hiddenTransitionFrames\":"<<hidden_transition_frames115<<"}\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
