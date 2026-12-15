// Production placement rules and overlay writes with explicitly synthetic state.
#include "native_fixture.h"
#include <fstream>
using U=UnitTypes;
namespace hd=stardroid::remastered::live;
static unsigned checks158=0,queries158=0,rasters158=0,movement158=0;
static void need158(bool value,const std::string& reason){++checks158;if(!value)throw std::runtime_error(reason);}
static uint64_t hash158(const void* p,size_t n,uint64_t h=1469598103934665603ull){for(auto*b=static_cast<const unsigned char*>(p);n--;){h^=*b++;h*=1099511628211ull;}return h;}
struct Fixture158:Fixture {
 std::vector<unit_t*> tracked;
 unit_t* builder;
 const int tx=8,ty=8;
 Fixture158(){ui->my_player=0;ui->fog_player=0;builder=spawn(U::Terran_SCV,{64,64},unit_type_t::flag_worker);select(builder);clear_tiles();ui->eud96_stat_raw96={0,0};st.eud95.stat_text_pointer96=ui->eud96_stat_base96;ui->tileset_img.wpe.resize(1024);for(int i=0;i<256;i++){int k=i%64;ui->tileset_img.wpe[i*4]=i>=128&&i<192?255:k*4;ui->tileset_img.wpe[i*4+1]=i>=64&&i<128?255:k*4;ui->tileset_img.wpe[i*4+2]=i>=192?255:k*4;ui->tileset_img.wpe[i*4+3]=255;}}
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
  uint64_t h=hash158(&st,sizeof st);h=hash158(st.tiles.data(),st.tiles.size()*sizeof(tile_t),h);
  h=hash158(st.unit_finder_x.data(),st.unit_finder_x.size()*sizeof(st.unit_finder_x[0]),h);
  h=hash158(st.unit_finder_y.data(),st.unit_finder_y.size()*sizeof(st.unit_finder_y[0]),h);
  for(auto*u:tracked){h=hash158(u,sizeof *u,h);h=hash158(u->sprite,sizeof *u->sprite,h);}
  h=hash158(ui->outgoing.data(),ui->outgoing.size(),h);return h;
 }
 play_ui::PlacementTiles156 query(const unit_type_t*t,int x=8,int y=8,bool compare=true){
  const auto before=snapshot();const auto commands=ui->outgoing;auto result=ui->placement_tiles156(builder,t,x,y);++queries158;
  need158(snapshot()==before&&commands==ui->outgoing,"Preview query changed simulation or outgoing commands");
  if(compare){xy center(x*32+t->placement_size.x/2,y*32+t->placement_size.y/2);bool allowed=ui->can_place_building(builder,0,t,center,false,false);need158(result.any_blocked()==!allowed,"Preview disagrees with authoritative placement validator");}
  return result;
 }
};
// Independent color oracle: nearest palette color to the quarter-strength blend between
// the original source and authored red/green PCX destination.
static uint8_t quarterTint197(const play_ui& ui,int source,bool bad) {
 const auto& w=ui.tileset_img.wpe;const auto& map=ui.tileset_img.light_pcx[bad?5:6].data;
 auto nearest=[&](int r,int g,int b){int best=0,distance=1000000000;for(int i=0;i<256;i++){int dr=w[i*4]-r,dg=w[i*4+1]-g,db=w[i*4+2]-b;int d=dr*dr+dg*dg+db*db;if(d<distance){distance=d;best=i;}}return best;};
 int target=map.size()>=256?map[source]:nearest((w[source*4]*45+(bad?235:20)*55)/100,(w[source*4+1]*45+(bad?40:235)*55)/100,(w[source*4+2]*45+(bad?40:60)*55)/100);
 return uint8_t(nearest((3*w[source*4]+w[target*4]+2)/4,(3*w[source*4+1]+w[target*4+1]+2)/4,(3*w[source*4+2]+w[target*4+2]+2)/4));
}
static void mask158(const play_ui::PlacementTiles156&m,std::initializer_list<int> bad){
 std::set<int> expected(bad);for(int y=0;y<m.height;y++)for(int x=0;x<m.width;x++)need158(m.blocked_at(x,y)==bool(expected.count(y*m.width+x)),"Wrong blocked cell "+std::to_string(x)+","+std::to_string(y));
 need158(m.any_blocked()==!expected.empty(),"Wrong aggregate blocked flag");need158(m.any_clear()==(expected.size()<size_t(m.width*m.height)),"Wrong aggregate clear flag");
}
static void terrain158(){
 auto f=std::make_unique<Fixture158>();auto*t=f->type();mask158(f->query(t),{});
 for(int bit:{tile_t::flag_unbuildable,tile_t::flag_partially_walkable,tile_t::flag_occupied,tile_t::flag_has_creep}){f->tile(9,8).flags=bit;mask158(f->query(t),{1});f->clear_tiles();}
 f->tile(8,9).explored=1;mask158(f->query(t),{3});f->clear_tiles();
 f->tile(9,8).flags=tile_t::flag_unbuildable|tile_t::flag_occupied;f->tile(9,8).visible=1;mask158(f->query(t),{});f->clear_tiles();
 f->tile(9,8).flags=tile_t::flag_unbuildable|tile_t::flag_unk4;mask158(f->query(t),{});f->clear_tiles();
 // A deterministic combination matrix verifies all cells rather than only the
 // first error found by the authoritative boolean validator.
 uint32_t rng=19;for(int n=0;n<96;n++){f->clear_tiles();for(int y=0;y<2;y++)for(int x=0;x<3;x++){rng=rng*1664525u+1013904223u;auto&cell=f->tile(8+x,8+y);cell.flags=(rng&1?tile_t::flag_unbuildable:0)|(rng&2?tile_t::flag_occupied:0)|(rng&4?tile_t::flag_has_creep:0);cell.visible=(rng>>4)&1;cell.explored=(rng>>5)&1;}f->query(t);}
 f->clear_tiles();mask158(f->query(t,30,8),{2,5});mask158(f->query(t,8,31),{3,4,5});
 auto outside=f->query(t,-1,8);need158(outside.all_bad,"Off-map origin did not reject entire placement");
 std::cout<<"PASS per-cell terrain, occupancy, creep, explored/fog masks, combinations and map edges\n";
}
static void movers158(){
 auto f=std::make_unique<Fixture158>();auto*t=f->type();auto*m=f->spawn(U::Terran_Marine,{304,272},unit_type_t::flag_can_move,1);m->status_flags|=unit_t::status_flag_can_move;
 f->ui->mouse_x=301;f->ui->mouse_y=277;mask158(f->query(t),{1});
 f->move(m,{336,304});mask158(f->query(t),{5});++movement158;
 f->move(m,{500,500});mask158(f->query(t),{});++movement158;
 f->move(m,{288,272});mask158(f->query(t),{0,1});++movement158;
 need158(f->ui->mouse_x==301&&f->ui->mouse_y==277,"Blocker test moved cursor");
 m->status_flags|=unit_t::status_flag_flying;mask158(f->query(t),{});m->status_flags&=~unit_t::status_flag_flying;
 m->status_flags|=unit_t::status_flag_cloaked|unit_t::status_flag_requires_detector;m->detected_flags=0;mask158(f->query(t),{});
 m->detected_flags=1;mask158(f->query(t),{0,1});m->status_flags&=~(unit_t::status_flag_cloaked|unit_t::status_flag_requires_detector);
 f->tile(8,8).visible=f->tile(9,8).visible=1;mask158(f->query(t),{});f->clear_tiles();
 // Add-ons deliberately ignore movable units; the parent's landing footprint
 // does not. This is the existing simulation rule, not a preview exception.
 auto*a=f->type(U::Terran_Machine_Shop,96,64,unit_type_t::flag_building|unit_type_t::flag_addon);mask158(f->query(a),{});
 m->status_flags&=~unit_t::status_flag_can_move;mask158(f->query(a),{0,1});
 f->move(m,{500,500});f->move(f->builder,{304,272});mask158(f->query(t),{});
 auto*swarm=f->spawn(U::Spell_Dark_Swarm,{304,272});mask158(f->query(t),{});f->ui->unit_finder_remove(swarm);
 auto*web=f->spawn(U::Spell_Disruption_Web,{304,272});mask158(f->query(t),{});f->ui->unit_finder_remove(web);
 std::cout<<"PASS fixed-cursor moving blockers, overlapping cells, flying/cloaked/fog exclusions, add-on rules and builder exclusion\n";
}
static void special158(){
 auto f=std::make_unique<Fixture158>();auto*t=f->type(U::Zerg_Spawning_Pool,96,64,unit_type_t::flag_building|unit_type_t::flag_requires_creep);t->group_flags=GroupFlags::Zerg;
 for(int y=8;y<10;y++)for(int x=8;x<11;x++)f->tile(x,y).flags=tile_t::flag_has_creep;
 mask158(f->query(t),{});f->tile(10,9).flags=0;mask158(f->query(t),{5});f->tile(10,9).visible=1;mask158(f->query(t),{});f->clear_tiles();
 t=f->type(U::Protoss_Gateway,96,64,unit_type_t::flag_building|unit_type_t::flag_requires_psionic_matrix);t->group_flags=GroupFlags::Protoss;
 need158(!f->query(t).any_clear(),"Unpowered gateway has clear cells");auto*p=f->spawn(U::Protoss_Pylon,{304,288},unit_type_t::flag_building);bw_insert_list(f->st.psionic_matrix_units,*p);f->ui->unit_finder_remove(p);mask158(f->query(t),{});
 t=f->type();f->game.regions.regions.resize(2);f->game.regions.regions[0].group_index=0;f->game.regions.regions[1].group_index=1;f->game.regions.tile_region_index[8*256+8]=1;f->builder->pathing_flags=1;
 need158(!f->query(t).any_clear(),"Unreachable site has clear cells");f->builder->pathing_flags=0;
 // Occupied tiles under the selected grounded parent do not block rebuilding
 // the parent footprint; cells outside its own footprint remain blocked.
 f->builder->status_flags|=unit_t::status_flag_grounded_building;f->move(f->builder,{272,272});f->tile(8,8).flags=tile_t::flag_occupied;mask158(f->query(t),{});f->tile(9,8).flags=tile_t::flag_occupied;mask158(f->query(t),{1});f->clear_tiles();
 f->builder->status_flags&=~unit_t::status_flag_grounded_building;f->builder->status_flags|=unit_t::status_flag_flying;f->tile(8,8).flags=tile_t::flag_occupied;mask158(f->query(t),{0});
 std::cout<<"PASS creep coverage, psi field, reachability and grounded/flying landing occupancy\n";
}
static void gasAndDepot158(){
 auto f=std::make_unique<Fixture158>();auto*t=f->type(U::Terran_Command_Center,96,64,unit_type_t::flag_building|unit_type_t::flag_resource_depot);
 auto*r=f->spawn(U::Resource_Mineral_Field,{404,272},unit_type_t::flag_resource,11);
 auto m=f->query(t);need158(m.any_blocked()&&m.any_clear(),"Resource exclusion should block part of depot footprint");
 f->move(r,{600,600});mask158(f->query(t),{});
 auto*gasType=f->type(U::Resource_Vespene_Geyser,128,64,unit_type_t::flag_building|unit_type_t::flag_resource);
 auto*g=f->spawn(U::Resource_Vespene_Geyser,{320,288},unit_type_t::flag_building|unit_type_t::flag_resource,11);g->status_flags|=unit_t::status_flag_grounded_building;
 for(auto id:{U::Terran_Refinery,U::Protoss_Assimilator,U::Zerg_Extractor}){
  t=f->type(id,128,64);mask158(f->query(t),{});need158(!f->query(t,12,8).any_clear(),"Refinery without geyser was not fully blocked");
  f->tile(8,8).explored=1;mask158(f->query(t),{0});f->clear_tiles();
  for(int y=8;y<10;y++)for(int x=12;x<16;x++)f->tile(x,y).visible=1;
  need158(!f->query(t,12,8,false).any_clear(),"An unknown fogged tile cannot supply a geyser");f->clear_tiles();
 }
 (void)gasType;
 std::cout<<"PASS partial resource spacing and three refinery types, visible geyser/explored/fog rules\n";
}
struct Sink158:hd::SceneSink {
 std::vector<bool> retired;size_t size=0;
 bool begin(uint8_t*,size_t p,int,int h,int,const uint8_t*,bool)override{size=p*h;retired.assign(size,false);return true;}
 void retire(size_t offset,size_t count)override{need158(offset+count<=size,"HD retire outside observed plane");for(size_t i=offset;i<offset+count;i++)retired[i]=true;}
 void underlay(size_t,size_t)override{}
 bool draw(const hd::Pose&,int,int,bool,const uint8_t*,bool,const hd::DrawOptions&,const hd::LightingFrame*)override{return false;}
 void begin_fog()override{}void fog(int,int,unsigned)override{}void end_fog(const uint8_t*)override{}void flush()override{}
 bool sync_indexed(int,int,int,int,const hd::Palette&)override{return false;}
 void rgba_rect(int,int,int,int,uint32_t)override{}
};
static void raster158(const char* output){
 auto f=std::make_unique<Fixture158>();auto*t=f->type();f->tile(9,8).flags=tile_t::flag_unbuildable;auto tiles=f->query(t);f->ui->place_ok_color=90;f->ui->place_bad_color=180;
 for(int k=5;k<=6;k++) {auto& lut=f->ui->tileset_img.light_pcx[k].data;lut.resize(256);for(int i=0;i<256;i++)lut[i]=uint8_t((k==5?128:64)+(i%16));}
 constexpr int w=150,h=100,pitch=167,guard=64;f->ui->screen_width=w;f->ui->screen_height=h;
 std::vector<uint8_t> data(guard+pitch*h+guard,7);uint8_t*base=data.data()+guard;
 auto run=[&](xy camera,bool sinkEnabled){
  f->ui->screen_pos=camera;std::fill(data.begin(),data.end(),7);
  for(int y=0;y<h;y++)for(int x=0;x<w;x++)base[y*pitch+x]=uint8_t((x*3+y*5)%64);
  const auto source=data;const auto before=f->snapshot();
  Sink158 sink;hd::DetailPlane plane;uint8_t palette[1024]{};
  if(sinkEnabled){hd::SceneScope scene(&sink);need158(plane.begin(true,base,pitch,w,h,h,palette),"Observer did not begin");hd::ObserveFrame observed(&plane);f->ui->draw_placement_tiles156(tiles,8,8,base,pitch);}
  else f->ui->draw_placement_tiles156(tiles,8,8,base,pitch);
  need158(before==f->snapshot(),"Overlay raster changed simulation state");
  for(int i=0;i<guard;i++)need158(data[i]==7&&data[guard+pitch*h+i]==7,"Overlay wrote beyond framebuffer guards");
  unsigned red=0,green=0;for(int y=0;y<h;y++)for(int x=0;x<pitch;x++){
   uint8_t v=base[y*pitch+x];if(x>=w){need158(v==7,"Overlay wrote into row padding");continue;}
   int mx=x+camera.x-256,my=y+camera.y-256;bool inside=mx>=0&&mx<96&&my>=0&&my<64;
   const auto prior=source[guard+y*pitch+x];
   if(!inside)need158(v==prior,"Overlay wrote outside footprint");
   else {
    const bool bad=mx>=32&&mx<64&&my>=0&&my<32;
    need158(v==quarterTint197(*f->ui,prior,bad),"Fill does not preserve half of the authored wash at every pixel (border, gap or hatch)");
    if(bad)++red;else ++green;
    if(sinkEnabled)need158(sink.retired[y*pitch+x],"Palette remap left stale HD coverage");
   }
  }
  if(camera==xy(244,244))need158(red==1024&&green==5120,"Partial fill is not exactly one red and five green cells");
  ++rasters158;
 };
 for(auto camera:{xy(244,244),xy(267,267),xy(178,220),xy(500,500),xy(100,100)}){run(camera,false);run(camera,true);}
 run({244,244},false);
 // Synthetic underlay with shade-preserving remaps; no original art included.
 std::ofstream image(output,std::ios::binary);image<<"P6\n"<<w<<" "<<h<<"\n255\n";for(int y=0;y<h;y++)for(int x=0;x<w;x++){uint8_t v=base[y*pitch+x];image.write(reinterpret_cast<const char*>(f->ui->tileset_img.wpe.data()+v*4),3);}
 std::cout<<"PASS full touching red/green fills, quarter-strength authored remaps, no outlines/hatching, clipped footprints and indexed/GPU retirement\n";
}

