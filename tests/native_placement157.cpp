// Production placement rules and overlay writes with explicitly synthetic state.
#include "native_fixture.h"
#include <fstream>
using U=UnitTypes;
namespace hd=stardroid::remastered::live;
static unsigned checks157=0,queries157=0,rasters157=0,movement157=0;
static void need157(bool value,const std::string& reason){++checks157;if(!value)throw std::runtime_error(reason);}
static uint64_t hash157(const void* p,size_t n,uint64_t h=1469598103934665603ull){for(auto*b=static_cast<const unsigned char*>(p);n--;){h^=*b++;h*=1099511628211ull;}return h;}
struct Fixture157:Fixture {
 std::vector<unit_t*> tracked;
 unit_t* builder;
 const int tx=8,ty=8;
 Fixture157(){ui->my_player=0;ui->fog_player=0;builder=spawn(U::Terran_SCV,{64,64},unit_type_t::flag_worker);select(builder);clear_tiles();}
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
  uint64_t h=hash157(&st,sizeof st);h=hash157(st.tiles.data(),st.tiles.size()*sizeof(tile_t),h);
  h=hash157(st.unit_finder_x.data(),st.unit_finder_x.size()*sizeof(st.unit_finder_x[0]),h);
  h=hash157(st.unit_finder_y.data(),st.unit_finder_y.size()*sizeof(st.unit_finder_y[0]),h);
  for(auto*u:tracked){h=hash157(u,sizeof *u,h);h=hash157(u->sprite,sizeof *u->sprite,h);}
  h=hash157(ui->outgoing.data(),ui->outgoing.size(),h);return h;
 }
 play_ui::PlacementTiles156 query(const unit_type_t*t,int x=8,int y=8,bool compare=true){
  const auto before=snapshot();const auto commands=ui->outgoing;auto result=ui->placement_tiles156(builder,t,x,y);++queries157;
  need157(snapshot()==before&&commands==ui->outgoing,"Preview query changed simulation or outgoing commands");
  if(compare){xy center(x*32+t->placement_size.x/2,y*32+t->placement_size.y/2);bool allowed=ui->can_place_building(builder,0,t,center,false,false);need157(result.any_blocked()==!allowed,"Preview disagrees with authoritative placement validator");}
  return result;
 }
};
static void mask157(const play_ui::PlacementTiles156&m,std::initializer_list<int> bad){
 std::set<int> expected(bad);for(int y=0;y<m.height;y++)for(int x=0;x<m.width;x++)need157(m.blocked_at(x,y)==bool(expected.count(y*m.width+x)),"Wrong blocked cell "+std::to_string(x)+","+std::to_string(y));
 need157(m.any_blocked()==!expected.empty(),"Wrong aggregate blocked flag");need157(m.any_clear()==(expected.size()<size_t(m.width*m.height)),"Wrong aggregate clear flag");
}
static void terrain157(){
 auto f=std::make_unique<Fixture157>();auto*t=f->type();mask157(f->query(t),{});
 for(int bit:{tile_t::flag_unbuildable,tile_t::flag_partially_walkable,tile_t::flag_occupied,tile_t::flag_has_creep}){f->tile(9,8).flags=bit;mask157(f->query(t),{1});f->clear_tiles();}
 f->tile(8,9).explored=1;mask157(f->query(t),{3});f->clear_tiles();
 f->tile(9,8).flags=tile_t::flag_unbuildable|tile_t::flag_occupied;f->tile(9,8).visible=1;mask157(f->query(t),{});f->clear_tiles();
 f->tile(9,8).flags=tile_t::flag_unbuildable|tile_t::flag_unk4;mask157(f->query(t),{});f->clear_tiles();
 // A deterministic combination matrix verifies all cells rather than only the
 // first error found by the authoritative boolean validator.
 uint32_t rng=19;for(int n=0;n<96;n++){f->clear_tiles();for(int y=0;y<2;y++)for(int x=0;x<3;x++){rng=rng*1664525u+1013904223u;auto&cell=f->tile(8+x,8+y);cell.flags=(rng&1?tile_t::flag_unbuildable:0)|(rng&2?tile_t::flag_occupied:0)|(rng&4?tile_t::flag_has_creep:0);cell.visible=(rng>>4)&1;cell.explored=(rng>>5)&1;}f->query(t);}
 f->clear_tiles();mask157(f->query(t,30,8),{2,5});mask157(f->query(t,8,31),{3,4,5});
 auto outside=f->query(t,-1,8);need157(outside.all_bad,"Off-map origin did not reject entire placement");
 std::cout<<"PASS per-cell terrain, occupancy, creep, explored/fog masks, combinations and map edges\n";
}
static void movers157(){
 auto f=std::make_unique<Fixture157>();auto*t=f->type();auto*m=f->spawn(U::Terran_Marine,{304,272},unit_type_t::flag_can_move,1);m->status_flags|=unit_t::status_flag_can_move;
 f->ui->mouse_x=301;f->ui->mouse_y=277;mask157(f->query(t),{1});
 f->move(m,{336,304});mask157(f->query(t),{5});++movement157;
 f->move(m,{500,500});mask157(f->query(t),{});++movement157;
 f->move(m,{288,272});mask157(f->query(t),{0,1});++movement157;
 need157(f->ui->mouse_x==301&&f->ui->mouse_y==277,"Blocker test moved cursor");
 m->status_flags|=unit_t::status_flag_flying;mask157(f->query(t),{});m->status_flags&=~unit_t::status_flag_flying;
 m->status_flags|=unit_t::status_flag_cloaked|unit_t::status_flag_requires_detector;m->detected_flags=0;mask157(f->query(t),{});
 m->detected_flags=1;mask157(f->query(t),{0,1});m->status_flags&=~(unit_t::status_flag_cloaked|unit_t::status_flag_requires_detector);
 f->tile(8,8).visible=f->tile(9,8).visible=1;mask157(f->query(t),{});f->clear_tiles();
 // Add-ons deliberately ignore movable units; the parent's landing footprint
 // does not. This is the existing simulation rule, not a preview exception.
 auto*a=f->type(U::Terran_Machine_Shop,96,64,unit_type_t::flag_building|unit_type_t::flag_addon);mask157(f->query(a),{});
 m->status_flags&=~unit_t::status_flag_can_move;mask157(f->query(a),{0,1});
 f->move(m,{500,500});f->move(f->builder,{304,272});mask157(f->query(t),{});
 auto*swarm=f->spawn(U::Spell_Dark_Swarm,{304,272});mask157(f->query(t),{});f->ui->unit_finder_remove(swarm);
 auto*web=f->spawn(U::Spell_Disruption_Web,{304,272});mask157(f->query(t),{});f->ui->unit_finder_remove(web);
 std::cout<<"PASS fixed-cursor moving blockers, overlapping cells, flying/cloaked/fog exclusions, add-on rules and builder exclusion\n";
}
static void special157(){
 auto f=std::make_unique<Fixture157>();auto*t=f->type(U::Zerg_Spawning_Pool,96,64,unit_type_t::flag_building|unit_type_t::flag_requires_creep);t->group_flags=GroupFlags::Zerg;
 for(int y=8;y<10;y++)for(int x=8;x<11;x++)f->tile(x,y).flags=tile_t::flag_has_creep;
 mask157(f->query(t),{});f->tile(10,9).flags=0;mask157(f->query(t),{5});f->tile(10,9).visible=1;mask157(f->query(t),{});f->clear_tiles();
 t=f->type(U::Protoss_Gateway,96,64,unit_type_t::flag_building|unit_type_t::flag_requires_psionic_matrix);t->group_flags=GroupFlags::Protoss;
 need157(!f->query(t).any_clear(),"Unpowered gateway has clear cells");auto*p=f->spawn(U::Protoss_Pylon,{304,288},unit_type_t::flag_building);bw_insert_list(f->st.psionic_matrix_units,*p);f->ui->unit_finder_remove(p);mask157(f->query(t),{});
 t=f->type();f->game.regions.regions.resize(2);f->game.regions.regions[0].group_index=0;f->game.regions.regions[1].group_index=1;f->game.regions.tile_region_index[8*256+8]=1;f->builder->pathing_flags=1;
 need157(!f->query(t).any_clear(),"Unreachable site has clear cells");f->builder->pathing_flags=0;
 // Occupied tiles under the selected grounded parent do not block rebuilding
 // the parent footprint; cells outside its own footprint remain blocked.
 f->builder->status_flags|=unit_t::status_flag_grounded_building;f->move(f->builder,{272,272});f->tile(8,8).flags=tile_t::flag_occupied;mask157(f->query(t),{});f->tile(9,8).flags=tile_t::flag_occupied;mask157(f->query(t),{1});f->clear_tiles();
 f->builder->status_flags&=~unit_t::status_flag_grounded_building;f->builder->status_flags|=unit_t::status_flag_flying;f->tile(8,8).flags=tile_t::flag_occupied;mask157(f->query(t),{0});
 std::cout<<"PASS creep coverage, psi field, reachability and grounded/flying landing occupancy\n";
}
static void gasAndDepot157(){
 auto f=std::make_unique<Fixture157>();auto*t=f->type(U::Terran_Command_Center,96,64,unit_type_t::flag_building|unit_type_t::flag_resource_depot);
 auto*r=f->spawn(U::Resource_Mineral_Field,{404,272},unit_type_t::flag_resource,11);
 auto m=f->query(t);need157(m.any_blocked()&&m.any_clear(),"Resource exclusion should block part of depot footprint");
 f->move(r,{600,600});mask157(f->query(t),{});
 auto*gasType=f->type(U::Resource_Vespene_Geyser,128,64,unit_type_t::flag_building|unit_type_t::flag_resource);
 auto*g=f->spawn(U::Resource_Vespene_Geyser,{320,288},unit_type_t::flag_building|unit_type_t::flag_resource,11);g->status_flags|=unit_t::status_flag_grounded_building;
 for(auto id:{U::Terran_Refinery,U::Protoss_Assimilator,U::Zerg_Extractor}){
  t=f->type(id,128,64);mask157(f->query(t),{});need157(!f->query(t,12,8).any_clear(),"Refinery without geyser was not fully blocked");
  f->tile(8,8).explored=1;mask157(f->query(t),{0});f->clear_tiles();
  for(int y=8;y<10;y++)for(int x=12;x<16;x++)f->tile(x,y).visible=1;
  mask157(f->query(t,12,8),{});f->clear_tiles();
 }
 (void)gasType;
 std::cout<<"PASS partial resource spacing and three refinery types, visible geyser/explored/fog rules\n";
}
struct Sink157:hd::SceneSink {
 std::vector<bool> retired;size_t size=0;
 bool begin(uint8_t*,size_t p,int,int h,int,const uint8_t*,bool)override{size=p*h;retired.assign(size,false);return true;}
 void retire(size_t offset,size_t count)override{need157(offset+count<=size,"HD retire outside observed plane");for(size_t i=offset;i<offset+count;i++)retired[i]=true;}
 void underlay(size_t,size_t)override{}
 bool draw(const hd::Pose&,int,int,bool,const uint8_t*,bool,const hd::DrawOptions&,const hd::LightingFrame*)override{return false;}
 void begin_fog()override{}void fog(int,int,unsigned)override{}void end_fog(const uint8_t*)override{}void flush()override{}
 bool sync_indexed(int,int,int,int,const hd::Palette&)override{return false;}
 void rgba_rect(int,int,int,int,uint32_t)override{}
};
static void raster157(const char* output){
 auto f=std::make_unique<Fixture157>();auto*t=f->type();f->tile(9,8).flags=tile_t::flag_unbuildable;auto tiles=f->query(t);f->ui->place_ok_color=90;f->ui->place_bad_color=180;
 for(int k=5;k<=6;k++) {auto& lut=f->ui->tileset_img.light_pcx[k].data;lut.resize(256);for(int i=0;i<256;i++)lut[i]=uint8_t((k==5?128:64)+(i%16));}
 constexpr int w=150,h=100,pitch=167,guard=64;f->ui->screen_width=w;f->ui->screen_height=h;
 std::vector<uint8_t> data(guard+pitch*h+guard,7);uint8_t*base=data.data()+guard;
 auto run=[&](xy camera,bool sinkEnabled){
  f->ui->screen_pos=camera;std::fill(data.begin(),data.end(),7);
  for(int y=0;y<h;y++)for(int x=0;x<w;x++)base[y*pitch+x]=uint8_t((x*3+y*5)%64);
  const auto source=data;const auto before=f->snapshot();
  Sink157 sink;hd::DetailPlane plane;uint8_t palette[1024]{};
  if(sinkEnabled){hd::SceneScope scene(&sink);need157(plane.begin(true,base,pitch,w,h,h,palette),"Observer did not begin");hd::ObserveFrame observed(&plane);f->ui->draw_placement_tiles156(tiles,8,8,base,pitch);}
  else f->ui->draw_placement_tiles156(tiles,8,8,base,pitch);
  need157(before==f->snapshot(),"Overlay raster changed simulation state");
  for(int i=0;i<guard;i++)need157(data[i]==7&&data[guard+pitch*h+i]==7,"Overlay wrote beyond framebuffer guards");
  unsigned red=0,green=0;for(int y=0;y<h;y++)for(int x=0;x<pitch;x++){
   uint8_t v=base[y*pitch+x];if(x>=w){need157(v==7,"Overlay wrote into row padding");continue;}
   int mx=x+camera.x-256,my=y+camera.y-256;bool inside=mx>=0&&mx<96&&my>=0&&my<64;
   const auto prior=source[guard+y*pitch+x];
   if(!inside)need157(v==prior,"Overlay wrote outside footprint");
   else {
    const bool bad=mx>=32&&mx<64&&my>=0&&my<32;
    need157(v==uint8_t((bad?128:64)+(prior%16)),"Fill does not use original remap at every pixel (border, gap or hatch)");
    if(bad)++red;else ++green;
    if(sinkEnabled)need157(sink.retired[y*pitch+x],"Palette remap left stale HD coverage");
   }
  }
  if(camera==xy(244,244))need157(red==1024&&green==5120,"Partial fill is not exactly one red and five green cells");
  ++rasters157;
 };
 for(auto camera:{xy(244,244),xy(267,267),xy(178,220),xy(500,500),xy(100,100)}){run(camera,false);run(camera,true);}
 run({244,244},false);
 // Synthetic underlay with shade-preserving remaps; no original art included.
 std::ofstream image(output,std::ios::binary);image<<"P6\n"<<w<<" "<<h<<"\n255\n";for(int y=0;y<h;y++)for(int x=0;x<w;x++){uint8_t v=base[y*pitch+x];char rgb[3];if(v>=128){rgb[0]=char(160+(v-128)*5);rgb[1]=rgb[2]=char((v-128)*5);}else if(v>=64){rgb[1]=char(160+(v-64)*5);rgb[0]=rgb[2]=char((v-64)*5);}else{rgb[0]=rgb[1]=rgb[2]=char(v*4);}image.write(rgb,3);}
 std::cout<<"PASS full touching red/green fills, original remaps, no outlines/hatching, clipped footprints and indexed/GPU retirement\n";
}

