// Compile separately against the immutable168 and current169 real runtimes.
#include STARDROID_COMPAT_RUNTIME
#include <fstream>
#include <filesystem>
#include <iostream>
#include <sstream>
using namespace bwgame;
static unsigned checks169=0;
static void need169(bool b,const char* why){++checks169;if(!b)throw std::runtime_error(why);}
static uint64_t digest169(){
 std::vector<uint8_t> bytes;native_save::Codec c(false,bytes,g_ui->st);c.version=26;c.world();
 c.fields(g_ui->current_action_state.selection,g_ui->current_action_state.control_groups);
 if(g_campaign){auto& a=*g_campaign;c.fields(a.units_paused,a.objectives,a.countdown_ms,a.timer_paused,
   a.deaths,a.scores,a.counted_deaths,a.switches,a.kills,a.towns,a.threads,a.spawned,a.ai_actions,
   a.ai_error,a.ai_trace,a.ai_clock,a.ai_random,a.defence_alerts,a.extra_towns,a.wide_placement,
   a.defence_lists96,a.defence_scripted97,a.defence_regions97,a.panic_blocks97,a.resource_guards97);}
 return native_save::hash(bytes);
}
struct Trace169{int frame;uint64_t hash;unsigned sim,recovered,kind,address;uint64_t sync;};
static Trace169 point169(){
 need169(g_ui->st.eud_fields168,"168 capability lost in old continuation");
#ifdef STARDROID_COMPAT_CANDIDATE
 need169(!g_ui->st.eud_fields169,"169 capability enabled in genuine168 continuation");
 using pool=std::decay_t<decltype(g_ui->st.units_container)>;
 for(size_t offset=0;offset<g_ui->st.units_container.size;++offset)
  need169(g_ui->st.units_container.try_get(pool::index_for(offset))->eud_buttonset169==0xffff,"Legacy unit inherited169 override");
#endif
 const auto&e=g_ui->st.eud95;return {g_ui->st.current_frame,digest169(),sim_checksum(g_ui->st),e.recovered109,e.last_recovery_kind109,e.last_recovery_address109,([]{bool old=net_active;net_active=true;auto value=net_hash();net_active=old;return value;})()};}