static unsigned callbackCases158=0;
static void callback158() {
 for(int mode=0;mode<3;mode++) {
  auto f=std::make_unique<Fixture158>();auto& ui=*f->ui;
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
  need158(f->snapshot()==before,"Actual draw callback changed simulation/outgoing orders");
  const int left=tx*32,top=ty*32,aw=type->placement_size.x,ah=type->placement_size.y;
  for(int y=0;y<h;y++)for(int x=0;x<pitch;x++) {
   uint8_t expected=7;
   if(x<w&&x>=left&&x<left+aw&&y>=top&&y<top+ah)expected=quarterTint197(ui,7,mask.blocked_at((x-left)/32,(y-top)/32));
   if(!normal&&x>=256&&x<256+aw&&y>=256&&y<256+ah&&(x==256||x==256+aw-1||y==256||y==256+ah-1))expected=90;
   if(x==ui.mouse_x&&y==ui.mouse_y)expected=23;
   need158(frame[size_t(y)*pitch+x]==expected,"Actual callback changed guide outline, filled normal border/interior, cursor or padding");
  }
  // Moving over an opaque HUD control or off the framebuffer hides the overlay alone.
  const int originalX = ui.mouse_x;
  const int originalY = ui.mouse_y;
  ui.selection_occlusion113.push_back({{originalX - 1, originalY - 1}, {originalX + 1, originalY + 1}});
  for (xy pointer : {xy(originalX, originalY), xy(-1, -1), xy(w, h)}) {
   ui.mouse_x = pointer.x; ui.mouse_y = pointer.y;
   std::fill(frame.begin(), frame.end(), uint8_t(7));
   ui.draw_callback(frame.data(), pitch);
   need158(frame[size_t(top) * pitch + left] == 7, "Off-view placement ghost remained visible");
   need158(ui.pending_build == type && before == f->snapshot(), "Hiding preview cancelled placement");
  }
  ui.selection_occlusion113.clear();
  ui.mouse_x = originalX; ui.mouse_y = originalY;
  ui.draw_callback(frame.data(), pitch);
  need158(frame[size_t(top) * pitch + left] != 7, "On-view placement did not resume");
  ++callbackCases158;
 }
 std::cout<<"PASS actual callback keeps geyser/add-on anchor outlines, fills normal footprint edge-to-edge and draws cursor above tint\n";
}

