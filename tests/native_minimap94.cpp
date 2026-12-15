// Actual renderer and input regressions with caller-owned original tiles/fonts.
#include "../native/runtime.cpp"
#define main mapdata89_unused_main
#include "native_ums_mapdata89.cpp"
#undef main
#include <fstream>
#include <filesystem>
using namespace bwgame;
static uint64_t hash94(const uint8_t* p,size_t n){uint64_t h=1469598103934665603ull;for(size_t i=0;i<n;i++){h^=p[i];h*=1099511628211ull;}return h;}
static void save94(const std::string& path,const uint8_t* p,size_t n){std::ofstream out(path,std::ios::binary);out.write((const char*)p,n);check(out.good(),"Capture could not be saved");}
static void fixture94(const Fixture& base,int width,int height){
 close_game();g_loader=new loader_t(data_loading::data_files_directory<loader_t>(""));
 game_player player(*g_loader);g_ui=new play_ui(std::move(player),0,race_t::terran);g_ui->exit_on_close=false;
 g_ui->load_data_file=[](a_vector<uint8_t>& data,a_string filename){(*g_loader)(data,std::move(filename));};g_ui->init();
 auto f=base;Bytes dim(4);put(dim,0,width,2);put(dim,2,height,2);f.set("DIM ",dim);
 auto pattern=f.at("MTXM");Bytes terrain(width*height*2);for(size_t i=0;i<terrain.size();i++)terrain[i]=pattern[i%pattern.size()];f.set("MTXM",terrain);
 load(g_ui->player,f);g_ui->resize(640,480);g_ui->set_image_data();g_ui->fog_player=-1;g_ui->rep_on=false;g_ui->host_controls_edge_scroll=true;
 auto* u=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Science_Vessel),xy(width*16,height*16),0);
 check(u!=nullptr,"Minimap marker fixture missing");u->sprite->visibility_flags=255;
 auto* edge=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Wraith),xy(64,64),1);
 check(edge!=nullptr,"Minimap edge marker fixture missing");edge->sprite->visibility_flags=255;
 g_ui->ping_minimap(u,1);g_ui->alerts.front().ttl=g_ui->ALERT_TTL-80;
}
static void dimensions94(const Fixture& base,int width,int height,const std::string& directory){
 fixture94(base,width,height);auto area=g_ui->get_minimap_bitmap_area();auto expected=xy(width>=height?128:64,height>=width?128:64);
 if(width==height)expected=xy(128,128);
 check(area.to-area.from==expected,"Fixed HUD image lost map aspect ratio");
 std::array<uint8_t,128*128> baseline{};g_ui->draw_minimap_pixels(baseline.data(),128,area,false);auto hash=hash94(baseline.data(),baseline.size());
 std::vector<int> boxWidths,boxHeights;int sample=0;
 for(double zoom:{.5,.67,1.,1.25,1.5,2.,3.}){
  g_ui->external_minimap=false;g_ui->alerts.front().ttl=g_ui->ALERT_TTL-80;
  openbw_resize(std::max(320,int(640/zoom+.5)),std::max(160,int(480/zoom+.5)));openbw_set_view_scale(zoom);
  g_ui->hud_bottom_inset=int(104/zoom+.5);g_ui->screen_pos=xy(width*8,height*8);g_ui->clamp_viewport();
  std::array<uint8_t,128*128> actual{};g_ui->draw_minimap_pixels(actual.data(),128,area,false);
  check(actual==baseline,"Terrain, unit markers or alert pixels change with world zoom");
  auto screenArea=g_ui->get_minimap_area();
  for(double fraction:{0.,.25,.5,.75,.999}){
   int px=screenArea.from.x+int((screenArea.to.x-screenArea.from.x)*fraction),py=screenArea.from.y+int((screenArea.to.y-screenArea.from.y)*fraction);
   xy order;check(g_ui->minimap_point(px,py,order),"A displayed minimap point fails native hit mapping");
   int targetX=int((px-screenArea.from.x)*width/(screenArea.to.x-screenArea.from.x))*32+16;
   int targetY=int((py-screenArea.from.y)*height/(screenArea.to.y-screenArea.from.y))*32+16;
   check(order==xy(targetX,targetY),"Minimap target proportions changed");
  }
  xy outside;check(!g_ui->minimap_point(screenArea.to.x,screenArea.to.y,outside),"Minimap accepts its exclusive lower/right border");
  xy originalCamera=g_ui->screen_pos;
  auto view=g_ui->minimap_viewport(area);check(view.from.x>=area.from.x&&view.from.y>=area.from.y&&view.to.x<=area.to.x&&view.to.y<=area.to.y,"Viewport box escaped map bounds");
  boxWidths.push_back(view.to.x-view.from.x);boxHeights.push_back(view.to.y-view.from.y);
  // The actual exported image retains the same terrain pixels except its white view outline.
  auto* rgba=g_ui->minimap_rgba();
  for(int y=0;y<128;y++)for(int x=0;x<128;x++){
   bool outline=x>=view.from.x&&x<view.to.x&&y>=view.from.y&&y<view.to.y&&(x==view.from.x||x==view.to.x-1||y==view.from.y||y==view.to.y-1);
   bool alert=false; // Overlay is already in baseline; its pixels can cover the view outline.
   (void)alert;
   if(!outline)for(int ch=0;ch<3;ch++)check(rgba[(y*128+x)*4+ch]==g_ui->tileset_img.wpe[baseline[y*128+x]*4+ch],"Exported fixed-resolution terrain changed");
   check(rgba[(y*128+x)*4+3]==255,"Minimap has transparent garbage pixels");
  }
  auto name=std::to_string(width)+"x"+std::to_string(height)+"-z"+std::to_string(sample++);
  save94(directory+"/"+name+".rgba",rgba,128*128*4);
  std::ofstream meta(directory+"/"+name+".json");meta<<"{\"width\":"<<width<<",\"height\":"<<height<<",\"zoom\":"<<zoom<<",\"source\":["<<screenArea.from.x<<","<<screenArea.from.y<<","<<screenArea.to.x<<","<<screenArea.to.y<<"],\"viewport\":["<<view.from.x<<","<<view.from.y<<","<<view.to.x<<","<<view.to.y<<"],\"terrainHash\":\""<<hash<<"\"}\n";
  // NativeSurface submits map coordinates directly; camera and order precision
  // must stay unchanged when world zoom changes the old virtual input region.
  xy centerTarget(width*16+11,height*16+19);
  command(37,centerTarget.x,centerTarget.y,0,0);
  xy camera=centerTarget-xy(g_ui->view_width/2,g_ui->camera_height()/2);
  camera.x=std::max(0,std::min(int(g_ui->game_st.map_width-g_ui->view_width),camera.x));camera.y=std::max(0,std::min(int(g_ui->game_st.map_height-g_ui->camera_height()),camera.y));
  check(g_ui->screen_pos==camera,"Direct HUD minimap click has zoom-dependent camera precision");
  auto* unit=&*g_ui->st.player_units[0].begin();
  g_ui->current_selection_clear();g_ui->current_selection_add(unit);g_ui->on_selection(false);
  g_ui->outgoing.clear();command(37,centerTarget.x,centerTarget.y,1,0);
  auto orders=std::move(g_ui->outgoing);g_ui->outgoing.clear();check(!orders.empty(),"HUD minimap right-click did not use synchronized command stream");g_ui->apply_commands(0,orders.data(),orders.size());
  check(unit->order_target.pos==centerTarget,"HUD minimap order target lost map-coordinate precision");
  g_ui->outgoing.clear();g_ui->paused=true;command(37,100,200,1,0);check(g_ui->outgoing.empty(),"Paused minimap issued an order");g_ui->paused=false;
  g_ui->spectator=true;command(37,100,200,1,0);check(g_ui->outgoing.empty(),"Replay/spectator minimap issued an order");g_ui->spectator=false;
  g_ui->targeting=true;command(37,100,200,1,0);check(!g_ui->targeting&&g_ui->outgoing.empty(),"Right minimap click did not cancel targeting");
  g_ui->pending_build=g_ui->get_unit_type(UnitTypes::Terran_Supply_Depot);g_ui->outgoing.clear();command(37,500,600,0,0);check(g_ui->pending_build&&g_ui->outgoing.empty(),"Minimap pan placed or cancelled a pending building");g_ui->clear_pending();
  g_ui->campaign_control_lock=true;command(37,100,200,1,0);check(g_ui->outgoing.empty(),"Locked cinematic minimap issued an order");g_ui->campaign_control_lock=false;
  g_ui->screen_pos=originalCamera;g_ui->external_minimap=true;check(g_ui->get_minimap_area().from==g_ui->get_minimap_area().to,"Hidden world minimap still intercepts input");openbw_render(0);
  save94(directory+"/"+name+"-world.rgba",openbw_framebuffer(),openbw_framebuffer_width()*openbw_framebuffer_height()*4);

 }
 for(size_t i=1;i<boxWidths.size();i++){check(boxWidths[i]<=boxWidths[i-1]&&boxHeights[i]<=boxHeights[i-1],"Zooming in grows the minimap viewport");}
 check(boxWidths.front()>boxWidths.back()&&boxHeights.front()>boxHeights.back(),"Minimap viewport does not track zoom");
 // Guards cover unit rectangles near map edges and a viewport much bigger than the map.
 // Negative footprint origins must clip to a visible marker at the top-left.
 g_ui->alerts.clear();auto* edge=&*g_ui->st.player_units[1].begin();edge->sprite->position=xy(1,1);
 std::array<uint8_t,128*128> withEdge{},withoutEdge{};g_ui->draw_minimap_pixels(withEdge.data(),128,area,false);edge->sprite->visibility_flags=0;g_ui->draw_minimap_pixels(withoutEdge.data(),128,area,false);
 check(withEdge[area.from.y*128+area.from.x]!=withoutEdge[area.from.y*128+area.from.x],"Negative footprint clipped away the edge unit marker");edge->sprite->visibility_flags=255;
 g_ui->view_width=32768;g_ui->view_height=32768;g_ui->hud_bottom_inset=0;g_ui->screen_pos=xy();
 std::array<uint8_t,128*128+128> guarded;guarded.fill(173);g_ui->draw_minimap_pixels(guarded.data()+64,128,area);
 for(int i=0;i<64;i++)check(guarded[i]==173&&guarded[128*128+64+i]==173,"Minimap overran its fixed canvas");
 auto whole=g_ui->minimap_viewport(area);check(whole.from==area.from&&whole.to==area.to,"Oversized viewport box not clipped to map");
 g_ui->minimap_terrain=false;std::array<uint8_t,128*128> noTerrain{};g_ui->draw_minimap_pixels(noTerrain.data(),128,area,false);check(noTerrain!=baseline,"Terrain toggle ignored by dedicated minimap");
 std::cout<<"PASS minimap "<<width<<"x"<<height<<": 7 zooms, invariant terrain/unit/alert raster, aspect, precise input bounds, direct camera/order taps, viewport scale and clipping; base hash="<<hash<<"\n";
}
int main(int argc,char**argv){try{
 check(argc==4,"Usage: native_minimap94 CORE_DIR BASE_MAP OUTPUT_DIR");std::string core=argv[1];open_archive(0,core+"/STARDAT.MPQ");open_archive(1,core+"/BROODAT.MPQ");open_archive(2,core+"/patch_rt.mpq");std::filesystem::create_directories(argv[3]);Fixture base(argv[2]);
 dimensions94(base,128,128,argv[3]);dimensions94(base,128,256,argv[3]);dimensions94(base,256,128,argv[3]);
 close_game();std::cout<<"PASS "<<checks<<" minimap94 checks\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