static void line169(std::ostream& o,const Trace169&t){o<<t.frame<<' '<<t.hash<<' '<<t.sim<<' '<<t.recovered<<' '<<t.kind<<' '<<t.address<<' '<<t.sync<<'\n';}
static std::vector<uint8_t> read169(const std::filesystem::path&p){std::ifstream f(p,std::ios::binary);need169(bool(f),"Missing legacy artifact");return {std::istreambuf_iterator<char>(f),{}};}
static void write169(const std::filesystem::path&p,const std::vector<uint8_t>&b){std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(b.data()),b.size());need169(bool(f),"Cannot write legacy artifact");}
static void compare169(const Trace169&want,const char*where){auto got=point169();if(got.frame!=want.frame||got.hash!=want.hash||got.sim!=want.sim||got.recovered!=want.recovered||got.kind!=want.kind||got.address!=want.address||got.sync!=want.sync){std::cerr<<where<<" expected ";line169(std::cerr,want);std::cerr<<" got ";line169(std::cerr,got);need169(false,"Legacy continuation/replay diverged");}++checks169;}
static void setup169(const std::filesystem::path&map,bool eud){
 close_game();open_archive(3,map.string());int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true,nullptr,nullptr,0,0,24,0);
 need169(g_ui->game_st.eud_enabled95==eud,"Wrong EUD fixture mode");
}
static void input169(int frame){if(frame!=0&&frame!=64)return;unit_t*mover=nullptr;for(auto*u:ptr(g_ui->st.player_units[0]))if(u->sprite&&!g_ui->ut_building(u)&&!g_ui->unit_dying(u)){mover=u;break;}need169(mover!=nullptr,"No movable fixture unit");uint32_t id=g_ui->get_unit_id(mover).raw_value;g_ui->cmds.select(&id,1);if(frame==0)g_ui->cmds.order(Orders::Move,mover->position+xy(96,64),0,false);else g_ui->cmds.queued(26,false);}
static std::vector<Trace169> traces169(const std::filesystem::path&p){std::ifstream f(p);need169(bool(f),"Missing legacy trace");std::vector<Trace169>v;Trace169 t;while(f>>t.frame>>t.hash>>t.sim>>t.recovered>>t.kind>>t.address>>t.sync)v.push_back(t);need169(v.size()==1601,"Truncated legacy trace");return v;}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need169(argc==5,"Usage: native_compatibility169 export|verify CORE FIXTURES ARTIFACTS");std::string mode=argv[1],core=argv[2];std::filesystem::path maps=argv[3],out=argv[4];std::filesystem::create_directories(out);
 open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
 for(bool eud:{false,true}){std::string label=eud?"eud":"ordinary";auto map=maps/("compatibility169-"+label+".scx");
  if(mode=="export"){
   need169(native_replay::ENGINE==168,"Exporter must be real engine168");setup169(map,eud);std::vector<Trace169>trace;trace.push_back(point169());
   for(int f=0;f<1600;++f){input169(f);native_step();need169(g_ui->st.current_frame==f+1,"Legacy live game stopped early");trace.push_back(point169());if(f+1==900){auto save=save_game();need169(save[8]==26,"Exporter schema is not26");write169(out/(label+".sav"),save);}}
   if(eud)need169(g_campaign->deaths[0][126]>0&&g_ui->st.eud95.recovered109==0,"Legacy168 session adapter not exercised strictly");
   auto rep=native_replay::save();auto parsed=native_replay::parse(rep.data(),rep.size());need169(parsed.frames==1600&&parsed.rules.engine==168,"Wrong genuine168 replay duration/version");write169(out/(label+".rep"),rep);
   std::ofstream proof(out/(label+".trace"));for(auto&t:trace)line169(proof,t);need169(bool(proof),"Cannot write legacy trace");
   native_replay::open(rep.data(),rep.size());compare169(trace[0],"baseline replay start");for(int f=1;f<=1600;++f){native_step();compare169(trace[f],"baseline self-replay");}
   setup169(map,eud);auto saved=read169(out/(label+".sav"));restore_game(saved);for(int f=900;f<=1600;++f){compare169(trace[f],"baseline self-save");if(f<1600)native_step();}
   std::cout<<"PASS exported real168 "<<label<<" replay+schema26 save; frame-by-frame self parity through1600\n";
  }else{
   need169(mode=="verify"&&native_replay::ENGINE==169,"Verifier must be real engine168");auto trace=traces169(out/(label+".trace"));auto rep=read169(out/(label+".rep"));auto parsed=native_replay::parse(rep.data(),rep.size());need169(parsed.rules.engine==168,"Fixture is not genuine168 recording");
   native_replay::open(rep.data(),rep.size());compare169(trace[0],"169 replay start");for(int f=1;f<=1600;++f){native_step();compare169(trace[f],"169 legacy replay");}
   need169(native_replay::checkpoints.size()>=3,"Replay did not create cached checkpoints");
   for(int target:{900,0,1500}){native_replay::seek(target);while(native_replay::seeking)native_replay::pump_seek();compare169(trace[target],"169 legacy seek");int stop=std::min(1600,target+50);for(int f=target+1;f<=stop;++f){native_step();compare169(trace[f],"169 post-seek continuation");}}
   setup169(map,eud);auto saved=read169(out/(label+".sav"));need169(saved[8]==26,"Legacy save is notschema26");restore_game(saved);for(int f=900;f<=1600;++f){compare169(trace[f],"169 legacy save");if(f<1600)native_step();}
   std::cout<<"PASS actual168 "<<label<<" replay+save match through1600; cached/zero seeks and recovery counters\n";
  }
  if(eud){
   std::string blocker;
   try{while(g_ui->st.current_frame<1800)native_step();}catch(const std::runtime_error&e){blocker=e.what();}
   need169(blocker.find("unsupported persistent write")!=std::string::npos&&blocker.find("0x0059CD3C")!=std::string::npos,"Old capability no longer rejects the later169-only operation");
   auto path=out/"eud.blocker";
   if(mode=="export"){std::ofstream f(path);f<<g_ui->st.current_frame<<'\n'<<blocker;need169(bool(f),"Cannot write baseline blocker");}
   else {std::ifstream f(path);int frame=-1;f>>frame;f.get();std::string expected{std::istreambuf_iterator<char>(f),{}};need169(frame==g_ui->st.current_frame&&expected==blocker,"Legacy continuation reached a different strict blocker");}
  }
 }
 close_game();std::cout<<"RESULT {\"passed\":true,\"engine\":"<<native_replay::ENGINE<<",\"checks\":"<<checks169<<",\"contexts\":2,\"frames\":1600}\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