static unsigned callbackCases157=0;
static void callback157() {
 for(int mode=0;mode<3;mode++) {
  auto f=std::make_unique<Fixture157>();auto& ui=*f->ui;
  constexpr int w=640,h=480,pitch=653;std::vector<uint8_t> frame(pitch*h,7);
  ui.screen_width=w;ui.screen_height=h;ui.screen_pos={0,0};ui.mouse_x=464;ui.mouse_y=96;
  ui.show_order_lines=false;ui.place_ok_color=90;ui.place_bad_color=180;
  ui.ghost_ok.assign(256,20);ui.ghost_bad.assign(256,30);
  for(int k=5;k<=6;k++)ui.tileset_img.light_pcx[k].data.assign(256,k==5?128:64);
  // Zero-height building art isolates the grid/guide pixels. The real callback
  // and real ghost function still run; a one-pixel cursor checks draw ordering.
  f->grp.frames[0].size={0,0};f->imageType.id=ImageTypes(0);f->spriteType.image=&f->imageType;
  flingy_type_t flingy{};flingy.sprite=&f->spriteType;f->global.image_grp.resize(1);f->global.image_grp[0]=&f->grp;
  ui.cur.loaded=true;ui.cur.ok=true;ui.cur.arrow.width=ui.cur.arrow.height=0;ui.cur.arrow.frames.resize(1);
  auto& arrow=ui.cur.arrow.frames[0];arrow.offset={0,0};arrow.size={1,1};arrow.line_data_offset={0};arrow.data_container={0x41,23};
  const bool addon=mode==1,normal=mode==2;
  unit_type_t* type;
  if(addon) {
   type=f->type(U::Terran_Factory,128,96);f->builder->unit_type=type;f->builder->status_flags|=unit_t::status_flag_flying;ui.pending_land=true;
   auto* target=f->spawn(U::Terran_Machine_Shop,{416,320},unit_type_t::flag_building|unit_type_t::flag_addon,11);
   auto* tt=f->type(U::Terran_Machine_Shop,64,64,unit_type_t::flag_building|unit_type_t::flag_addon);tt->addon_position={128,32};
   target->status_flags|=unit_t::status_flag_grounded_building;bw_insert_list(f->st.visible_units,*target);
  } else {
   type=f->type(normal?U::Terran_Supply_Depot:U::Terran_Refinery,128,64);
   auto* target=f->spawn(U::Resource_Vespene_Geyser,{320,288},unit_type_t::flag_building|unit_type_t::flag_resource,11);
   f->type(U::Resource_Vespene_Geyser,128,64,unit_type_t::flag_building|unit_type_t::flag_resource);
   target->status_flags|=unit_t::status_flag_grounded_building;bw_insert_list(f->st.visible_units,*target);
  }
  type->flingy=&flingy;ui.pending_build=type;
  int tx,ty;ui.placement_tile(ui.screen_to_map(ui.mouse_x,ui.mouse_y),tx,ty);
  const auto mask=ui.placement_tiles156(f->builder,type,tx,ty);
  const auto before=f->snapshot();ui.draw_callback(frame.data(),pitch);
  need157(f->snapshot()==before,"Actual draw callback changed simulation/outgoing orders");
  const int left=tx*32,top=ty*32,aw=type->placement_size.x,ah=type->placement_size.y;
  for(int y=0;y<h;y++)for(int x=0;x<pitch;x++) {
   uint8_t expected=7;
   if(x<w&&x>=left&&x<left+aw&&y>=top&&y<top+ah)expected=mask.blocked_at((x-left)/32,(y-top)/32)?128:64;
   if(!normal&&x>=256&&x<256+aw&&y>=256&&y<256+ah&&(x==256||x==256+aw-1||y==256||y==256+ah-1))expected=90;
   if(x==ui.mouse_x&&y==ui.mouse_y)expected=23;
   need157(frame[size_t(y)*pitch+x]==expected,"Actual callback changed guide outline, filled normal border/interior, cursor or padding");
  }
  ++callbackCases157;
 }
 std::cout<<"PASS actual callback keeps geyser/add-on anchor outlines, fills normal footprint edge-to-edge and draws cursor above tint\n";
}

int main(int argc,char**argv){try{
 terrain157();movers157();special157();gasAndDepot157();raster157(argc>1?argv[1]:"placement157.ppm");callback157();
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks157<<",\"queryCases\":"<<queries157<<",\"rasterCases\":"<<rasters157<<",\"fixedCursorMoves\":"<<movement157<<",\"callbackCases\":"<<callbackCases157<<"}\n";
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