// Exact release157 method retained only as a negative control, operating on the
// same actual engine state/selection and sprite hit testing as the candidate.
struct BaselinePlacement158 : RecordingUI {
 using RecordingUI::RecordingUI;
	void placement_tile(xy map_pos, int& tx, int& ty) {
		unit_t* g;
        int anchor_x, anchor_y;
        auto* builder = primary_selected();
		if (unit_is_refinery(pending_build) && (g = select_get_unit_at(map_pos)) &&
		    unit_is(g, UnitTypes::Resource_Vespene_Geyser)) {
			tx = (g->sprite->position.x - g->unit_type->placement_size.x / 2) / 32;
			ty = (g->sprite->position.y - g->unit_type->placement_size.y / 2) / 32;
		} else if (pending_land && (g = select_get_unit_at(map_pos))
            && placement_anchor136(g, builder, anchor_x, anchor_y)) {
            tx = anchor_x; ty = anchor_y;
        } else {
			tx = (map_pos.x - pending_build->placement_size.x / 2 + 16) / 32;   // +16 = round to nearest tile
			ty = (map_pos.y - pending_build->placement_size.y / 2 + 16) / 32;
		}
		if (tx < 0) tx = 0;
		if (ty < 0) ty = 0;
	}

};
static unsigned snapCases158=0,commandCases158=0,cacheCases158=0;
static xy commandTile158(const a_vector<uint8_t>& commands,int order) {
 bool found=false;xy site{-1,-1};for(size_t i=0;i+2<=commands.size();){size_t n=commands[i]|unsigned(commands[i+1])<<8;i+=2;need158(i+n<=commands.size(),"Truncated outgoing command");if(n&&commands[i]==12){need158(n==8&&commands[i+1]==order,"Wrong outgoing placement order");site={commands[i+2]|int(commands[i+3])<<8,commands[i+4]|int(commands[i+5])<<8};found=true;}i+=n;}
 need158(found,"Placement did not emit build command");++commandCases158;return site;
}
static void compareManual158(Fixture158& f,xy cursor,xy wanted,bool oldMustDiffer) {
 auto& ui=*f.ui;int x,y;ui.placement_tile(cursor,x,y);need158(xy(x,y)==wanted,"Placement no longer follows ordinary cursor tile rounding");
 game_player p;p.set_st(f.st);BaselinePlacement158 old(std::move(p),0,race_t::terran);old.screen_width=640;old.screen_height=480;old.current_selection=ui.current_selection;old.pending_build=ui.pending_build;old.pending_land=ui.pending_land;old.pending_addon=ui.pending_addon;
 int ox,oy;old.placement_tile(cursor,ox,oy);if(oldMustDiffer)need158(xy(ox,oy)!=wanted,"Baseline failed to reproduce unwanted snapping");else need158(xy(ox,oy)==wanted,"Non-anchor rounding changed");++snapCases158;
}
static void manualPlacement158() {
 for(auto id:{U::Terran_Refinery,U::Protoss_Assimilator,U::Zerg_Extractor}) {
  auto f=std::make_unique<Fixture158>();auto& ui=*f->ui;ui.screen_width=640;ui.screen_height=480;f->grp.width=128;f->grp.height=64;f->grp.frames[0].size={128,64};
  f->type(U::Resource_Vespene_Geyser,128,64,unit_type_t::flag_building|unit_type_t::flag_resource);auto* gas=f->spawn(U::Resource_Vespene_Geyser,{320,288},unit_type_t::flag_building|unit_type_t::flag_resource,11);gas->status_flags|=unit_t::status_flag_grounded_building;
  auto* type=f->type(id,128,64);type->group_flags=id==U::Protoss_Assimilator?GroupFlags::Protoss:id==U::Zerg_Extractor?GroupFlags::Zerg:GroupFlags::Terran;ui.pending_build=type;need158(ui.select_get_unit_at({352,288})==gas,"Fixture cursor does not hover actual geyser");compareManual158(*f,{352,288},{9,8},true);
  need158(!ui.placement_valid(352,288),"Off-center refinery unexpectedly accepted");ui.place_pending(352,288);need158(ui.outgoing.empty()&&ui.pending_build==type,"Rejected manual refinery site moved or committed");
  compareManual158(*f,{320,288},{8,8},false);need158(ui.placement_valid(320,288),"Centered manual refinery rejected");ui.place_pending(320,288);need158(commandTile158(ui.outgoing,int(kit_for(ui.unit_race(type)).build_order))==xy(8,8),"Refinery commit did not match preview coordinates");need158(!ui.pending_build,"Successful refinery did not clear preview");
 }
 const std::pair<U,U> pairs[]={{U::Terran_Command_Center,U::Terran_Comsat_Station},{U::Terran_Command_Center,U::Terran_Nuclear_Silo},{U::Terran_Factory,U::Terran_Machine_Shop},{U::Terran_Starport,U::Terran_Control_Tower},{U::Terran_Science_Facility,U::Terran_Covert_Ops},{U::Terran_Science_Facility,U::Terran_Physics_Lab}};
 for(auto pair:pairs) {
  auto f=std::make_unique<Fixture158>();auto& ui=*f->ui;ui.screen_width=640;ui.screen_height=480;f->grp.width=f->grp.height=64;f->grp.frames[0].size={64,64};
  auto* type=f->type(pair.first,128,96);f->builder->unit_type=type;f->builder->status_flags|=unit_t::status_flag_flying;ui.pending_build=type;ui.pending_land=true;
  auto* addonType=f->type(pair.second,64,64,unit_type_t::flag_building|unit_type_t::flag_addon);addonType->addon_position={128,32};auto* addon=f->spawn(pair.second,{416,320},unit_type_t::flag_building|unit_type_t::flag_addon,11);addon->status_flags|=unit_t::status_flag_grounded_building;
  need158(ui.select_get_unit_at({416,320})==addon,"Fixture does not hover detached addon");compareManual158(*f,{416,320},{11,9},true);
  for(int y=9;y<11;y++)for(int x=12;x<14;x++)f->tile(x,y).flags=tile_t::flag_occupied;
  need158(!ui.placement_valid(416,320),"Manual landing overlapping addon unexpectedly accepted");ui.place_pending(416,320);need158(ui.outgoing.empty()&&ui.pending_build==type,"Rejected manual landing snapped or committed");
  compareManual158(*f,{320,304},{8,8},false);need158(ui.placement_valid(320,304),"Aligned manual addon landing rejected");ui.place_pending(320,304);need158(commandTile158(ui.outgoing,int(Orders::BuildingLand))==xy(8,8),"Addon landing commit did not match manual coordinates");
  ui.pending_build=type;ui.pending_land=true;ui.outgoing.clear();ui.screen_pos={64,32};ui.view_scale=fp16::integer(2);const xy pointer{864,256};const xy world=ui.screen_to_map(pointer.x,pointer.y);int tx,ty;ui.placement_tile(world,tx,ty);need158(xy(tx,ty)==xy(14,4),"Zoomed/scrolled pointer rounding changed");
  // Use the actual scaled pointer in a viewport large enough for that coordinate.
  ui.screen_width=1024;need158(ui.placement_valid(pointer.x,pointer.y),"Manual free landing rejected");ui.place_pending(pointer.x,pointer.y);need158(commandTile158(ui.outgoing,int(Orders::BuildingLand))==xy(tx,ty),"Scrolled/zoomed landing committed elsewhere");
 }
 std::cout<<"PASS three refinery types and six addon types follow manual grid coordinates; old snapping reproduced; actual commits match preview\n";
}
static void tintCache158() {
 auto f=std::make_unique<Fixture158>();auto& ui=*f->ui;ui.screen_width=32;ui.screen_height=32;ui.screen_pos={0,0};play_ui::PlacementTiles156 mask;mask.width=mask.height=1;mask.blocked={0};
 for(int k:{5,6}){ui.tileset_img.light_pcx[k].data.resize(256);for(int i=0;i<256;i++)ui.tileset_img.light_pcx[k].data[i]=uint8_t((k==5?128:64)+i%64);}
 for(int state=0;state<6;state++) {
  if(state==2)ui.tileset_img.wpe[7*4]=255;
  if(state==3)ui.tileset_img.light_pcx[6].data[7]=192;
  if(state==4)ui.tileset_img.light_pcx[6].data.clear();
  if(state==5)ui.tileset_img.light_pcx[6].data.assign(256,100);
  std::vector<uint8_t> pixels(32*32,7);ui.draw_placement_tiles156(mask,0,0,pixels.data(),32);const auto expected=quarterTint197(ui,7,false);for(auto color:pixels)need158(color==expected,"Lighter tint cache did not update for palette/remap/presence change");++cacheCases158;
 }
 std::cout<<"PASS warm tint cache, palette change, remap change and present/missing/restored PCX\n";
}

int main(int argc,char**argv){try{
 terrain158();movers158();special158();gasAndDepot158();raster158(argc>1?argv[1]:"placement158.ppm");callback158();manualPlacement158();tintCache158();
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks158<<",\"queryCases\":"<<queries158<<",\"rasterCases\":"<<rasters158<<",\"fixedCursorMoves\":"<<movement158<<",\"callbackCases\":"<<callbackCases158<<",\"manualSiteCases\":"<<snapCases158<<",\"commandCases\":"<<commandCases158<<",\"cacheCases\":"<<cacheCases158<<"}\n";
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
