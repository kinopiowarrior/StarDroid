// Compile separately against the immutable161 and current168 real runtimes.
#include STARDROID_BASELINE_RUNTIME
#include <fstream>
#include <filesystem>
#include <iostream>
#include <sstream>
using namespace bwgame;
static unsigned checks168=0;
static void need168(bool b,const char* why){++checks168;if(!b)throw std::runtime_error(why);}
static uint64_t digest168(){
 std::vector<uint8_t> bytes;native_save::Codec c(false,bytes,g_ui->st);c.version=25;c.world();
 c.fields(g_ui->current_action_state.selection,g_ui->current_action_state.control_groups);
 if(g_campaign){auto& a=*g_campaign;c.fields(a.units_paused,a.objectives,a.countdown_ms,a.timer_paused,
   a.deaths,a.scores,a.counted_deaths,a.switches,a.kills,a.towns,a.threads,a.spawned,a.ai_actions,
   a.ai_error,a.ai_trace,a.ai_clock,a.ai_random,a.defence_alerts,a.extra_towns,a.wide_placement,
   a.defence_lists96,a.defence_scripted97,a.defence_regions97,a.panic_blocks97,a.resource_guards97);}
 return native_save::hash(bytes);
}
struct Trace168{int frame;uint64_t hash;unsigned sim,recovered,kind,address;};
static Trace168 point168(){const auto&e=g_ui->st.eud95;return {g_ui->st.current_frame,digest168(),sim_checksum(g_ui->st),e.recovered109,e.last_recovery_kind109,e.last_recovery_address109};}
static void line168(std::ostream& o,const Trace168&t){o<<t.frame<<' '<<t.hash<<' '<<t.sim<<' '<<t.recovered<<' '<<t.kind<<' '<<t.address<<'\n';}
static std::vector<uint8_t> read168(const std::filesystem::path&p){std::ifstream f(p,std::ios::binary);need168(bool(f),"Missing legacy artifact");return {std::istreambuf_iterator<char>(f),{}};}
static void write168(const std::filesystem::path&p,const std::vector<uint8_t>&b){std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(b.data()),b.size());need168(bool(f),"Cannot write legacy artifact");}
static void compare168(const Trace168&want,const char*where){auto got=point168();if(got.frame!=want.frame||got.hash!=want.hash||got.sim!=want.sim||got.recovered!=want.recovered||got.kind!=want.kind||got.address!=want.address){std::cerr<<where<<" expected ";line168(std::cerr,want);std::cerr<<" got ";line168(std::cerr,got);need168(false,"Legacy continuation/replay diverged");}++checks168;}
static void setup168(const std::filesystem::path&map,bool eud){
 close_game();open_archive(3,map.string());int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true,nullptr,nullptr,0,0,24,eud?1u:0u);
 need168(g_ui->game_st.eud_enabled95==eud,"Wrong EUD fixture mode");
}
static void input168(int frame){if(frame!=0&&frame!=64)return;unit_t*mover=nullptr;for(auto*u:ptr(g_ui->st.player_units[0]))if(u->sprite&&!g_ui->ut_building(u)&&!g_ui->unit_dying(u)){mover=u;break;}need168(mover!=nullptr,"No movable fixture unit");uint32_t id=g_ui->get_unit_id(mover).raw_value;g_ui->cmds.select(&id,1);if(frame==0)g_ui->cmds.order(Orders::Move,mover->position+xy(96,64),0,false);else g_ui->cmds.queued(26,false);}
static std::vector<Trace168> traces168(const std::filesystem::path&p){std::ifstream f(p);need168(bool(f),"Missing legacy trace");std::vector<Trace168>v;Trace168 t;while(f>>t.frame>>t.hash>>t.sim>>t.recovered>>t.kind>>t.address)v.push_back(t);need168(v.size()==1601,"Truncated legacy trace");return v;}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need168(argc==5,"Usage: native_eud_legacy168 export|verify CORE FIXTURES ARTIFACTS");std::string mode=argv[1],core=argv[2];std::filesystem::path maps=argv[3],out=argv[4];std::filesystem::create_directories(out);
 open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
 for(bool eud:{false,true}){std::string label=eud?"eud":"ordinary";auto map=maps/("legacy168-"+label+".scx");
  if(mode=="export"){
   need168(native_replay::ENGINE==161,"Exporter must be real engine161");setup168(map,eud);std::vector<Trace168>trace;trace.push_back(point168());
   for(int f=0;f<1600;++f){input168(f);native_step();need168(g_ui->st.current_frame==f+1,"Legacy live game stopped early");trace.push_back(point168());if(f+1==900){auto save=save_game();need168(save[8]==25,"Exporter schema is not25");write168(out/(label+".sav"),save);}}
   if(eud)need168(g_ui->st.eud95.recovered109>0,"Legacy fixture never reached unsupported adapters");
   auto rep=native_replay::save();auto parsed=native_replay::parse(rep.data(),rep.size());need168(parsed.frames==1600&&parsed.rules.engine==161,"Wrong genuine replay duration/version");write168(out/(label+".rep"),rep);
   std::ofstream proof(out/(label+".trace"));for(auto&t:trace)line168(proof,t);need168(bool(proof),"Cannot write legacy trace");
   native_replay::open(rep.data(),rep.size());compare168(trace[0],"baseline replay start");for(int f=1;f<=1600;++f){native_step();compare168(trace[f],"baseline self-replay");}
   setup168(map,eud);auto saved=read168(out/(label+".sav"));restore_game(saved);for(int f=900;f<=1600;++f){compare168(trace[f],"baseline self-save");if(f<1600)native_step();}
   std::cout<<"PASS exported real161 "<<label<<" replay+schema25 save; frame-by-frame self parity through1600\n";
  }else{
   need168(mode=="verify"&&native_replay::ENGINE==168,"Verifier must be real engine168");auto trace=traces168(out/(label+".trace"));auto rep=read168(out/(label+".rep"));auto parsed=native_replay::parse(rep.data(),rep.size());need168(parsed.rules.engine==161,"Fixture is not genuine161 recording");
   native_replay::open(rep.data(),rep.size());compare168(trace[0],"168 replay start");for(int f=1;f<=1600;++f){native_step();compare168(trace[f],"168 legacy replay");}
   need168(native_replay::checkpoints.size()>=3,"Replay did not create cached checkpoints");
   for(int target:{900,0,1500}){native_replay::seek(target);while(native_replay::seeking)native_replay::pump_seek();compare168(trace[target],"168 legacy seek");int stop=std::min(1600,target+50);for(int f=target+1;f<=stop;++f){native_step();compare168(trace[f],"168 post-seek continuation");}}
   setup168(map,eud);auto saved=read168(out/(label+".sav"));need168(saved[8]==25,"Legacy save is notschema25");restore_game(saved);for(int f=900;f<=1600;++f){compare168(trace[f],"168 legacy save");if(f<1600)native_step();}
   std::cout<<"PASS actual161 "<<label<<" replay+save match through1600; cached/zero seeks and recovery counters\n";
  }
 }
 close_game();std::cout<<"RESULT {\"passed\":true,\"engine\":"<<native_replay::ENGINE<<",\"checks\":"<<checks168<<",\"contexts\":2,\"frames\":1600}\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
