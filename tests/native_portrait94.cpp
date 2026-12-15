// Real camera-command regressions. Requires caller-owned original archives.
#define main controls80_main
#include "native_controls80.cpp"
#undef main
#include <fstream>
#include <filesystem>

static int checks94=0;
static void check94(bool pass,const char* why){++checks94;require(pass,why);}
static void click94(unit_t* unit) {
 auto selection=g_ui->current_selection;
 auto outgoing=g_ui->outgoing;
 bool recording=g_ui->rep_on;
 auto checksum=sim_checksum(g_ui->st);
 int id=value_query(40,0);
 check94(unit&&id==int(g_ui->get_unit_id(unit).raw_value),"Portrait identity differs from displayed primary unit");
 g_ui->center_on(unit->sprite->position);auto expected=g_ui->screen_pos;
 g_ui->screen_pos={0,0};command(36,id,0,0,0);
 check94(g_ui->screen_pos==expected,"Portrait command does not center/clamp using visible world height");
 check94(g_ui->current_selection==selection,"Portrait camera action changes selection");
 check94(g_ui->outgoing==outgoing,"Portrait camera action issues simulation/network commands");
 check94(g_ui->rep_on==recording,"Portrait camera action disables replay recording");
 check94(sim_checksum(g_ui->st)==checksum,"Portrait camera action changes simulation");
}
static void reject94(int stale) {
 g_ui->screen_pos={123,234};auto before=g_ui->screen_pos;
 command(36,stale,0,0,0);
 check94(g_ui->screen_pos==before,"Stale/ineligible portrait press moved the camera");
}
int main(int argc,char**argv) {
 try {
  require(argc==4,"Usage: native-portrait94 CORE_DIR STARCRAFT_MPQ OUTPUT_DIR");
  std::string core=argv[1],out=argv[3];std::filesystem::create_directories(out);
  open_archive(0,core+"/STARDAT.MPQ");open_archive(1,core+"/BROODAT.MPQ");open_archive(2,core+"/patch_rt.mpq");
  setup(argv[2]);g_ui->fog_player=-1;
  auto* base=units(U::Zerg_Hatchery,g_ui->my_player).front();
  auto* unit=room(U::Zerg_Hydralisk,g_ui->my_player,base->position+xy(600,300));
  auto* other=room(U::Zerg_Hydralisk,g_ui->my_player,base->position+xy(800,600));
  select(unit);int id=value_query(40,0);
  for(double zoom:{.5,1.,1.5,2.,3.})for(int width:{640,1000,1600}) {
   openbw_resize(int(width/zoom),int(480/zoom));openbw_set_view_scale(zoom);
   command(21,int((480-376)/zoom),0,0,0);click94(unit);
  }
  // The primary portrait is not the midpoint of a group.
  g_ui->current_selection_add(other);g_ui->on_selection(false);click94(unit);
  select(other);reject94(id);click94(other);
  // The single-larva preference can change the portrait without changing the
  // first wireframe. This must still center on the actual displayed unit.
  auto larvae=units(U::Zerg_Larva,g_ui->my_player);check94(!larvae.empty(),"Fixture has no larva");
  select(unit);g_ui->current_selection_add(larvae.front());g_ui->single_larva_morph=true;
  click94(larvae.front());reject94(id);g_ui->single_larva_morph=false;
  // Camera navigation is local and usable during pause, multiplayer and replay.
  select(unit);g_ui->paused=true;click94(unit);g_ui->paused=false;
  net_active=true;auto networkHash=net_hash();click94(unit);check94(net_hash()==networkHash,"Camera click changes peer hash");net_active=false;
  native_replay::active=true;click94(unit);native_replay::active=false;
  // A selected visible opponent can be inspected; moving into fog invalidates it.
  auto* enemy=room(U::Terran_Marine,1,base->position+xy(500,600));
  select(enemy);click94(enemy);int enemyId=value_query(40,0);
  g_ui->fog_player=g_ui->my_player;enemy->sprite->visibility_flags=0;
  check94(value_query(40,0)==-1,"Fog-hidden portrait still has a camera target");reject94(enemyId);g_ui->fog_player=-1;
  auto* neutral=room(U::Terran_Marine,11,base->position+xy(650,500));
  select(neutral);click94(neutral);
  select(unit);unit->status_flags|=unit_t::status_flag_loaded;
  check94(value_query(40,0)==-1,"Loaded unit still has a portrait camera target");reject94(id);
  unit->status_flags&=~unit_t::status_flag_loaded;
  g_ui->kill_unit(unit);check94(value_query(40,0)==-1,"Dying unit still has a portrait camera target");reject94(id);
  g_ui->current_selection_clear();check94(value_query(40,0)==-1,"Empty selection has a portrait camera target");reject94(id);reject94(-1);
  // Save/load replaces all pointers; restored generation IDs remain valid.
  select(other);auto otherId=g_ui->get_unit_id(other);auto saved=save_game();restore_game(saved);
  other=g_ui->get_unit(otherId);check94(other!=nullptr,"Restored fixture unit absent");select(other);click94(other);
  // Persist a real native HUD snapshot for the production Java hit/render test.
  openbw_resize(640,480);command(21,104,0,0,0);g_ui->fog_player=-1;openbw_render(0);
  for(int query:{0,1,2,3,4,14})std::ofstream(out+"/portrait-text-"+std::to_string(query)+".txt")<<text_query(query);
  std::ofstream values(out+"/portrait-values.tsv");for(int query=0;query<=40;++query)values<<query<<'\t'<<value_query(query,0)<<'\n';
  int box=openbw_wire_box();std::ofstream wire(out+"/portrait-wire.rgba",std::ios::binary);
  wire.write(reinterpret_cast<const char*>(g_ui->render_wireframe(0)),box*box*4);
  std::ofstream world(out+"/portrait.ppm",std::ios::binary);world<<"P6\n640 480\n255\n";
  const auto* pixels=openbw_framebuffer();for(int i=0;i<640*480;++i)world.write(reinterpret_cast<const char*>(pixels+i*4),3);
  std::cout<<"PASS "<<checks94<<" native portrait checks: 5 zooms, 3 widths, primary/mixed larva selection, generation identity, pause, peer hash, replay, enemy/neutral inspection, fog, loaded/dead/empty selection, save restore\n";
  close_game();return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
