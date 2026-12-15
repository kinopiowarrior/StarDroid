// Compile this harness separately against delivered engine171 and candidate174.
// Both runs execute the real native runtime. Never synthesize an old engine flag.
#include STARDROID_COMPAT_RUNTIME
#include <fstream>
#include <filesystem>
#include <iostream>
#include <sstream>
using namespace bwgame;
static unsigned checks171=0;
static constexpr int end171=1850, save_frame171=900;
static void need171(bool value,const char* why) {
 ++checks171;
 if(!value)throw std::runtime_error(why);
}
static uint64_t digest171() {
 std::vector<uint8_t> bytes;
 native_save::Codec c(false,bytes,g_ui->st);
 // Compare the entire shared schema28 world, not a lossy handpicked projection.
 c.version=28;c.world();
 c.fields(g_ui->current_action_state.selection,g_ui->current_action_state.control_groups);
 if(g_campaign) {
  auto& a=*g_campaign;
  c.fields(a.units_paused,a.objectives,a.countdown_ms,a.timer_paused,
   a.deaths,a.scores,a.counted_deaths,a.switches,a.kills,a.towns,a.threads,a.spawned,a.ai_actions,
   a.ai_error,a.ai_trace,a.ai_clock,a.ai_random,a.defence_alerts,a.extra_towns,a.wide_placement,
   a.defence_lists96,a.defence_scripted97,a.defence_regions97,a.panic_blocks97,a.resource_guards97);
 }
 return native_save::hash(bytes);
}
struct Trace171 {int frame;uint64_t hash;unsigned sim,recovered,kind,address;uint64_t sync;};
static Trace171 point171() {
 need171(g_ui->st.eud_fields168,"168 capability lost in genuine171 continuation");
 need171(g_ui->st.eud_fields169,"169 capability lost in genuine171 continuation");
#ifdef STARDROID_COMPAT_CANDIDATE
 need171(g_ui->st.eud_fields171,"171 capability lost in genuine171 continuation");
#endif
 const auto& e=g_ui->st.eud95;
 bool old=net_active;net_active=true;auto sync=net_hash();net_active=old;
 return {g_ui->st.current_frame,digest171(),sim_checksum(g_ui->st),e.recovered109,
         e.last_recovery_kind109,e.last_recovery_address109,sync};
}
static void line171(std::ostream& out,const Trace171& t) {
 out<<t.frame<<' '<<t.hash<<' '<<t.sim<<' '<<t.recovered<<' '<<t.kind<<' '<<t.address<<' '<<t.sync<<'\n';
}
static std::vector<uint8_t> read171(const std::filesystem::path& path) {
 std::ifstream in(path,std::ios::binary);need171(bool(in),"Missing genuine legacy artifact");
 return {std::istreambuf_iterator<char>(in),{}};
}
static void write171(const std::filesystem::path& path,const std::vector<uint8_t>& bytes) {
 std::ofstream out(path,std::ios::binary);
 out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
 need171(bool(out),"Cannot write legacy artifact");
}
static void compare171(const Trace171& want,const char* where) {
 auto got=point171();
 if(got.frame!=want.frame||got.hash!=want.hash||got.sim!=want.sim||got.recovered!=want.recovered||
    got.kind!=want.kind||got.address!=want.address||got.sync!=want.sync) {
  std::cerr<<where<<" expected ";line171(std::cerr,want);
  std::cerr<<where<<" got ";line171(std::cerr,got);
  need171(false,"Genuine171 continuation/replay diverged");
 }
 ++checks171;
}
static void setup171(const std::filesystem::path& map,bool eud) {
 close_game();open_archive(3,map.string());
 int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true,nullptr,nullptr,0,0,24,0);
 need171(g_ui->game_st.eud_enabled95==eud,"Wrong EUD fixture mode");
}
static void input171(int frame) {
 if(frame!=0&&frame!=64)return;
 unit_t* mover=nullptr;
 for(auto* u:ptr(g_ui->st.player_units[0]))
  if(u->sprite&&!g_ui->ut_building(u)&&!g_ui->unit_dying(u)){mover=u;break;}
 need171(mover!=nullptr,"No movable fixture unit");
 uint32_t id=g_ui->get_unit_id(mover).raw_value;g_ui->cmds.select(&id,1);
 if(frame==0)g_ui->cmds.order(Orders::Move,mover->position+xy(96,64),0,false);
 else g_ui->cmds.queued(26,false);
}
static std::vector<Trace171> traces171(const std::filesystem::path& path) {
 std::ifstream in(path);need171(bool(in),"Missing legacy trace");
 std::vector<Trace171> rows;Trace171 row;
 while(in>>row.frame>>row.hash>>row.sim>>row.recovered>>row.kind>>row.address>>row.sync)rows.push_back(row);
 need171(rows.size()==end171+1,"Truncated legacy trace");
 return rows;
}
static void check_eud171(bool eud) {
 if(!eud)return;
 need171(g_campaign->deaths[0][126]>0&&g_ui->st.eud95.recovered109==0,
         "Genuine171 EUD session adapter was not exercised strictly");
 bool changed=false;
 using pool=std::decay_t<decltype(g_ui->st.units_container)>;
 for(size_t offset=0;offset<g_ui->st.units_container.size;++offset)
  if(g_ui->st.units_container.try_get(pool::index_for(offset))->eud_buttonset169==37)changed=true;
 need171(changed,"Genuine171 live buttonset operation was not exercised");
}
int main(int argc,char** argv) {try {
 std::cout.setf(std::ios::unitbuf);
 need171(argc==5,"Usage: native_compatibility174 export|self|verify CORE FIXTURES ARTIFACTS");
 std::string mode=argv[1],core=argv[2];std::filesystem::path maps=argv[3],out=argv[4];
 std::filesystem::create_directories(out);
 open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
 for(bool eud:{false,true}) {
  std::string label=eud?"eud":"ordinary";
  auto map=maps/("compatibility169-"+label+".scx");
  if(mode=="export" || mode=="self") {
   const unsigned expected_engine = mode=="self" ? 174 : 171;
   need171(native_replay::ENGINE==expected_engine,"Exporter must be the delivered real engine171");
   setup171(map,eud);std::vector<Trace171> trace;trace.push_back(point171());
   for(int frame=0;frame<end171;++frame) {
    input171(frame);native_step();need171(g_ui->st.current_frame==frame+1,"Legacy live game stopped early");
    trace.push_back(point171());
    if(frame+1==save_frame171) {
     auto save=save_game();need171(save[8]==28,"Exporter schema is not28");write171(out/(label+".sav"),save);
    }
   }
   check_eud171(eud);
   auto rep=native_replay::save();auto parsed=native_replay::parse(rep.data(),rep.size());
   need171(parsed.frames==end171&&parsed.rules.engine==expected_engine,"Wrong genuine171 replay duration/version");
   write171(out/(label+".rep"),rep);
   std::ofstream proof(out/(label+".trace"));for(auto& row:trace)line171(proof,row);
   need171(bool(proof),"Cannot write legacy trace");
   native_replay::open(rep.data(),rep.size());compare171(trace[0],"baseline replay start");
   for(int frame=1;frame<=end171;++frame){native_step();compare171(trace[frame],"baseline self-replay");}
   check_eud171(eud);
   need171(native_replay::checkpoints.size()>=3,"Baseline replay did not create cached checkpoints");
   for(int target:{900,0,1500,1750}) {
    native_replay::seek(target);while(native_replay::seeking)native_replay::pump_seek();
    compare171(trace[target],"baseline self-seek");
    int stop=std::min(end171,target+50);
    for(int frame=target+1;frame<=stop;++frame){native_step();compare171(trace[frame],"baseline post-seek continuation");}
   }
   setup171(map,eud);auto saved=read171(out/(label+".sav"));restore_game(saved);
   for(int frame=save_frame171;frame<=end171;++frame){compare171(trace[frame],"baseline self-save");if(frame<end171)native_step();}
   check_eud171(eud);
   std::cout<<"PASS exported engine"<<native_replay::ENGINE<<" "<<label<<" replay+schema28 save; frame-by-frame self parity through"<<end171<<"\n";
  }else {
   need171(mode=="verify"&&native_replay::ENGINE==174,"Verifier must be real engine174");
   auto trace=traces171(out/(label+".trace"));auto rep=read171(out/(label+".rep"));
   auto parsed=native_replay::parse(rep.data(),rep.size());
   need171(parsed.rules.engine==171,"Fixture is not genuine171 recording");
   native_replay::open(rep.data(),rep.size());compare171(trace[0],"171 replay start");
   for(int frame=1;frame<=end171;++frame){native_step();compare171(trace[frame],"171 legacy replay");}
   check_eud171(eud);
   need171(native_replay::checkpoints.size()>=3,"Replay did not create cached checkpoints");
   for(int target:{900,0,1500,1750}) {
    native_replay::seek(target);while(native_replay::seeking)native_replay::pump_seek();
    compare171(trace[target],"171 legacy seek");
    int stop=std::min(end171,target+50);
    for(int frame=target+1;frame<=stop;++frame){native_step();compare171(trace[frame],"171 post-seek continuation");}
   }
   setup171(map,eud);auto saved=read171(out/(label+".sav"));
   need171(saved[8]==28,"Legacy save is not schema28");restore_game(saved);
   for(int frame=save_frame171;frame<=end171;++frame){compare171(trace[frame],"171 legacy save");if(frame<end171)native_step();}
   check_eud171(eud);
   std::cout<<"PASS actual171 "<<label<<" replay+save match through"<<end171<<"; cached/zero seeks and recovery counters\n";
  }
 }
 close_game();
 std::cout<<"RESULT {\"passed\":true,\"engine\":"<<native_replay::ENGINE<<",\"checks\":"<<checks171
          <<",\"contexts\":2,\"frames\":"<<end171<<",\"saveFrame\":"<<save_frame171<<",\"seeksPerReplay\":4}\n";
 return 0;
 }catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<'\n';return 1;}}
