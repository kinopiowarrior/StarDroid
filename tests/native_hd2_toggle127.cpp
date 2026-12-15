// Real renderer/state regression for presentation-only SD/HD changes.
#include "../native/runtime.cpp"
#include <filesystem>
#include <iostream>
#include <thread>
#include <chrono>
using namespace bwgame;
namespace fs=std::filesystem;
namespace hd=stardroid::remastered::live;
static constexpr int W=640,H=480,FRAMES=120;
static unsigned checks=0,toggles=0;
static double switch_ms=0,max_switch_ms=0;
static std::string pack_path;
static std::shared_ptr<const hd::Pack> original_pack;
static void need(bool ok,const std::string& why){++checks;if(!ok)throw std::runtime_error(why);}
static bool same_sprite133(const hd::Sprite& a,const hd::Sprite& b){
 if(a.atlas.size()!=b.atlas.size()||a.material.size()!=b.material.size()||a.poses.size()!=b.poses.size())return false;
 if((!a.atlas.empty()&&std::memcmp(a.atlas.data(),b.atlas.data(),a.atlas.size()*sizeof(hd::Texel)))||
    (!a.material.empty()&&std::memcmp(a.material.data(),b.material.data(),a.material.size()*sizeof(hd::MaterialTexel))))return false;
 for(size_t i=0;i<a.poses.size();++i){const auto& x=a.poses[i];const auto& y=b.poses[i];
  if(x.left!=y.left||x.top!=y.top||x.width!=y.width||x.height!=y.height||x.stride!=y.stride)return false;}
 return true;
}
static std::vector<uint8_t> world(){
 std::vector<uint8_t> b;native_save::Codec c(false,b,g_ui->st);c.world();
 c.fields(g_ui->current_action_state.selection,g_ui->current_action_state.control_groups);
 if(g_campaign){auto&a=*g_campaign;c.fields(a.units_paused,a.countdown_ms,a.timer_paused,a.deaths,a.scores,a.counted_deaths,a.switches,a.kills,a.towns,a.threads,a.spawned,a.ai_actions,a.ai_error,a.ai_trace,a.ai_clock,a.ai_random,a.defence_alerts,a.defence_lists96,a.defence_scripted97,a.defence_regions97,a.panic_blocks97,a.resource_guards97,a.timer_visible,a.scenario_boards,a.scenario_objectives,a.scenario_speech_muted,a.scenario_paused_frames,a.use_map_settings,a.network_scenario);}
 return b;
}
static uint64_t synchronized_hash(){bool old=net_active;net_active=true;auto h=net_hash();net_active=old;return h;}
static std::vector<uint32_t> render(){
 const auto before=world();const int frame=g_ui->st.current_frame;const auto commands=g_ui->outgoing;
 std::vector<uint32_t> pixels(size_t(W)*H*4);
 render_world_pixels(reinterpret_cast<uint8_t*>(pixels.data()),W*8,W*2,H*2,0);
 need(before==world()&&frame==g_ui->st.current_frame&&commands==g_ui->outgoing,"Rendering changed synchronized world, frame, or pending commands");
 return pixels;
}
static void mode(bool enabled,bool serializable=true){
 const auto before=world();const auto sync=synchronized_hash();const auto commands=g_ui->outgoing;
 std::vector<uint8_t> saved;
 if(serializable)saved=net_active?net_save():save_game();
 const auto started=std::chrono::steady_clock::now();
 const int selected=set_hd2_sprites(pack_path,enabled);
 const double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();switch_ms+=elapsed;max_switch_ms=std::max(max_switch_ms,elapsed);
 need(selected>=0,"Mode selection failed");++toggles;
 auto active=std::atomic_load(&hd::active_pack);
 need(enabled?active==original_pack:!active,"Mode did not retain/reuse the prepared immutable pack");
 if(!enabled){const auto memory=original_pack->memory_stats133();
  need(!memory.decoded_bytes&&!memory.decoded_entries&&!memory.mapped_bytes&&!memory.mapped_count,"Classic mode retained HD sprite pixels or animation mappings");
  const auto terrain=g_ui->hd2_terrain.memory_stats133();
  need(!terrain.decoded_bytes&&!terrain.metadata_bytes&&!g_ui->hd2_details.memory_stats133().total_bytes&&
       !g_ui->hd2_lighting.resident_bytes133(),"Classic mode retained HD terrain, composition or lighting buffers");}
 need(before==world()&&sync==synchronized_hash()&&commands==g_ui->outgoing,"Mode switch changed synchronized world, frame, or pending commands");
 if(serializable)need(saved==(net_active?net_save():save_game()),"Mode switch changed serialized save bytes");
}
static void effects(bool enabled,bool serializable=true){
 const auto before=world();const auto sync=synchronized_hash();const auto commands=g_ui->outgoing;
 std::vector<uint8_t> saved;if(serializable)saved=net_active?net_save():save_game();
 hd::enhanced_effects.store(enabled,std::memory_order_relaxed);
 need(hd::enhanced_effects.load()==enabled,"Effects flag did not change");
 need(before==world()&&sync==synchronized_hash()&&commands==g_ui->outgoing,"Effects selection changed synchronized state or commands");
 if(serializable)need(saved==(net_active?net_save():save_game()),"Effects selection changed serialized save bytes");
}
static unit_t* worker(int owner){for(auto*u:ptr(g_ui->st.player_units[owner]))if(g_ui->ut_worker(u)&&!g_ui->unit_dying(u))return u;return nullptr;}
static void local_setup(const fs::path& map){
 close_game();open_archive(3,map.string());int races[]={1,1,1,1,1,1,1,1},controllers[]={1,0,0,0,0,0,0,0};
 configured_init(W,H,0,races,controllers,2,true,false,false);need(g_ui&&!g_ui->game_st.eud_enabled95,"Expected ordinary custom match");
}
static bool creep_observation(bool visible,bool current){
 const size_t count=size_t(g_ui->game_st.map_tile_width)*g_ui->game_st.map_tile_height;
 need(count>0,"Map has no terrain cells");
 return g_ui->hd2_terrain.observed_creep(count-1,count,std::max(0,g_ui->fog_player),visible,current);
}
static void campaign(const fs::path& data){
 close_game();open_archive(3,(data/"StarCraft.mpq").string());openbw_init_campaign(W,H,101);
 for(int i=0;i<8;i++)native_step();
 mode(false);const auto sd=render();mode(true);const auto hd_pixels=render();
 need(sd!=hd_pixels,"Actual campaign did not display distinct SD and HD pixels");
 const size_t initial_loads=original_pack->loads;
 for(int i=0;i<12;i++){
  mode(false);need(render()==sd,"Returning to SD changed a fixed-frame campaign image");
  mode(true);need(render()==hd_pixels,"Returning to HD changed a fixed-frame campaign image");
 }
 need(original_pack->loads>initial_loads,"Returning to HD did not reload frames released by Classic mode");
 effects(false);render();effects(true);need(render()==hd_pixels,"Restoring effects changed a fixed-frame HD campaign image");
 need(creep_observation(true,true),"Could not record visible creep");
 mode(false);render();mode(true);need(creep_observation(false,false),"SD/HD toggle erased remembered hidden creep");
 creep_observation(true,false);
 const auto checkpoint=save_game();creep_observation(true,true);std::vector<uint64_t> hashes;
 for(int i=0;i<FRAMES;i++){native_step();hashes.push_back(synchronized_hash());if(i%15==0){mode(i%30==0);effects(i%30==0);render();}}
 const auto expected=world();auto saved=checkpoint;restore_game(saved);need(!creep_observation(false,false),"Save restore retained future creep observations");mode(false);
 for(int i=0;i<FRAMES;i++){native_step();need(synchronized_hash()==hashes[i],"Campaign save continuation diverged after graphics changes");}
 need(world()==expected,"Campaign continuation changed serialized world bytes");
 // EUD fallback must remain wholly classic, even when the global mode is HD.
 g_ui->st.game->eud_enabled95=true;mode(false);const auto eud_sd=render();mode(true);need(render()==eud_sd,"EUD fallback changed its classic frame");g_ui->st.game->eud_enabled95=false;
 std::cout<<"PASS authored campaign: 26 switches, exact save/world/commands, Classic cache/mapping purge and identical HD reload, 120-frame continuation, effects on/off and EUD fallback\n";
}
static void replay(const fs::path& map){
 local_setup(map);mode(false);std::vector<uint64_t> hashes{synchronized_hash()};
 auto*u=worker(0);need(u,"Custom match worker missing");const uint32_t id=g_ui->get_unit_id(u).raw_value;
 g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,u->position+xy(96,48),0,false);
 const auto outgoing=g_ui->outgoing;need(!outgoing.empty(),"Move did not produce a real command");mode(true);need(g_ui->outgoing==outgoing,"Mode consumed outgoing player input");
 for(int i=0;i<FRAMES;i++){native_step();hashes.push_back(synchronized_hash());if(i%16==0){mode(i%32==0);render();}}
 const auto expected=world();auto bytes=native_replay::save();need(!bytes.empty(),"Replay recording is empty");
 native_replay::open(bytes.data(),bytes.size());need(synchronized_hash()==hashes[0],"Replay initial state differs");
 for(int i=1;i<=FRAMES;i++){mode(i%2==0,false);effects(i%3==0,false);if(i%20==0)render();native_step();need(synchronized_hash()==hashes[i],"Replay playback diverged with live graphics changes");}
 need(world()==expected,"Replayed serialized world differs");
 creep_observation(true,true);native_replay::seek(60);while(native_replay::seeking)native_replay::pump_seek();need(!creep_observation(false,false),"Replay rewind retained future creep observations");need(synchronized_hash()==hashes[60],"Replay seek diverged after toggles");
 std::cout<<"PASS real move command, 120-frame recording/playback with alternating graphics/effects, exact final world and replay seek\n";
}
static void network(const fs::path& map){
 std::vector<uint64_t> hashes;std::vector<uint8_t> host_save,final_world;
 std::array<std::vector<uint8_t>,8> initial_commands;
 for(int viewer=0;viewer<2;viewer++){
  close_game();open_archive(3,map.string());net_init(W,H,viewer,1,1,true);mode(viewer==1);
  if(!viewer)for(int p=0;p<2;p++){
   auto*u=worker(p);need(u,"Network worker missing");a_vector<uint8_t> out;bw_cmd cmd(out);uint32_t id=g_ui->get_unit_id(u).raw_value;
   cmd.select(&id,1);cmd.order(Orders::Move,u->position+xy(64,64),0,false);initial_commands[p].assign(out.begin(),out.end());net_validate(out.data(),out.size());
  }
  for(int frame=0;frame<FRAMES;frame+=native_network_turn_frames97){
   std::array<std::vector<uint8_t>,8> batch;if(!frame)batch=initial_commands;
   mode(viewer?frame%8==0:false);effects(viewer?frame%12==0:false);if(frame%20==0)render();net_apply_all(batch);
   for(int i=0;i<native_network_turn_frames97;i++){
    net_step();if(!viewer)hashes.push_back(net_hash());else need(net_hash()==hashes[frame+i],"Two viewers diverged under different graphics/effects modes");
   }
   if(frame+native_network_turn_frames97==60){
    if(!viewer)host_save=net_save();else {need(!host_save.empty(),"Host checkpoint missing");const auto before=world();auto copy=host_save;net_restore(copy);need(g_ui->my_player==1&&world()==before,"Guest restore changed synchronized state or local viewer");mode(true);render();}
   }
  }
  if(!viewer)final_world=world();else need(world()==final_world,"Two-peer final world bytes differ");
 }
 std::cout<<"PASS two independently initialized network viewers, both real command streams, 120 identical frame hashes, host-to-guest save transfer, identical final world\n";
}
static void lifetime(){
 // Holding a renderer snapshot must be safe while the active handle changes.
 auto frame=original_pack->get(122,0);need(bool(frame),"Dragoon frame unavailable for lifetime test");
 std::atomic<bool> stop{false},ok{true};std::atomic<unsigned> reads{0};
 std::thread reader([&]{while(!stop.load()){auto active=std::atomic_load(&hd::active_pack);if(active){auto p=active->get(122,0);if(!p||!same_sprite133(*p,*frame))ok=false;}++reads;}});
 while(reads.load()<100)std::this_thread::yield();
 bool selected=true;for(int i=0;i<64;i++){selected&=hd::select_mode(pack_path,i%2)==int(original_pack->count);std::this_thread::yield();}
 stop=true;reader.join();need(selected,"Concurrent mode selection failed");need(ok&&reads>=100,"Concurrent reader lost valid pixels across cache release/reload");
 std::weak_ptr<const hd::Pack> released=original_pack;need(set_hd2_sprites("",false)==0,"Explicit close did not unload");original_pack.reset();need(released.expired(),"Explicit close retained the pack");need(!frame->poses.empty(),"Held decoded frame was invalidated by pack close");
 std::cout<<"PASS concurrent atomic pack readers, retained frame lifetime, and explicit unload releases generation\n";
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need(argc==4,"Usage: toggle127 CLASSIC_DATA NORMALIZED_PACK MAP");const fs::path data=argv[1],pack=argv[2],map=argv[3];pack_path=pack.string();
 open_archive(0,(data/"StarDat.mpq").string());open_archive(1,(data/"BrooDat.mpq").string());open_archive(2,(data/"patch_rt.mpq").string());
 need(set_hd2_sprites(pack_path,false)==999,"SD startup did not prepare the full imported catalog");need(!std::atomic_load(&hd::active_pack),"Preload enabled HD unexpectedly");
 need(set_hd2_sprites(pack_path,true)==999,"HD startup did not load the full imported catalog");original_pack=std::atomic_load(&hd::active_pack);need(bool(original_pack),"No prepared pack");
 need(hd::enhanced_effects.load(),"Enhanced effects should default on");campaign(data);replay(map);network(map);close_game();lifetime();
 std::cout<<"PASS "<<checks<<" live toggle checks; "<<toggles<<" state-checked mode changes; host activation mean="<<switch_ms/toggles<<"ms max="<<max_switch_ms<<"ms (not phone performance)\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
