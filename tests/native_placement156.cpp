// Production placement rules and overlay writes with explicitly synthetic state.
#include "native_fixture.h"
#include <fstream>
using U=UnitTypes;
namespace hd=stardroid::remastered::live;
static unsigned checks156=0,queries156=0,rasters156=0,movement156=0;
static void need156(bool value,const std::string& reason){++checks156;if(!value)throw std::runtime_error(reason);}
static uint64_t hash156(const void* p,size_t n,uint64_t h=1469598103934665603ull){for(auto*b=static_cast<const unsigned char*>(p);n--;){h^=*b++;h*=1099511628211ull;}return h;}
struct Fixture156:Fixture {
 std::vector<unit_t*> tracked;
 unit_t* builder;
 const int tx=8,ty=8;
 Fixture156(){ui->my_player=0;ui->fog_player=0;builder=spawn(U::Terran_SCV,{64,64},unit_type_t::flag_worker);select(builder);clear_tiles();}
 unit_t* spawn(U id,xy pos,int flags=0,int owner=0){auto*u=unit(id,owner,pos,flags);u->pathing_flags=0;tracked.push_back(u);return u;}
 unit_type_t* type(U id=U::Terran_Supply_Depot,int w=96,int h=64,int flags=unit_type_t::flag_building){
  auto&t=game.unit_types.vec[size_t(id)];t.flags=unit_type_t::flags_t(flags);t.group_flags=GroupFlags::Terran;t.placement_size={w,h};t.dimensions={{w/2,h/2},{w/2-1,h/2-1}};return &t;
 }
 void clear_tiles(){for(auto&t:st.tiles){t.flags=0;t.visible=0;t.explored=0;}}
 tile_t& tile(int x,int y){return st.tiles[size_t(y)*game.map_tile_width+x];}
 void move(unit_t*u,xy pos){u->position=pos;u->sprite->position=pos;ui->unit_finder_reinsert(u);}
 uint64_t snapshot(){
  // The complete state object plus the relevant dynamic allocations. Query and
  // overlay calls may not change units, spatial indexing, terrain, RNG or orders.
  uint64_t h=hash156(&st,sizeof st);h=hash156(st.tiles.data(),st.tiles.size()*sizeof(tile_t),h);
  h=hash156(st.unit_finder_x.data(),st.unit_finder_x.size()*sizeof(st.unit_finder_x[0]),h);
  h=hash156(st.unit_finder_y.data(),st.unit_finder_y.size()*sizeof(st.unit_finder_y[0]),h);
  for(auto*u:tracked){h=hash156(u,sizeof *u,h);h=hash156(u->sprite,sizeof *u->sprite,h);}
  h=hash156(ui->outgoing.data(),ui->outgoing.size(),h);return h;
 }
 play_ui::PlacementTiles156 query(const unit_type_t*t,int x=8,int y=8,bool compare=true){
  const auto before=snapshot();const auto commands=ui->outgoing;auto result=ui->placement_tiles156(builder,t,x,y);++queries156;
  need156(snapshot()==before&&commands==ui->outgoing,"Preview query changed simulation or outgoing commands");
  if(compare){xy center(x*32+t->placement_size.x/2,y*32+t->placement_size.y/2);bool allowed=ui->can_place_building(builder,0,t,center,false,false);need156(result.any_blocked()==!allowed,"Preview disagrees with authoritative placement validator");}
  return result;
 }
};
static void mask156(const play_ui::PlacementTiles156&m,std::initializer_list<int> bad){
 std::set<int> expected(bad);for(int y=0;y<m.height;y++)for(int x=0;x<m.width;x++)need156(m.blocked_at(x,y)==bool(expected.count(y*m.width+x)),"Wrong blocked cell "+std::to_string(x)+","+std::to_string(y));
 need156(m.any_blocked()==!expected.empty(),"Wrong aggregate blocked flag");need156(m.any_clear()==(expected.size()<size_t(m.width*m.height)),"Wrong aggregate clear flag");
}
static void terrain156(){
 auto f=std::make_unique<Fixture156>();auto*t=f->type();mask156(f->query(t),{});
 for(int bit:{tile_t::flag_unbuildable,tile_t::flag_partially_walkable,tile_t::flag_occupied,tile_t::flag_has_creep}){f->tile(9,8).flags=bit;mask156(f->query(t),{1});f->clear_tiles();}
 f->tile(8,9).explored=1;mask156(f->query(t),{3});f->clear_tiles();
 f->tile(9,8).flags=tile_t::flag_unbuildable|tile_t::flag_occupied;f->tile(9,8).visible=1;mask156(f->query(t),{});f->clear_tiles();
 f->tile(9,8).flags=tile_t::flag_unbuildable|tile_t::flag_unk4;mask156(f->query(t),{});f->clear_tiles();
 // A deterministic combination matrix verifies all cells rather than only the
 // first error found by the authoritative boolean validator.
 uint32_t rng=19;for(int n=0;n<96;n++){f->clear_tiles();for(int y=0;y<2;y++)for(int x=0;x<3;x++){rng=rng*1664525u+1013904223u;auto&cell=f->tile(8+x,8+y);cell.flags=(rng&1?tile_t::flag_unbuildable:0)|(rng&2?tile_t::flag_occupied:0)|(rng&4?tile_t::flag_has_creep:0);cell.visible=(rng>>4)&1;cell.explored=(rng>>5)&1;}f->query(t);}
 f->clear_tiles();mask156(f->query(t,30,8),{2,5});mask156(f->query(t,8,31),{3,4,5});
 auto outside=f->query(t,-1,8);need156(outside.all_bad,"Off-map origin did not reject entire placement");
 std::cout<<"PASS per-cell terrain, occupancy, creep, explored/fog masks, combinations and map edges\n";
}
static void movers156(){
 auto f=std::make_unique<Fixture156>();auto*t=f->type();auto*m=f->spawn(U::Terran_Marine,{304,272},unit_type_t::flag_can_move,1);m->status_flags|=unit_t::status_flag_can_move;
 f->ui->mouse_x=301;f->ui->mouse_y=277;mask156(f->query(t),{1});
 f->move(m,{336,304});mask156(f->query(t),{5});++movement156;
 f->move(m,{500,500});mask156(f->query(t),{});++movement156;
 f->move(m,{288,272});mask156(f->query(t),{0,1});++movement156;
 need156(f->ui->mouse_x==301&&f->ui->mouse_y==277,"Blocker test moved cursor");
 m->status_flags|=unit_t::status_flag_flying;mask156(f->query(t),{});m->status_flags&=~unit_t::status_flag_flying;
 m->status_flags|=unit_t::status_flag_cloaked|unit_t::status_flag_requires_detector;m->detected_flags=0;mask156(f->query(t),{});
 m->detected_flags=1;mask156(f->query(t),{0,1});m->status_flags&=~(unit_t::status_flag_cloaked|unit_t::status_flag_requires_detector);
 f->tile(8,8).visible=f->tile(9,8).visible=1;mask156(f->query(t),{});f->clear_tiles();
 // Add-ons deliberately ignore movable units; the parent's landing footprint
 // does not. This is the existing simulation rule, not a preview exception.
 auto*a=f->type(U::Terran_Machine_Shop,96,64,unit_type_t::flag_building|unit_type_t::flag_addon);mask156(f->query(a),{});
 m->status_flags&=~unit_t::status_flag_can_move;mask156(f->query(a),{0,1});
 f->move(m,{500,500});f->move(f->builder,{304,272});mask156(f->query(t),{});
 auto*swarm=f->spawn(U::Spell_Dark_Swarm,{304,272});mask156(f->query(t),{});f->ui->unit_finder_remove(swarm);
 auto*web=f->spawn(U::Spell_Disruption_Web,{304,272});mask156(f->query(t),{});f->ui->unit_finder_remove(web);
 std::cout<<"PASS fixed-cursor moving blockers, overlapping cells, flying/cloaked/fog exclusions, add-on rules and builder exclusion\n";
}
static void special156(){
 auto f=std::make_unique<Fixture156>();auto*t=f->type(U::Zerg_Spawning_Pool,96,64,unit_type_t::flag_building|unit_type_t::flag_requires_creep);t->group_flags=GroupFlags::Zerg;
 for(int y=8;y<10;y++)for(int x=8;x<11;x++)f->tile(x,y).flags=tile_t::flag_has_creep;
 mask156(f->query(t),{});f->tile(10,9).flags=0;mask156(f->query(t),{5});f->tile(10,9).visible=1;mask156(f->query(t),{});f->clear_tiles();
 t=f->type(U::Protoss_Gateway,96,64,unit_type_t::flag_building|unit_type_t::flag_requires_psionic_matrix);t->group_flags=GroupFlags::Protoss;
 need156(!f->query(t).any_clear(),"Unpowered gateway has clear cells");auto*p=f->spawn(U::Protoss_Pylon,{304,288},unit_type_t::flag_building);bw_insert_list(f->st.psionic_matrix_units,*p);f->ui->unit_finder_remove(p);mask156(f->query(t),{});
 t=f->type();f->game.regions.regions.resize(2);f->game.regions.regions[0].group_index=0;f->game.regions.regions[1].group_index=1;f->game.regions.tile_region_index[8*256+8]=1;f->builder->pathing_flags=1;
 need156(!f->query(t).any_clear(),"Unreachable site has clear cells");f->builder->pathing_flags=0;
 // Occupied tiles under the selected grounded parent do not block rebuilding
 // the parent footprint; cells outside its own footprint remain blocked.
 f->builder->status_flags|=unit_t::status_flag_grounded_building;f->move(f->builder,{272,272});f->tile(8,8).flags=tile_t::flag_occupied;mask156(f->query(t),{});f->tile(9,8).flags=tile_t::flag_occupied;mask156(f->query(t),{1});f->clear_tiles();
 f->builder->status_flags&=~unit_t::status_flag_grounded_building;f->builder->status_flags|=unit_t::status_flag_flying;f->tile(8,8).flags=tile_t::flag_occupied;mask156(f->query(t),{0});
 std::cout<<"PASS creep coverage, psi field, reachability and grounded/flying landing occupancy\n";
}
static void gasAndDepot156(){
 auto f=std::make_unique<Fixture156>();auto*t=f->type(U::Terran_Command_Center,96,64,unit_type_t::flag_building|unit_type_t::flag_resource_depot);
 auto*r=f->spawn(U::Resource_Mineral_Field,{404,272},unit_type_t::flag_resource,11);
 auto m=f->query(t);need156(m.any_blocked()&&m.any_clear(),"Resource exclusion should block part of depot footprint");
 f->move(r,{600,600});mask156(f->query(t),{});
 auto*gasType=f->type(U::Resource_Vespene_Geyser,128,64,unit_type_t::flag_building|unit_type_t::flag_resource);
 auto*g=f->spawn(U::Resource_Vespene_Geyser,{320,288},unit_type_t::flag_building|unit_type_t::flag_resource,11);g->status_flags|=unit_t::status_flag_grounded_building;
 for(auto id:{U::Terran_Refinery,U::Protoss_Assimilator,U::Zerg_Extractor}){
  t=f->type(id,128,64);mask156(f->query(t),{});need156(!f->query(t,12,8).any_clear(),"Refinery without geyser was not fully blocked");
  f->tile(8,8).explored=1;mask156(f->query(t),{0});f->clear_tiles();
  for(int y=8;y<10;y++)for(int x=12;x<16;x++)f->tile(x,y).visible=1;
  mask156(f->query(t,12,8),{});f->clear_tiles();
 }
 (void)gasType;
 std::cout<<"PASS partial resource spacing and three refinery types, visible geyser/explored/fog rules\n";
}
struct Sink156:hd::SceneSink {
 std::vector<bool> retired;size_t size=0;
 bool begin(uint8_t*,size_t p,int,int h,int,const uint8_t*,bool)override{size=p*h;retired.assign(size,false);return true;}
 void retire(size_t offset,size_t count)override{need156(offset+count<=size,"HD retire outside observed plane");for(size_t i=offset;i<offset+count;i++)retired[i]=true;}
 void underlay(size_t,size_t)override{}
 bool draw(const hd::Pose&,int,int,bool,const uint8_t*,bool,const hd::DrawOptions&,const hd::LightingFrame*)override{return false;}
 void begin_fog()override{}void fog(int,int,unsigned)override{}void end_fog(const uint8_t*)override{}void flush()override{}
 bool sync_indexed(int,int,int,int,const hd::Palette&)override{return false;}
 void rgba_rect(int,int,int,int,uint32_t)override{}
};
static void raster156(const char* output){
 auto f=std::make_unique<Fixture156>();auto*t=f->type();f->tile(9,8).flags=tile_t::flag_unbuildable;auto tiles=f->query(t);f->ui->place_ok_color=90;f->ui->place_bad_color=180;
 constexpr int w=150,h=100,pitch=167,guard=64;f->ui->screen_width=w;f->ui->screen_height=h;
 std::vector<uint8_t> data(guard+pitch*h+guard,7);uint8_t*base=data.data()+guard;
 auto run=[&](xy camera,bool sinkEnabled){
  f->ui->screen_pos=camera;std::fill(data.begin(),data.end(),7);const auto before=f->snapshot();
  Sink156 sink;hd::DetailPlane plane;uint8_t palette[1024]{};
  if(sinkEnabled){hd::SceneScope scene(&sink);need156(plane.begin(true,base,pitch,w,h,h,palette),"Observer did not begin");hd::ObserveFrame observed(&plane);f->ui->draw_placement_tiles156(tiles,8,8,base,pitch);}
  else f->ui->draw_placement_tiles156(tiles,8,8,base,pitch);
  need156(before==f->snapshot(),"Overlay raster changed simulation state");
  for(int i=0;i<guard;i++)need156(data[i]==7&&data[guard+pitch*h+i]==7,"Overlay wrote beyond framebuffer guards");
  unsigned red=0,green=0;for(int y=0;y<h;y++)for(int x=0;x<pitch;x++){
   uint8_t v=base[y*pitch+x];if(x>=w){need156(v==7,"Overlay wrote into row padding");continue;}
   int mx=x+camera.x-256,my=y+camera.y-256;bool inside=mx>=0&&mx<96&&my>=0&&my<64;
   if(!inside)need156(v==7,"Overlay wrote outside footprint");
   if(v==180){red++;need156(mx>=32&&mx<64&&my>=0&&my<32,"Red pixel leaked onto clear tile");}
   if(v==90){green++;need156(!(mx>=32&&mx<64&&my>=0&&my<32),"Green pixel drawn on blocked tile");}
   if(sinkEnabled&&v!=7)need156(sink.retired[y*pitch+x],"Palette write left stale HD coverage");
  }
  if(camera==xy(244,244))need156(red>100&&green>100,"Partially blocked raster does not show red and green together");
  ++rasters156;
 };
 for(auto camera:{xy(244,244),xy(267,267),xy(178,220),xy(500,500),xy(100,100)}){run(camera,false);run(camera,true);}
 run({244,244},false);
 // User-facing art is not included: this PPM is a synthetic diagnostic raster.
 std::ofstream image(output,std::ios::binary);image<<"P6\n"<<w<<" "<<h<<"\n255\n";for(int y=0;y<h;y++)for(int x=0;x<w;x++){uint8_t v=base[y*pitch+x];char rgb[3]={char(v==180?240:20),char(v==90?240:20),20};image.write(rgb,3);}
 std::cout<<"PASS partial red raster, live green cells, clipping/padding guards and ordered HD/GPU retirement contract\n";
}
int main(int argc,char**argv){try{
 terrain156();movers156();special156();gasAndDepot156();raster156(argc>1?argv[1]:"placement156.ppm");
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks156<<",\"queryCases\":"<<queries156<<",\"rasterCases\":"<<rasters156<<",\"fixedCursorMoves\":"<<movement156<<"}\n";
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
