// Android and host-test adapter. The simulation is based on the retained 0.22 engine plus reviewed native fixes.
#include <cstdio>
#include <stdexcept>
#include <string>
#include <memory>
#include <vector>
#include <array>
#include <atomic>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include "audio.h"
#include "content_languages149.h"
#define STARDROID_CONTENT_LOCALES149 1
#include "../vendor/libsmacker/smacker.h"
struct Archive {
 int fd=-1;const uint8_t* data=nullptr;size_t size=0;
 ~Archive(){close();}
 void close(){if(data)munmap((void*)data,size);if(fd>=0)::close(fd);data=nullptr;fd=-1;size=0;}
 void open(const std::string& path){close();if(path.empty())return;fd=::open(path.c_str(),O_RDONLY);if(fd<0)throw std::runtime_error("Cannot open "+path);struct stat s;if(fstat(fd,&s)||s.st_size<32)throw std::runtime_error("Invalid archive");size=s.st_size;auto* p=mmap(nullptr,size,PROT_READ,MAP_PRIVATE,fd,0);if(p==MAP_FAILED)throw std::runtime_error("Cannot map archive");data=(const uint8_t*)p;}
 void read(void* dest,size_t offset,size_t count)const{if(!data||offset>size||count>size-offset)throw std::runtime_error("Archive read outside bounds");memcpy(dest,data+offset,count);}
};
static std::array<Archive,11> archives;
// One original-script opponent; -1 selects a practice game.
static int custom_bot_slot=1;
static int custom_ai_race=1; // Zerg=0, Terran=1, Protoss=2; original-script AI for all races.
static int touch_radius=28;
static bool touch_attack_move=true;
static bool touch_ground_orders=true;
static bool nearby_defenders=true;
static bool replay_seek_audio_muted=false;
extern "C" {
uint8_t* openbw_framebuffer();
int openbw_framebuffer_width();
int openbw_framebuffer_height();
void openbw_mouse_move(int,int);
void openbw_mouse_button(int,int,int,int,int);
void openbw_key(int,int,int);
void openbw_reset_input();
void openbw_command_button(int,int);
void js_read_data(int index,void* dst,unsigned offset,unsigned n){if(index<0||index>=11)throw std::runtime_error("Invalid archive index");archives[index].read(dst,offset,n);}
unsigned js_file_size(int i){return i>=0&&i<11?unsigned(archives[i].size):0;}
int js_sound_load(const void* data,unsigned n){return naudio::add(data,n);}
int js_sound_length223(int id) {
 std::lock_guard<std::mutex> lock(naudio::mutex);
 if(size_t(id)>=naudio::clips.size() || !naudio::clips[id])return 0;
 const auto& c=*naudio::clips[id];return int(c.pcm.size()/c.channels*1000/c.rate);
}
void js_sound_free(int id){naudio::release(id);}
void js_sound_play(int id,int ch,int vol,int pan){if(!replay_seek_audio_muted)naudio::play(id,ch,128,pan,false,naudio::game_level_from_backend(vol));}
int js_sound_is_playing(int ch){return naudio::playing(ch);}
void js_sound_stop(int ch){naudio::stop(ch);}
void js_sound_set_volume(int ch,int vol){naudio::set_volume(ch,vol);}
}
#include "remastered/runtime.h"
#ifdef __ANDROID__
#include "gpu_renderer.h"
#include <GLES3/gl3.h>
#endif
#define STARDROID_HD2_RUNTIME 1
#include "generated/wasm_main.cpp"
#include "diagnostics_game159.h"
#include "observer_stats159.h"
#include "graphics_diagnostics136.h"
#include "minimap_cache165.h"

static native_minimap165::Cache minimap_cache165;
static uint64_t render_generation165 = 1;
static void invalidate_render_caches165() {
    ++render_generation165;
    minimap_cache165.invalidate();
}


// Validation runs on the importer thread and never touches engine state.
static int validate_hd2_sprites(const std::string& directory) {
    return stardroid::remastered::live::configure(directory, false);
}
// Activation and palette changes use the same engine thread as frame().
static int set_hd2_sprites(const std::string& directory, bool enabled, const std::string& structures = {}, unsigned styles = 7) {
    invalidate_render_caches165();
#ifdef __ANDROID__
    stardroid::remastered::live::async_render159.store(true,std::memory_order_relaxed);
#endif
    int count = stardroid::remastered::live::select_mode(directory, enabled, structures, styles);
    if (count >= 0 && g_ui) {
        g_ui->prepare_hd2_palette();
        g_ui->load_classic_stars158(g_ui->load_data_file);
    }
    return count;
}

// These are called on the engine thread, alongside frame()/style changes.
// Keep the policy/UI cleanup available to full native regression tests.
static void set_graphics_memory_profile133(int profile) {
    namespace hd = stardroid::remastered::live;
    const auto previous = hd::memory_limits133(hd::memory_profile133());
    const int old_profile = hd::memory_profile133();
    hd::set_memory_profile133(profile);
    if(old_profile != hd::memory_profile133()) ++graphics_profile_changes136;
    const auto current = hd::memory_limits133(hd::memory_profile133());
    if(g_ui && (hd::memory_profile133()==hd::CLASSIC133 ||
                current.terrain_bytes<previous.terrain_bytes))
        g_ui->release_hd2_memory133();
}
static void trim_graphics_memory133() {
    ++graphics_trims136;
    stardroid::remastered::live::trim_memory133();
    if(g_ui) g_ui->release_hd2_memory133();
}

// The game window and all input coordinates are logical world pixels. Only the
// Android output target can be twice as dense. Resolve directly into its rows
// after one UI update, preserving alpha byte order and the client's row padding.
static void render_world_pixels(uint8_t* dst, size_t stride_bytes, unsigned width,
                                unsigned height, double now_ms) {
    if (!g_ui) return;
    native_diagnostics159::Scope timer159(native_diagnostics159::Stage::World,g_ui->st.current_frame);
    native_diagnostics159::poll(g_ui,g_campaign);
    const int logical_width = openbw_framebuffer_width();
    const int logical_height = openbw_framebuffer_height();
    if (logical_width <= 0 || logical_height <= 0) return;
    const bool doubled = dst && uint64_t(logical_width) * 2 == width &&
                                uint64_t(logical_height) * 2 == height;
    if (dst) {
        const bool logical = width == unsigned(logical_width) && height == unsigned(logical_height);
        if ((!logical && !doubled) || (doubled && uint64_t(width) * height > 16u * 1024u * 1024u))
            throw std::runtime_error("Unexpected battlefield bitmap dimensions");
        if (stride_bytes < size_t(width) * 4 || stride_bytes > std::numeric_limits<size_t>::max() / height)
            throw std::runtime_error("Invalid battlefield bitmap stride");
    }
    g_ui->external_minimap = true;
    g_ui->hd2_output_requested = dst != nullptr;
    g_ui->hd2_visible_height = stardroid::remastered::live::hud_visible_rows(logical_height, g_ui->hud_bottom_inset > 0);
    openbw_render(now_ms);
    const uint8_t* classic = openbw_framebuffer();
    if (!dst || !classic) return;
    const size_t classic_pitch = size_t(logical_width) * 4;
    g_ui->present_hd2(dst, stride_bytes, classic, classic_pitch, doubled ? 2 : 1);
}

#include "patch_probe119.h"
#include "optional_audio102.h"
// Same engine-thread boundary as open()/init(). Retire decoded presentation
// caches only; an already playing clip owns its PCM until it finishes.
static void set_content_languages149(const std::string& generation,
        const std::vector<std::string>& text, const std::vector<std::string>& media,
        const std::vector<std::string>& preferred_core_unit_files = {}) {
    if (content_languages149::configure(generation, text, media, preferred_core_unit_files)) {
        invalidate_render_caches165();
        invalidate_scenario_audio102();
        optional_audio102::clear();
    }
}
#include "hero_mode.h"
#include "match_options113.h"
#include "save_state.h"
#include "local_apm198.h"
static action_rate198::Local local_apm198;
static bool net_active=false,retail_active200=false;
static bool personal_apm198(){return g_ui && !net_active && !g_ui->spectator && !g_ui->observer159 && g_campaign && g_campaign->melee_ai;}
namespace native_replay {static bool is_active();static void step();static void reset();static void begin();}

// These snapshots enter the same ordered stream as unit commands. Render and
// replay camera movement never writes EUD simulation input.
static void collect_eud_camera95() {
 if(!g_ui||!g_campaign||(!g_ui->game_st.eud_enabled95&&!g_campaign->scenario_camera_recording111())||native_replay::is_active())return;
 if(g_campaign->scenario_center_active111){g_campaign->eud95_project_camera95(g_campaign->scenario_center_owner111);return;}
 int p=g_ui->my_player;if(p<0||p>=8)return;
 bwgame::xy pos;if(!g_campaign->eud95_collect_camera95(pos))return;
 auto projected=g_ui->st.eud_cameras95[p];
 const auto& pending=g_ui->outgoing;
 for(size_t at=0;at+2<=pending.size();) {
  size_t n=pending[at]|size_t(pending[at+1])<<8;at+=2;if(n>pending.size()-at)break;
  if(n==5&&pending[at]==207)projected={int(pending[at+1]|pending[at+2]<<8),int(pending[at+3]|pending[at+4]<<8)};
  at+=n;
 }
 if(pos!=projected)g_ui->cmds.eud_camera95(pos);
}
static void collect_eud_pointer105(unsigned event,int x,int y,bool world) {
 if(!g_ui||!g_campaign||!g_ui->game_st.eud_enabled95||native_replay::is_active()||event>7)return;
 const int owner=g_ui->my_player;if(owner<0||owner>=8||g_ui->spectator)return;
 collect_eud_camera95();
 if(world) {
  auto camera=g_ui->st.eud_cameras95[owner];const auto& pending=g_ui->outgoing;
  for(size_t at=0;at+2<=pending.size();) {
   const size_t n=pending[at]|size_t(pending[at+1])<<8;at+=2;if(n>pending.size()-at)break;
   if(n==5&&pending[at]==207)camera={int(pending[at+1]|pending[at+2]<<8),int(pending[at+3]|pending[at+4]<<8)};
   at+=n;
  }
  x+=g_ui->screen_pos.x-camera.x;y+=g_ui->screen_pos.y-camera.y;
 }
 g_ui->cmds.eud_pointer105(event,{std::max(0,std::min(639,x)),std::max(0,std::min(479,y))});
}
static void clear_eud_input95() {
 if(!g_ui||!g_ui->game_st.eud_enabled95||native_replay::is_active())return;
 g_ui->cmds.eud_clear95();
}
static void native_step(){
 native_diagnostics159::Scope timer159(native_diagnostics159::Stage::Simulation,g_ui?g_ui->st.current_frame:-1);
 if(native_replay::is_active()){native_replay::step();return;}
 if(net_active)return;
 if(!g_ui)return;
 if(g_ui->observer159)g_ui->outgoing.clear();
 if(g_ui->outcome)return;
 collect_eud_camera95();
 // Input is a stream of BW commands; the native host must consume it just as
 // the previous lockstep host did, even in a single-player campaign.
 auto input=std::move(g_ui->outgoing);g_ui->outgoing.clear();
 if(!g_ui->observer159&&!input.empty())g_ui->apply_commands(g_ui->my_player,input.data(),input.size());
 int previous=g_ui->st.current_frame;openbw_step();
 if(g_ui->st.current_frame>previous && personal_apm198())local_apm198.advance(input.data(),input.size());
}
// The map is reloaded by Java first; the snapshot then replaces its live state.
static std::vector<uint8_t> save_game() {
 native_save::check(g_ui!=nullptr,"No game is running");native_save::check(!native_replay::is_active(),"Cannot save a replay as a game.");native_save::check(!net_active,"Save/load is unavailable during nearby multiplayer");native_save::HostState host;host.bot_slot=custom_bot_slot;
 return native_save::save(*g_ui,g_campaign,host);
}
static void restore_game(std::vector<uint8_t>& bytes) {
 invalidate_render_caches165();
 native_save::check(!native_replay::is_active(),"Cannot load a saved game during replay playback.");
 native_save::check(g_ui!=nullptr,"No game is running");native_save::check(!net_active,"Save/load is unavailable during nearby multiplayer");
 auto host=native_save::restore(*g_ui,g_campaign,bytes);
 if(g_campaign){g_campaign->scoped_voice_mute219=nullptr;g_campaign->scoped_voice_finished219=false;}
 local_apm198.reset();
 g_ui->set_test_invincible(false);
 g_ui->set_test_unlimited_supply(false);
 g_ui->rep_on=false; // A resumed world is not a replay starting at frame zero.
 custom_bot_slot=host.bot_slot;
 // One-shot effects from the discarded world must not bleed into a loaded save.
 for(int ch=0;ch<naudio::first_frontend_channel224;ch++)naudio::stop(ch);
 naudio::stop(62);
 for(auto& ch:g_ui->sound_channels)ch.playing=false;
}
struct AssetReader {
 size_t index=0,position=0;
 explicit AssetReader(bwgame::a_string name){index=std::stoul(name.c_str());}
 void get_bytes(uint8_t* dst,size_t n){archives[index].read(dst,position,n);position+=n;}
 void seek(size_t n){position=n;}size_t tell(){return position;}size_t size(){return archives[index].size;}
};
using NativeMPQ=bwgame::data_loading::mpq_file<AssetReader>;
static std::array<std::unique_ptr<NativeMPQ>,11> readers;
static void close_game(){
 local_apm198.reset();
 invalidate_render_caches165();
 native_diagnostics159::reset_game();
 native_replay::reset();
 net_active=false;retail_active200=false;
 if(g_ui){g_ui->wnd.destroy();if(g_campaign)delete g_campaign;else delete g_ui;}
 g_ui=nullptr;g_campaign=nullptr;delete g_mission;g_mission=nullptr;delete g_loader;g_loader=nullptr;invalidate_scenario_audio102();optional_audio102::clear();naudio::clear_game();naudio::stop(62);
}
#include "multiplayer.h"
#include "retail_lan200.h"
#include "replay.h"
#include "diplomacy151.h"
#include "observer159.h"
static void set_campaign_audio_binding193(int binding) {
 g_campaign_audio_binding193 = binding < 0 ? -1 : binding > 0 ? 1 : 0;
 invalidate_scenario_audio102();optional_audio102::clear();
}
static void open_archive(int i,const std::string& path){if(i==3)g_campaign_audio_binding193=0;if(i<0||i>=11)throw std::runtime_error("Invalid archive slot");readers[i].reset();archives[i].open(path);if(archives[i].data)readers[i].reset(new NativeMPQ(std::to_string(i).c_str()));if(i<=3){invalidate_scenario_audio102();optional_audio102::clear();}}
static bwgame::a_vector<uint8_t> read_asset(int index,const std::string& filename){
 bwgame::a_vector<uint8_t> data;
 auto read=[&](int i){auto* a=readers[i].get();if(!a||!a->mpq.file_exists(filename.c_str()))return false;
  auto* h=a->mpq.find_hash_table_entry(filename.c_str());if(!h||h->block_index>=a->mpq.block_table.size())return false;const auto& b=a->mpq.block_table[h->block_index];
  if(b.size>128*1024*1024)throw std::runtime_error("Asset too large");
  (*a)(data,filename.c_str());return true;};
 if(index>=0){
  if(index>=11)throw std::runtime_error("Invalid asset slot");
  // Story supplements contain CD-only artwork. Retail also ships story pages
  // in the installed game archives, including both final campaign epilogues.
  if(!read(index) && (index==7 || index==8)) {
   if(!read(2) && !(index==8 && read(1)))read(0);
  }
 }
 else {
  eud_archive_list101::order order{};bool found=false;
  if(g_campaign&&g_campaign->eud101_resource_order101(order)){
   for(unsigned id:order){found=id==eud_archive_list101::map_id?try_map_resource101(data,filename.c_str()):read(3-int(id));if(found)break;}
   if(!found)read(4);
  }else {
   if (!content_languages149::audio_path(filename.c_str()).empty()) {
    found = try_map_resource101(data, filename.c_str()) || content_languages149::read_audio(filename.c_str(), data);
   }
   if (!found) for(int i:{2,1,0,4})if(read(i))break;
  }
 }
 return data;
}
// The Cheats menu can redraw every frame. Check the mounted music tables
// in playback order without extracting or decoding the song until requested.
static bool has_radio_track262() {
 for (int slot : {6, 5}) {
  if (!readers[slot]) continue;
  const auto& mpq = readers[slot]->mpq;
  const auto* entry = mpq.find_hash_table_entry("music/radiofreezerg.wav");
  if (!entry || entry->block_index >= mpq.block_table.size()) continue;
  const auto& block = mpq.block_table[entry->block_index];
  if ((block.flags & 0x80000000u) && block.size && block.size <= naudio::max_audio_bytes &&
      block.compressed_size && uint64_t(block.data_offset) + block.compressed_size <= archives[slot].size)
   return true;
 }
 return false;
}
static const char* text_query(int id){
 if(id==22)return g_campaign&&!(net_active&&g_ui&&g_ui->observer159)?g_campaign->eud_chat_rows203():"";
 if(id==20){static std::string report;report=native_diagnostics159::recorder().report();return report.c_str();}
 if(id==21){static std::string stats;stats.clear();if(g_ui&&(g_ui->observer159||native_replay::is_active())) {
  unsigned mask=0;for(int p=0;p<8;++p) {
   if(native_replay::is_active()){int c=native_replay::playing.controllers[p];if(c==bwgame::player_t::controller_occupied||c==bwgame::player_t::controller_computer_game)mask|=1u<<p;}
   else if(g_ui->observer_players159()&(1u<<p))mask|=1u<<p;
  }
  stats=observer_stats159::snapshot(*g_ui,native_replay::is_active()?native_replay::viewpoint:g_ui->observer_view159,mask,[&](int p){return native_replay::is_active()?"Player "+std::to_string(p+1):std::string(g_ui->rep.player_names[p].begin(),g_ui->rep.player_names[p].end());});
 }return stats.c_str();}
if(id==19)return observer_roster159();if(id==18)return diplomacy_text151();if(id==1&&native_replay::is_active())return native_replay::resources();if(id==0&&native_replay::is_active()){static std::string name;name=openbw_card();name=name.substr(0,name.find('\n'));return name.c_str();}switch(id){
 case 0:return openbw_card();case 1:return openbw_resources();case 2:return openbw_status();case 3:return openbw_wires();case 4:return openbw_unit_details();case 5:return openbw_campaign_events();case 6:return openbw_campaign_status();case 7:return openbw_campaign_timer();case 8:if(g_campaign&&g_campaign->game_st.eud_enabled95&&g_campaign->eud96_status_seq==g_campaign->error_seq){static bwgame::a_string tagged;tagged=bwgame::format("%d\t",g_campaign->error_seq);return tagged.c_str();}return openbw_error();case 9:return openbw_stats();case 10:return openbw_debug_units();case 11:return openbw_campaign_ai_error();case 12:return openbw_messages();case 13:return openbw_debug_dump();case 14:return g_ui?g_ui->cargo_status():"";case 15:{static bwgame::a_string board;board=g_campaign?g_campaign->scenario_leaderboard_text(native_replay::is_active()?native_replay::viewpoint:-1):bwgame::a_string();return board.c_str();}case 16:return g_campaign?g_campaign->eud96_text_view96(true):"";case 17:{static bwgame::a_string names;names=g_campaign?g_campaign->eud105_player_names_view105():bwgame::a_string();return names.c_str();}default:return "";}}
// The portrait follows the same primary selection as the native status card.
// Keep its generation-bearing identity so a press cannot jump to a replacement
// unit if the selection changes, dies, boards a transport, or leaves vision.
static bwgame::unit_t* selected_portrait_unit() {
 if(!g_ui)return nullptr;
 auto* unit=g_ui->primary_selected();
 if(!unit&&!g_ui->current_selection.empty())unit=g_ui->get_unit(g_ui->current_selection.front());
 if(!unit||!unit->sprite||g_ui->unit_dying(unit)||g_ui->u_loaded(unit)||g_ui->unit_hidden_by_fog(unit))return nullptr;
 return unit;
}
static bool hard_campaign_available217() {
    return g_campaign && g_campaign->ai_campaign_session137() && !g_campaign->melee_ai
        && !g_campaign->use_map_settings && !g_campaign->network_scenario
        && !g_campaign->spectator && !g_campaign->observer159 && !native_replay::is_active();
}
// A zero Effects slider blocks new game sounds. Each admitted game sound
// captures its starting gain, while the music slider controls the active track.
static void set_audio_state(bool paused, float effects, float music) {
 const int enabled_volume = effects > 0.f ? 100 : 0;
 if (g_ui) g_ui->global_volume = enabled_volume; // Existing game sounds retain their start gain.
 std::lock_guard<std::mutex> lock(naudio::mutex);
 naudio::paused=paused;
 naudio::effects=effects;
 const int percent=std::clamp(int(std::round(music*100.f)),0,100);
 const float gain=percent ? naudio::game_effect_gain(percent-1,1.f) : 0.f;
 naudio::configured_music_volume224(gain);
}
static int value_query(int id,int n){
 if(id==223)return g_campaign?g_campaign->scripted_portrait223(n):openbw_portrait_for_type(n);
 if(id==79)return g_ui && g_ui->unit_speech_muted();
 if(id==78)return g_ui?int(g_ui->sound_listener_race()):int(bwgame::race_t::terran);
 if(id==77)return g_ui?g_ui->status_duration_ms():3500;
 if(id==76)return hard_campaign_available217()?g_campaign->voice_mute_scope219():0;
 if(id==75)return hard_campaign_available217()?int(g_campaign->hard_campaign_ai217):-1;
 if(id==74){
  if(!g_ui||n<0||n>=8)return 0;
  if(retail_active200){
   const int color=retail_lan200::room_colors[n];
   if(color>=12&&color<22)return int(0xff000000u|retail_lan200::extended_colors203[color-12]);
  }
  const size_t at=4u*g_ui->minimap_player_color101(unsigned(n));
  const auto& palette=g_ui->tileset_img.wpe;
  if(at+2>=palette.size())return 0;
  return int(0xff000000u|(uint32_t(palette[at])<<16)|(uint32_t(palette[at+1])<<8)|palette[at+2]);
 }
 if(id==73)return personal_apm198()&&!native_replay::is_active()?(n?local_apm198.frames():local_apm198.value()):-1;
 if(id==72){if(!g_ui||!native_replay::is_active()||n<0||n>=8)return 0;native_replay::replay_apm198.prepare(native_replay::playing);return native_replay::replay_apm198.value(n,g_ui->st.current_frame);}
if(id==69)return net_can_observe_defeat169();if(id==70)return net_regular_match169()&&g_ui->defeated_observer169;if(id==71)return net_opponents_remain169();if(id==68)return int(render_generation165&0x7fffffffu);if(id==67)return native_diagnostics159::enabled();if(id==64)return g_ui&&g_ui->observer159;if(id==65)return g_ui?g_ui->observer_view159:-1;if(id==66)return g_ui?int(g_ui->observer_players159()):0;if(native_replay::is_active()&&id==0)return 0;switch(id){case 57:{unsigned mask=0;if(g_ui)for(unsigned p=0;p<8;++p)if(g_ui->st.players[p].controller==bwgame::player_t::controller_occupied)mask|=1u<<p;return int(mask)|(g_ui?((g_ui->my_player&255)<<8):0);}
case 64: return g_ui ? g_ui->st.eud95.first_recovery_frame195 : -1;
case 65: return g_ui ? int(g_ui->st.eud95.first_recovery_address195) : 0;
case 66: return g_ui ? int(g_ui->st.eud95.first_recovery_kind195) : 0;
case 63:return g_campaign?g_campaign->selection_portrait144(n):openbw_portrait_for_type(n);case 62:return g_ui&&!g_ui->spectator&&!g_ui->paused&&g_ui->cinematic_skip_available111(g_ui->my_player);case 60:return g_ui?int(g_ui->st.eud95.recovered109):0;case 61:return g_ui?int(g_ui->st.eud95.options109):0;case 56:return g_ui&&g_ui->my_player>=0&&g_ui->my_player<8?g_ui->st.eud_pointer105[g_ui->my_player].flags:0;case 58:return g_campaign?g_campaign->eud105_drop_seconds105():-1;case 59:return g_ui?int(uint32_t(g_ui->st.current_frame)*42u):0;case 54:return retail_active200?retail_lan200::paused:g_ui&&g_ui->game_st.eud_enabled95&&g_ui->st.eud95.game_paused104;case 55:return retail_active200&&g_ui?int(retail_lan200::pauses_left[g_ui->my_player]):g_ui&&g_ui->game_st.eud_enabled95&&g_ui->my_player>=0&&g_ui->my_player<8?g_ui->st.eud95.pause_remaining104[g_ui->my_player]:3;case 50:return g_ui&&n>=0?int(g_ui->eud102_scroll_byte102(unsigned(n))):0;case 51:return g_ui&&g_ui->eud102_scroll_changed102();case 52:return g_ui?g_ui->eud102_resource_delta102().x:0;case 53:return g_ui?g_ui->eud102_resource_delta102().y:0;case 46:return g_ui&&g_ui->playback100.paused;case 47:return g_ui?g_ui->playback100.speed:6;case 48:return g_ui?g_ui->playback100.multiplier:1;case 49:return g_ui?int(g_ui->playback100.revision):0;case 45:if(g_campaign)return g_campaign->eud97_initial_portrait97(n);return n>=0&&n<3?std::array<int,3>{{38,17,60}}[n]:-1;case 44:return g_campaign?g_campaign->eud97_frame_ms97(n>=0?unsigned(n):7):0;case 43:return g_campaign&&g_campaign->game_st.eud_enabled95&&g_campaign->eud96_status_seq==g_campaign->error_seq;case 41:return g_ui&&g_ui->game_st.eud_enabled95;case 42:return g_ui&&n>=0&&n<256&&g_ui->my_player>=0&&g_ui->my_player<8?g_ui->st.eud_keys95[g_ui->my_player][n]:0;case 40:{auto* u=selected_portrait_unit();return u?int(g_ui->get_unit_id(u).raw_value):-1;}case 34:return g_ui&&n>=0&&n<228?g_ui->get_unit_type((bwgame::UnitTypes)n)->unit_map_string_index:0;case 32:return g_campaign&&g_campaign->timer_visible;case 30:return g_ui?g_ui->production_portrait():-1;case 25:return native_replay::is_active();case 26:return native_replay::playing.frames;case 27:return native_replay::viewpoint;case 28:return native_replay::seeking;case 29:return native_replay::seek_target;case 0:return openbw_cursor();case 1:return openbw_selected_type();case 2:return openbw_production_icon();case 3:return openbw_production_kind();case 4:return openbw_production_queue_type(n);case 5:return openbw_selected_race();case 6:return openbw_wire_box();case 7:return openbw_outcome();case 8:return openbw_frame();case 9:return openbw_map_w();case 10:return openbw_map_h();case 11:return openbw_portrait_for_type(n);case 12:return openbw_portrait_talking();case 13:return openbw_map_tileset();case 14:return openbw_minimap_terrain();case 16:return openbw_placement_valid((n>>16)&65535,n&65535);case 17:return openbw_touch_action((n>>16)&65535,n&65535);case 18:return g_ui&&g_ui->show_order_lines;case 19:return int(naudio::position_ms(n));case 20:return nearby_defenders;case 21:return g_ui?g_ui->group_count(n):0;case 22:return g_ui&&g_ui->test_invincible;case 23:return openbw_cursor_box();case 24:return g_ui&&g_ui->test_unlimited_supply;default:return 0;}}
static bool touch_beacon_move(int x,int y){
 if(!g_ui||g_ui->paused||g_ui->campaign_control_lock||g_ui->spectator||g_ui->pending_build||g_ui->targeting)return false;
 auto* beacon=g_ui->select_get_unit_at(g_ui->screen_to_map(x,y));
 if(!beacon||!beacon->sprite||g_ui->unit_hidden_by_fog(beacon)||!g_ui->unit_is_special_beacon(beacon))return false;
 auto* selected=g_ui->primary_selected();
 if(!selected||selected->owner!=g_ui->my_player||g_ui->unit_dying(selected))return false;
 g_ui->refresh_card();
 bool mobile=false;for(const auto& c:g_ui->card)if(c.act==bwgame::play_ui::C_MOVE&&c.enabled)mobile=true;
 if(!mobile)return false;
 // Beacons are destinations, including owned ones. Use their center rather
 // than a unit-target Follow order, which can stop outside the trigger area.
 auto destination=beacon->sprite->position;
 g_ui->sync_selection();g_ui->cmd_order(bwgame::Orders::Move,destination,nullptr,g_ui->key_shift());
 g_ui->show_marker(destination);
 g_ui->play_order_ack(selected);
 return true;
}
// HUD coordinates bypass the zoomed world's smaller minimap input rectangle.
// Only the camera is local; orders still use the standard synchronized stream.
static void minimap_action(int x,int y,bool right){
 if(!g_ui)return;
 bwgame::xy p(std::max(0,std::min(int(g_ui->game_st.map_width)-1,x)),
              std::max(0,std::min(int(g_ui->game_st.map_height)-1,y)));
 if(g_ui->paused||g_ui->campaign_control_lock||g_ui->spectator){if(!right)g_ui->center_on(p);return;}
 if(right){
  if(g_ui->pending_build||g_ui->targeting||g_ui->menu){g_ui->clear_pending();g_ui->targeting=false;g_ui->menu=0;g_ui->refresh_card();return;}
  g_ui->issue_default224(p,true);
 }else if(g_ui->targeting){g_ui->issue_target(p,true);g_ui->targeting=false;}
 else g_ui->center_on(p);
}
static void command(int op,int a,int b,int c,int d){
 if(op==55){bwgame::campaign_ui::show_subtitles222=a!=0;return;}
 if(op==53){if(hard_campaign_available217()&&!naudio::playing(62))g_campaign->finish_paused_voice219(a,b);return;}
 if(op==54){if(hard_campaign_available217())g_campaign->restore_voice_mute219(a,b,c);return;}
 if(op==52){if(hard_campaign_available217())g_campaign->hard_campaign_ai217=a!=0;return;}
 if(op==51){net_observe_defeat169();return;}
 // Cursor and viewport-only operations are already represented by the exact
 // minimap rectangle; HUD selection masks do not change minimap content.
 if(op!=0&&op!=3&&op!=21&&op!=36&&op!=46&&op!=47&&op!=50)minimap_cache165.invalidate();
 if(op==50){native_diagnostics159::recorder().set_enabled(a!=0);native_diagnostics159::reset_game();return;}
 if(op==49){observer_set_view159(a);return;}
 if(op==14&&g_ui&&(g_ui->observer159||g_ui->defeated_observer169||native_replay::is_active())) {
  // A group wireframe may narrow an inspected selection, never reveal an
  // arbitrary unit ID or send a simulation selection/action to a combatant.
  for(auto id:g_ui->current_selection)if(id.raw_value==uint32_t(a)) {
   auto* u=g_ui->get_unit(id);
   if(u&&!g_ui->unit_dying(u)&&!g_ui->unit_hidden_by_fog(u))openbw_debug_select(a,0);
   break;
  }
  return;
 }
 if(g_ui&&(g_ui->observer159||g_ui->defeated_observer169)&&!native_replay::is_active()) {
  if(op==4)d=1;
  if(op==1&&b!=1)return;
  if(op==33&&b!=1)return;
  if(op==37&&c!=0)return;
  switch(op) {
   case 0:case 1:case 2:case 3:case 4:case 5:case 6:case 8:case 19:case 21:
   case 22:case 26:case 32:case 33:case 34:case 36:case 37:case 46:case 47:break;
   default:return;
  }
 }
 // Presentation-only selection mask is refreshed by the host before pointer
 // input. It is valid during replay inspection and never enters lockstep/save.
 if(op==46||op==47){
  if(g_ui){if(op==46)g_ui->selection_occlusion113.clear();
   else if(c>a&&d>b&&g_ui->selection_occlusion113.size()<8192)
    g_ui->selection_occlusion113.push_back({bwgame::xy(a,b),bwgame::xy(c,d)});}
  return;
 }
 if(native_replay::is_active()){
  if(op==31){native_replay::set_view(a);return;}
  if(op==35){
   if(!g_ui)return;g_ui->refresh_card();
   if(a<0||a>=int(g_ui->card.size()))return;
   const auto& entry=g_ui->card[a];
   if(g_ui->command_token(entry)!=b||(entry.act!=bwgame::play_ui::C_EUD_REPLAY100&&entry.act!=bwgame::play_ui::C_EUD_MENU95))return;
   g_ui->run_command(0,a);g_ui->refresh_card();return;
  }
  if(op==41){
   if(!g_ui)return;auto& control=g_ui->playback100;
   if(a==0){if(g_ui->st.current_frame<native_replay::playing.frames||native_replay::seeking)control.action(bwgame::replay_controls100::toggle);}
   else if(a==1)control.action(bwgame::replay_controls100::faster);
   else if(a==2)control.action(bwgame::replay_controls100::slower);
   else if(a==3)control.cycle();
   else if(a==4)control.pause_at_end();
   return;
  }
  if(op==4)d=1;
  if(op==1&&b!=1)return;
  if(op==33&&b!=1)return;
  if(op==37&&c!=0)return;
  if(op==32&&a&&c!=224&&c!=225&&c!=228&&c!=229&&c!=43&&c!=44)return;
  if(op!=0&&op!=1&&op!=3&&op!=4&&op!=5&&op!=6&&op!=8&&op!=19&&op!=21&&op!=22&&op!=26&&op!=27&&op!=28&&op!=32&&op!=33&&op!=34&&op!=36&&op!=37)return;
 }
 if(net_active && ((op>=9&&op<=18&&op!=12)||op==20||op==23||op==29||op==30))return;
 if(g_ui&&(op==9||op==11||op==13||op==15||op==16||op==17||op==18))g_ui->rep_on=false;
 switch(op){
 case 48:diplomacy_command151(unsigned(a),unsigned(b),unsigned(c),unsigned(d));break;
 case 0:openbw_mouse_move(a,b);break;case 1:openbw_mouse_button(a,b,c,d,1);break;case 2:openbw_key(1,a,b);openbw_key(0,a,b);break;case 3:openbw_pan(a,b);break;
 // Desktop input keeps real press/release lifetimes and double-click counts.
 // Coordinates come from op 0; input still uses the existing BW command stream.
 case 32:openbw_key(a!=0,b,c);break;
 case 33:if(g_ui&&(b==1||b==3)){int x,y;g_ui->wnd.get_cursor_pos(&x,&y);openbw_mouse_button(a!=0,b,x,y,c>=2?2:1);}break;
 case 34:openbw_reset_input();openbw_touch_cancel();if(g_ui)g_ui->is_moving_replay_slider=false;break;
 case 38:if(g_ui&&g_ui->game_st.eud_enabled95&&a>=0&&a<256){collect_eud_camera95();g_ui->cmds.eud_key95(a,b!=0);}break;
 case 39:if(g_ui&&g_ui->game_st.eud_enabled95&&a>=0&&a<256){collect_eud_camera95();g_ui->cmds.eud_pulse95(a);}break;
 case 40:clear_eud_input95();break;
 case 43:if(retail_active200)retail_lan200::request_pause(a!=0);else if(g_ui&&g_campaign&&g_ui->game_st.eud_enabled95&&!native_replay::is_active())g_ui->cmds.bare(a?16:17);break;
 case 44:collect_eud_pointer105(unsigned(a),b,c,d!=0);break;
 case 45:if(g_ui&&g_campaign&&g_campaign->network_scenario)g_ui->cmd_eud_chat_recipients105(unsigned(a),unsigned(b));break;
 case 42:if(g_ui&&g_campaign)g_ui->cmd_eud_chat_mode101(a?(g_campaign->network_scenario?2u:1u):0u);break;
 case 35:openbw_command_button(a,b);break;
 case 37:minimap_action(a,b,c!=0);break;
 // UI-only camera movement: never changes selection, issues an order, or writes
 // to the shared simulation command stream. Also available while viewing replays.
 case 36:if(auto* u=selected_portrait_unit())if(a>0&&g_ui->get_unit_id(u).raw_value==uint32_t(a))g_ui->center_on(u->sprite->position);break;
 case 4:{
  if(!d&&touch_beacon_move(a,b))break;
  if (g_ui) if (auto* near=g_ui->touch_selection_near(a,b,std::max(0,int(touch_radius/std::max(.5,g_ui->minimap_scale))),d!=0)) {
   bool shift=g_ui->key_shift();
   if((c || g_ui->key_ctrl()) && near->owner==g_ui->my_player && !g_ui->ut_building(near)) {
    if(!shift)g_ui->current_selection_clear();
    bwgame::a_vector<bwgame::unit_t*> candidates;
    for(auto* other:g_ui->find_units({g_ui->screen_pos,g_ui->screen_pos+bwgame::xy(g_ui->view_width,g_ui->view_height)}))
     if(other!=near && other->owner==near->owner && other->unit_type==near->unit_type
       && g_ui->unit_can_be_selected(other) && !g_ui->unit_hidden_by_fog(other))candidates.push_back(other);
    g_ui->add_area_selection216(candidates,near);
   } else g_ui->select_clicked_unit220(near,shift);
   g_ui->on_selection(c!=0);break;
  }
  int action=d?0:openbw_touch_action(a,b);
  if(g_ui && action!=2 && !touch_ground_orders) {
   auto* hit=g_ui->select_get_unit_at(g_ui->screen_to_map(a,b));
   if(!hit||g_ui->unit_hidden_by_fog(hit))action=0;
  }
  if(action==3 && touch_attack_move)openbw_touch_attack();int button=(action==1 || (action==3 && !touch_attack_move))?3:1;openbw_mouse_move(a,b);openbw_mouse_button(1,button,a,b,c?2:1);openbw_mouse_button(0,button,a,b,c?2:1);break;}
 case 22:touch_radius=std::max(0,std::min(40,a));touch_attack_move=b!=0;touch_ground_orders=c!=0;break;
 case 23:nearby_defenders=a!=0;if(g_campaign&&!g_campaign->use_map_settings&&g_campaign->base_defence_enabled!=nearby_defenders){g_campaign->base_defence_enabled=nearby_defenders;if(!nearby_defenders)g_campaign->defence_alerts={};if(g_ui->st.current_frame)g_ui->rep_on=false;else native_replay::begin();}break;
 case 26:if(g_ui)g_ui->host_controls_edge_scroll=a!=0;break;
 // Larva behavior belongs to immutable Match Options, never global controls.
 case 27:case 28:break;
 case 29:if(g_ui)g_ui->set_test_invincible(a!=0);break;
 case 30:if(g_ui)g_ui->set_test_unlimited_supply(a!=0);break;
 case 25:if(g_ui && !g_ui->paused && !g_ui->campaign_control_lock && a>=0 && a<10){g_ui->clear_pending();if(b)g_ui->assign_group(a);else g_ui->recall_group(a);}break;
 case 24:if(g_ui){g_ui->sync_selection();g_ui->cmds.unload(uint32_t(a));}break;
 case 5:openbw_touch_cancel();break;case 6:openbw_set_paused(a);break;case 7:openbw_cancel(a);break;case 8:openbw_set_minimap_terrain(a);break;case 9:openbw_test_money();break;case 10:openbw_test_instant(a);break;case 11:openbw_reveal_map();break;case 12:openbw_resign();break;case 13:openbw_debug_outcome(a);break;case 14:openbw_debug_select(a,b);break;case 15:openbw_debug_set_life(a,b,c);break;case 16:openbw_debug_kill(a);break;case 17:openbw_debug_resources(a,b);break;case 18:openbw_debug_warp(a,b,c);break;case 19:openbw_set_order_lines(a);break;case 21:if(g_ui){g_ui->hud_bottom_inset=std::max(0,a);g_ui->clamp_viewport();if(g_campaign&&(g_ui->game_st.eud_enabled95||g_campaign->scenario_camera_recording111())&&g_campaign->eud95_camera_baseline_valid)g_campaign->eud95_note_camera95();}break;case 20:custom_bot_slot=std::max(-1,std::min(7,a));custom_ai_race=std::max(0,std::min(2,b));g_terran_ai_level=bwgame::clamp_ai_difficulty112(c);g_skirmish_expansion=d!=1;break;
 }}
struct Movie {bwgame::a_vector<uint8_t> bytes;smk handle=nullptr;unsigned long width=0,height=0,frames=0,current=0;double us=100000;bool audio=false;std::vector<uint8_t> rgba;~Movie(){if(audio)naudio::stop(60);if(handle)smk_close(handle);}};
static std::array<std::unique_ptr<Movie>,24> movies;
static int open_movie(const uint8_t* data,size_t size,bool audio=false){
 int slot=-1;for(int i=0;i<24;i++)if(!movies[i]){slot=i;break;}if(slot<0)throw std::runtime_error("Too many movie streams");
 if(size<104||size>128*1024*1024||(memcmp(data,"SMK2",4)&&memcmp(data,"SMK4",4)))throw std::runtime_error("Invalid movie");
 auto m=std::unique_ptr<Movie>(new Movie);m->audio=audio;m->handle=smk_open_memory(data,size);if(!m->handle)throw std::runtime_error("Cannot decode Smacker video");
 unsigned char scale=0;smk_info_video(m->handle,&m->width,&m->height,&scale);smk_info_all(m->handle,nullptr,&m->frames,&m->us);
 if(m->width>1024||m->height>768||!m->width||!m->height||!m->frames)throw std::runtime_error("Unsupported movie dimensions");
 if(audio){unsigned char mask=0,ch[7]={},bits[7]={};unsigned long rates[7]={};smk_info_audio(m->handle,&mask,ch,bits,rates);
  for(int track=0;track<7;track++)if(mask&(1<<track)){
   if(ch[track]<1||ch[track]>2||(bits[track]!=8&&bits[track]!=16)||rates[track]<8000||rates[track]>48000)throw std::runtime_error("Unsupported movie audio");
   auto clip=std::make_shared<naudio::Clip>();clip->rate=rates[track];clip->channels=ch[track];smk_enable_all(m->handle,1<<track);smk_first(m->handle);
   for(unsigned long frame=0;frame<m->frames;frame++){const auto* pcm=smk_get_audio(m->handle,track);size_t n=smk_get_audio_size(m->handle,track)/(bits[track]/8);if(n>8*1024*1024||clip->pcm.size()+n>64*1024*1024)throw std::runtime_error("Movie audio is too long");for(size_t i=0;i<n;i++)clip->pcm.push_back(bits[track]==16?int16_t(naudio::u16(pcm+i*2))/32768.f:(int(pcm[i])-128)/128.f);if(frame+1<m->frames&&smk_next(m->handle)<0)break;}
   if(!clip->pcm.empty())naudio::play_clip(clip,60);break;
  }
 }
 smk_enable_all(m->handle,SMK_VIDEO_TRACK);smk_first(m->handle);m->rgba.resize(m->width*m->height*4);movies[slot]=std::move(m);return slot;
}
static Movie* movie_frame(int id,double time,bool loop){
 if(id<0||id>=24||!movies[id])return nullptr;auto* m=movies[id].get();unsigned long f=(unsigned long)(std::max(0.,time)*1000/std::max(1000.,m->us));f=loop?f%m->frames:std::min(f,m->frames-1);
 if(f<m->current){smk_first(m->handle);m->current=0;}while(m->current<f){if(smk_next(m->handle)<0)break;++m->current;}
 const auto* p=smk_get_palette(m->handle);const auto* b=smk_get_video(m->handle);for(size_t i=0;i<m->width*m->height;i++){int k=b[i]*3;m->rgba[4*i]=p[k];m->rgba[4*i+1]=p[k+1];m->rgba[4*i+2]=p[k+2];m->rgba[4*i+3]=m->audio||b[i]?255:0;}return m;
}
#ifdef __ANDROID__
#include <jni.h>
#include <android/bitmap.h>
#include "remastered/casc_import.h"
#define JNI(name) extern "C" JNIEXPORT
static void fail(JNIEnv* e,const std::exception& ex){e->ThrowNew(e->FindClass("java/lang/IllegalStateException"),ex.what());}
static std::string utf(JNIEnv* e,jstring s){if(!s)return "";const char* p=e->GetStringUTFChars(s,nullptr);std::string out(p);e->ReleaseStringUTFChars(s,p);return out;}
static jbyteArray bytes(JNIEnv* e,const uint8_t* p,size_t n){jbyteArray a=e->NewByteArray(n);if(n)e->SetByteArrayRegion(a,0,n,(const jbyte*)p);return a;}
static void bitmap(JNIEnv* e,jobject target,const uint8_t* p,int w,int h){if(!target||!p)return;AndroidBitmapInfo info;if(AndroidBitmap_getInfo(e,target,&info)||info.width!=unsigned(w)||info.height!=unsigned(h)||info.format!=ANDROID_BITMAP_FORMAT_RGBA_8888)throw std::runtime_error("Bitmap dimensions differ");void* out=nullptr;if(AndroidBitmap_lockPixels(e,target,&out))throw std::runtime_error("Bitmap is unavailable");for(int y=0;y<h;y++)memcpy((uint8_t*)out+y*info.stride,p+size_t(y)*w*4,size_t(w)*4);AndroidBitmap_unlockPixels(e,target);}
// App options queue these callbacks on the same thread as engine rendering.
// GPU objects are trimmed separately through the owning EGL presenter.
// A weak reference never keeps a retired/recycled HUD bitmap alive. Retain it
// across repeated display frames to avoid marking unchanged pixels dirty.
static jweak minimap_bitmap165=nullptr;
static uint64_t minimap_bitmap_version165=0;
static void release_minimap_bitmap165(JNIEnv* e) {
 if(minimap_bitmap165)e->DeleteWeakGlobalRef(minimap_bitmap165);
 minimap_bitmap165=nullptr;minimap_bitmap_version165=0;
}
JNI(setGraphicsMemoryProfile) void JNICALL Java_org_openbw_androidtest_NativeBridge_setGraphicsMemoryProfile(
    JNIEnv* e,jclass,jint profile) {
    try {
        set_graphics_memory_profile133(profile);
    }catch(const std::exception& ex){fail(e,ex);}
}
JNI(trimGraphicsMemory) void JNICALL Java_org_openbw_androidtest_NativeBridge_trimGraphicsMemory(JNIEnv* e,jclass) {
    try {
        trim_graphics_memory133();
    }catch(const std::exception& ex){fail(e,ex);}
}
JNI(graphicsMemoryStats136) jlongArray JNICALL Java_org_openbw_androidtest_NativeBridge_graphicsMemoryStats136(JNIEnv* e,jclass) {
    try {
        const auto counters = graphics_memory_stats136();
        std::array<jlong,32> values{};
        for(size_t i=0;i<counters.size();++i)values[i]=jlong(counters[i]);
        jlongArray result=e->NewLongArray(jsize(counters.size()));
        if(result)e->SetLongArrayRegion(result,0,jsize(counters.size()),values.data());
        return result;
    }catch(const std::exception&){return nullptr;}
}
JNI(hd2SpriteIds) jintArray JNICALL Java_org_openbw_androidtest_NativeBridge_hd2SpriteIds(JNIEnv* e, jclass) {
    namespace hd2 = stardroid::remastered::live;
    jint ids[hd2::body_count];
    for (size_t i = 0; i < hd2::body_count; ++i) ids[i] = static_cast<jint>(hd2::bodies[i].id);
    jintArray result = e->NewIntArray(static_cast<jsize>(hd2::body_count));
    if (result) e->SetIntArrayRegion(result, 0, static_cast<jsize>(hd2::body_count), ids);
    return result;
}
JNI(validateHd2Sprites) jint JNICALL Java_org_openbw_androidtest_NativeBridge_validateHd2Sprites(JNIEnv* e, jclass, jstring directory) {
    try { return validate_hd2_sprites(utf(e, directory)); }
    catch (const std::exception& error) { fail(e, error); return -1; }
}
JNI(importRemasteredData) jint JNICALL Java_org_openbw_androidtest_NativeBridge_importRemasteredData(
    JNIEnv* e, jclass, jstring installation, jstring output, jobject progress) {
    try {
        if (!installation || !output || !progress) throw std::runtime_error("Missing import input");
        jclass progress_class = e->GetObjectClass(progress);
        jmethodID update = e->GetMethodID(progress_class, "update", "(Ljava/lang/String;JJ)Z");
        e->DeleteLocalRef(progress_class);
        if (!update || e->ExceptionCheck()) return -1;
        auto result = stardroid::remastered::import_installation(utf(e, installation), utf(e, output),
            [&](size_t done, size_t total, uint64_t bytes_done, uint64_t bytes_total, const std::string&) {
                if (e->ExceptionCheck()) return false;
                jstring message = e->NewStringUTF("Importing Remastered graphics…");
                if (!message) return false;
                jboolean keep_going = e->CallBooleanMethod(progress, update, message,
                    static_cast<jlong>(bytes_total ? bytes_done : done),
                    static_cast<jlong>(bytes_total ? bytes_total : total));
                e->DeleteLocalRef(message);
                return !e->ExceptionCheck() && keep_going == JNI_TRUE;
            });
        if (e->ExceptionCheck()) return -1;
        if (!result.success) throw std::runtime_error(result.cancelled
            ? "Import cancelled. Your previous graphics are unchanged." : result.error);
        return static_cast<jint>(result.files);
    } catch (const std::exception& error) {
        if (!e->ExceptionCheck()) e->ThrowNew(e->FindClass("java/io/IOException"), error.what());
        return -1;
    }
}
JNI(setHd2Sprites) jint JNICALL Java_org_openbw_androidtest_NativeBridge_setHd2Sprites(JNIEnv* e, jclass, jstring directory, jboolean enabled) {
    try { return set_hd2_sprites(utf(e, directory), enabled == JNI_TRUE); }
    catch (const std::exception& error) { fail(e, error); return -1; }
}
JNI(setHd2StructureSkin) jint JNICALL Java_org_openbw_androidtest_NativeBridge_setHd2StructureSkin(JNIEnv* e, jclass, jstring directory, jboolean enabled, jstring structures, jint styles) {
    try { return set_hd2_sprites(utf(e, directory), enabled == JNI_TRUE, utf(e, structures), unsigned(styles) & 7); }
    catch (const std::exception& error) { fail(e, error); return -1; }
}
static std::atomic<bool> bloom_enabled204{false};
JNI(setRemasteredBloom204) void JNICALL Java_org_openbw_androidtest_NativeBridge_setRemasteredBloom204(JNIEnv*, jclass, jboolean enabled) {
    bloom_enabled204.store(enabled == JNI_TRUE,std::memory_order_relaxed);
}
JNI(setRemasteredEffects) void JNICALL Java_org_openbw_androidtest_NativeBridge_setRemasteredEffects(JNIEnv*, jclass, jboolean enabled) {
    stardroid::remastered::live::enhanced_effects.store(enabled == JNI_TRUE, std::memory_order_relaxed);
}
JNI(setContentLanguages149) void JNICALL Java_org_openbw_androidtest_NativeBridge_setContentLanguages149(
    JNIEnv* e,jclass,jstring generation,jobjectArray text,jobjectArray media,jobjectArray preferredCoreUnitFiles) {
    try {
        auto values = [&](jobjectArray array,jsize limit) {
            std::vector<std::string> result;
            if (!array) return result;
            const jsize count=e->GetArrayLength(array);
            if(count>limit)throw std::runtime_error("Content selection exceeds limit");
            for(jsize i=0;i<count;++i){
                auto value=static_cast<jstring>(e->GetObjectArrayElement(array,i));
                result.push_back(value?utf(e,value):std::string());
                if(value)e->DeleteLocalRef(value);
            }
            return result;
        };
        auto root=generation?utf(e,generation):std::string();
        if(root.size()>4096)throw std::runtime_error("Invalid content path");
        set_content_languages149(root,values(text,32),values(media,32),values(preferredCoreUnitFiles,2048));
    }catch(const std::exception& x){fail(e,x);}
}
JNI(open) void JNICALL Java_org_openbw_androidtest_NativeBridge_open(JNIEnv* e,jclass,jint i,jstring path){try{open_archive(i,utf(e,path));}catch(const std::exception& x){fail(e,x);}}
JNI(close) void JNICALL Java_org_openbw_androidtest_NativeBridge_close(JNIEnv* e,jclass){release_minimap_bitmap165(e);close_game();set_content_languages149("",{},{});set_hd2_sprites("",false);for(auto& m:movies)m.reset();for(int i=0;i<11;i++){readers[i].reset();archives[i].close();}naudio::clear();}
JNI(setCampaignAudioBinding193) void JNICALL Java_org_openbw_androidtest_NativeBridge_setCampaignAudioBinding193(JNIEnv*,jclass,jint binding){set_campaign_audio_binding193(binding);}
JNI(init) void JNICALL Java_org_openbw_androidtest_NativeBridge_init(JNIEnv* e,jclass,jint w,jint h,jint code,jint race){try{close_game();if(code>0)openbw_init_campaign(w,h,code);else {
 if(custom_bot_slot>0)openbw_init_race_ai(w,h,race,custom_bot_slot,custom_ai_race);
 else openbw_init(w,h,race,0);
 }if(g_campaign)g_campaign->base_defence_enabled=nearby_defenders;openbw_set_external_cursor(1);openbw_mouse_move(-100,-100);}catch(const std::exception& x){close_game();fail(e,x);}}
static std::vector<uint8_t> net_java_bytes(JNIEnv* e,jbyteArray a,size_t limit=16384) {
 if(!a||size_t(e->GetArrayLength(a))>limit)throw std::runtime_error("Invalid byte payload size");
 std::vector<uint8_t> b(e->GetArrayLength(a));if(!b.empty())e->GetByteArrayRegion(a,0,b.size(),(jbyte*)b.data());return b;
}
JNI(scrInit200) jintArray JNICALL Java_org_openbw_androidtest_NativeBridge_scrInit200(JNIEnv* e,jclass,jstring path,jint slot,jintArray races,jlong seed){try{
 if(!path||!races||e->GetArrayLength(races)!=2||seed<0||uint64_t(seed)>0xffffffffu)throw std::runtime_error("Invalid PC LAN setup.");
 jint pair[2];e->GetIntArrayRegion(races,0,2,pair);
 open_archive(3,utf(e,path));retail_lan200::start(slot,pair[0],pair[1],uint32_t(seed));
 jint dimensions[]={jint(g_ui->game_st.map_tile_width),jint(g_ui->game_st.map_tile_height)};
 auto result=e->NewIntArray(2);if(result)e->SetIntArrayRegion(result,0,2,dimensions);return result;
 }catch(const std::exception& x){close_game();fail(e,x);return nullptr;}}
JNI(scrLocalTurn200) jbyteArray JNICALL Java_org_openbw_androidtest_NativeBridge_scrLocalTurn200(JNIEnv* e,jclass,jint update,jint row){try{
 auto data=retail_lan200::local(update,row);return bytes(e,data.data(),data.size());
 }catch(const std::exception& x){fail(e,x);return nullptr;}}
JNI(scrApplyTurn200) void JNICALL Java_org_openbw_androidtest_NativeBridge_scrApplyTurn200(JNIEnv* e,jclass,jint turn,jbyteArray first,jbyteArray second){try{
 retail_lan200::apply(turn,net_java_bytes(e,first),net_java_bytes(e,second));
 }catch(const std::exception& x){fail(e,x);}}
JNI(scrInit201) jintArray JNICALL Java_org_openbw_androidtest_NativeBridge_scrInit201(
 JNIEnv* e,jclass,jstring path,jint slot,jintArray peers,jintArray races,jintArray controllers,
 jintArray teams,jintArray colors,jint mode,jint speed,jint rate,jlong seed){try{
 if(!path||!peers||e->GetArrayLength(peers)<2||e->GetArrayLength(peers)>8||seed<0||uint64_t(seed)>0xffffffffu)
  throw std::runtime_error("Invalid PC LAN setup.");
 auto slots=[&](jintArray input){
  if(!input||e->GetArrayLength(input)!=8)throw std::runtime_error("Invalid PC LAN slot data.");
  retail_lan200::slots_t result{};e->GetIntArrayRegion(input,0,8,result.data());return result;
 };
 std::vector<int> peer_slots(e->GetArrayLength(peers));e->GetIntArrayRegion(peers,0,peer_slots.size(),peer_slots.data());
 const auto r=slots(races),c=slots(controllers),t=slots(teams);
 const auto palette=colors?slots(colors):retail_lan200::slots_t{};
 open_archive(3,utf(e,path));
 retail_lan200::start_room(slot,peer_slots,r,c,t,colors?&palette:nullptr,mode,speed,rate,uint32_t(seed));
 jint values[]={jint(g_ui->game_st.map_tile_width),jint(g_ui->game_st.map_tile_height),jint(g_ui->my_race)};
 auto result=e->NewIntArray(3);if(result)e->SetIntArrayRegion(result,0,3,values);return result;
 }catch(const std::exception& x){close_game();fail(e,x);return nullptr;}}
static void apply_pc_streams(JNIEnv* e,int turn,jobjectArray commands,const std::vector<retail_lan200::departure>& departures){
 if(!commands||e->GetArrayLength(commands)!=8)throw std::runtime_error("Invalid PC LAN turn roster.");
 std::array<retail_lan200::bytes_t,8> buffers;retail_lan200::streams_t streams{};
 for(int slot=0;slot<8;++slot){
  auto input=static_cast<jbyteArray>(e->GetObjectArrayElement(commands,slot));if(!input)continue;
  buffers[slot]=net_java_bytes(e,input,500);e->DeleteLocalRef(input);streams[slot]=&buffers[slot];
 }
 retail_lan200::apply_room(turn,streams,departures);
}
JNI(scrApplyTurn201) void JNICALL Java_org_openbw_androidtest_NativeBridge_scrApplyTurn201(
 JNIEnv* e,jclass,jint turn,jobjectArray commands){try{apply_pc_streams(e,turn,commands,{});}
 catch(const std::exception& x){fail(e,x);}}
JNI(scrApplyTurn202) void JNICALL Java_org_openbw_androidtest_NativeBridge_scrApplyTurn202(
 JNIEnv* e,jclass,jint turn,jobjectArray commands,jintArray slots,jintArray reasons){try{
 if(!slots||!reasons||e->GetArrayLength(slots)!=e->GetArrayLength(reasons)||e->GetArrayLength(slots)>8)
  throw std::runtime_error("Invalid PC LAN departure list.");
 int count=e->GetArrayLength(slots);std::array<jint,8> ids{},why{};
 e->GetIntArrayRegion(slots,0,count,ids.data());e->GetIntArrayRegion(reasons,0,count,why.data());
 std::vector<retail_lan200::departure> departures;
 for(int n=0;n<count;++n)departures.push_back({ids[n],why[n]});
 apply_pc_streams(e,turn,commands,departures);
 }catch(const std::exception& x){fail(e,x);}}
JNI(multiplayerInit) jlongArray JNICALL Java_org_openbw_androidtest_NativeBridge_multiplayerInit(JNIEnv* e,jclass,jint w,jint h,jint slot,jint first,jint second,jboolean expansion){try{
 net_init(w,h,slot,first,second,expansion);jlong values[]={jlong(net_assets()),jlong(net_hash())};auto a=e->NewLongArray(2);e->SetLongArrayRegion(a,0,2,values);return a;
 }catch(const std::exception& x){close_game();fail(e,x);return nullptr;}}
JNI(configuredInit) jlongArray JNICALL Java_org_openbw_androidtest_NativeBridge_configuredInit(JNIEnv* e,jclass,jint slot,jintArray r,jintArray c,jint level,jboolean expansion,jboolean ffa,jboolean network,jintArray team,jboolean teamGame,jboolean heroes,jboolean useMapSettings,jintArray color,jobjectArray playerNames,jint hostSlot,jint eudTiming,jint eudOptions,jint matchOptions,jboolean localObserver159){try {
 if(matchOptions<0||matchOptions>15)throw std::runtime_error("Invalid Match Options");
 if(hostSlot<0||hostSlot>=8)throw std::runtime_error("Invalid shared host slot");
 if(eudOptions<0||eudOptions>3||(!useMapSettings&&eudOptions!=0))throw std::runtime_error("Invalid EUD options");
 if(eudTiming<0||eudTiming>2||(!useMapSettings&&eudTiming!=0))throw std::runtime_error("Invalid EUD timing setting");
 if(!r||!c||e->GetArrayLength(r)!=8||e->GetArrayLength(c)!=8)throw std::runtime_error("Invalid player slots");
 jint races[8],controllers[8];e->GetIntArrayRegion(r,0,8,races);e->GetIntArrayRegion(c,0,8,controllers);
 if(!team||e->GetArrayLength(team)!=8)throw std::runtime_error("Invalid teams");
 jint teams[8];e->GetIntArrayRegion(team,0,8,teams);
 if(!color||e->GetArrayLength(color)!=8)throw std::runtime_error("Invalid player colors");
 jint colors[8];e->GetIntArrayRegion(color,0,8,colors);
 if(!playerNames||e->GetArrayLength(playerNames)!=8)throw std::runtime_error("Invalid player names");
 std::array<std::string,8> names;
 for(int i=0;i<8;i++) {
  auto item=(jbyteArray)e->GetObjectArrayElement(playerNames,i);
  auto raw=net_java_bytes(e,item,24);e->DeleteLocalRef(item);
  names[i].assign(raw.begin(),raw.end());
 }
 configured_init(640,480,slot,races,controllers,level,expansion,ffa,network,teams,teamGame,heroes,useMapSettings,colors,&names,hostSlot,unsigned(eudTiming),24,unsigned(eudOptions),unsigned(matchOptions),localObserver159);
 jlong values[]={jlong(net_assets()),network?jlong(net_hash()):0};auto a=e->NewLongArray(2);e->SetLongArrayRegion(a,0,2,values);return a;
 }catch(const std::exception& x){close_game();fail(e,x);return nullptr;}}
JNI(multiplayerSave) jbyteArray JNICALL Java_org_openbw_androidtest_NativeBridge_multiplayerSave(JNIEnv* e,jclass){try{auto data=net_save();return bytes(e,data.data(),data.size());}catch(const std::exception& x){fail(e,x);return nullptr;}}
JNI(multiplayerRestore) void JNICALL Java_org_openbw_androidtest_NativeBridge_multiplayerRestore(JNIEnv* e,jclass,jbyteArray b){try {
 invalidate_render_caches165();
 if(!b||e->GetArrayLength(b)>native_save::MAX_BYTES)throw std::runtime_error("Invalid saved game");std::vector<uint8_t> data(e->GetArrayLength(b));e->GetByteArrayRegion(b,0,data.size(),(jbyte*)data.data());net_restore(data);
 }catch(const std::exception& x){fail(e,x);}}
JNI(multiplayerCollect) jbyteArray JNICALL Java_org_openbw_androidtest_NativeBridge_multiplayerCollect(JNIEnv* e,jclass){try{
 if(!net_active||!g_ui)throw std::runtime_error("No multiplayer game");if(g_ui->observer159){g_ui->outgoing.clear();return e->NewByteArray(0);}collect_eud_camera95();auto& b=g_ui->outgoing;net_validate(b.data(),b.size());auto a=bytes(e,b.data(),b.size());b.clear();return a;
 }catch(const std::exception& x){fail(e,x);return nullptr;}}
JNI(eudChat) void JNICALL Java_org_openbw_androidtest_NativeBridge_eudChat(JNIEnv* e,jclass,jbyteArray message){try{
 if(!g_ui||g_ui->observer159||native_replay::is_active())return;
 auto text=net_java_bytes(e,message,1024);g_ui->cmd_eud_chat96(text.data(),text.size());
 }catch(const std::exception& x){fail(e,x);}}
JNI(multiplayerHash) jlong JNICALL Java_org_openbw_androidtest_NativeBridge_multiplayerHash(JNIEnv* e,jclass){try{return net_hash();}catch(const std::exception& x){fail(e,x);return 0;}}
JNI(multiplayerApply) void JNICALL Java_org_openbw_androidtest_NativeBridge_multiplayerApply(JNIEnv* e,jclass,jbyteArray a,jbyteArray b){try{
 minimap_cache165.invalidate();
 auto first=net_java_bytes(e,a),second=net_java_bytes(e,b);net_apply(first.data(),first.size(),second.data(),second.size());
 }catch(const std::exception& x){fail(e,x);}}
JNI(multiplayerApplyAll) void JNICALL Java_org_openbw_androidtest_NativeBridge_multiplayerApplyAll(JNIEnv* e,jclass,jobjectArray batches){try {
 if(!batches||e->GetArrayLength(batches)!=8)throw std::runtime_error("Invalid multiplayer slots");
 std::array<std::vector<uint8_t>,8> commands;
 for(int i=0;i<8;i++){auto a=(jbyteArray)e->GetObjectArrayElement(batches,i);commands[i]=net_java_bytes(e,a);e->DeleteLocalRef(a);}
 minimap_cache165.invalidate();
 net_apply_all(commands);
 }catch(const std::exception& x){fail(e,x);}}
JNI(multiplayerStep) void JNICALL Java_org_openbw_androidtest_NativeBridge_multiplayerStep(JNIEnv* e,jclass){try{net_step();}catch(const std::exception& x){fail(e,x);}}
JNI(multiplayerPeerLeft) void JNICALL Java_org_openbw_androidtest_NativeBridge_multiplayerPeerLeft(JNIEnv* e,jclass){try{minimap_cache165.invalidate();net_peer_left();}catch(const std::exception& x){fail(e,x);}}
JNI(resize) void JNICALL Java_org_openbw_androidtest_NativeBridge_resize(JNIEnv* e,jclass,jint w,jint h,jdouble scale){try{openbw_resize(w,h);openbw_set_view_scale(scale);}catch(const std::exception& x){fail(e,x);}}
JNI(step) void JNICALL Java_org_openbw_androidtest_NativeBridge_step(JNIEnv* e,jclass){try{if(!native_replay::seeking)native_step();}catch(const std::exception& x){fail(e,x);}}
JNI(frame) void JNICALL Java_org_openbw_androidtest_NativeBridge_frame(JNIEnv* e, jclass, jobject target,
                                                                       jint steps, jdouble time) {
    try {
        if (native_replay::seeking) { invalidate_render_caches165(); native_replay::pump_seek(); }
        else for (int i = 0; i < steps; ++i) native_step();
        if (!target || !g_ui) { render_world_pixels(nullptr, 0, 0, 0, time); return; }
        AndroidBitmapInfo info{};
        if (AndroidBitmap_getInfo(e, target, &info) || info.format != ANDROID_BITMAP_FORMAT_RGBA_8888)
            throw std::runtime_error("Battlefield needs an RGBA bitmap");
        void* pixels = nullptr;
        if (AndroidBitmap_lockPixels(e, target, &pixels)) throw std::runtime_error("Battlefield bitmap is unavailable");
        try {
            render_world_pixels(static_cast<uint8_t*>(pixels), info.stride, info.width, info.height, time);
        } catch (...) {
            AndroidBitmap_unlockPixels(e, target);
            throw;
        }
        AndroidBitmap_unlockPixels(e, target);
    } catch (const std::exception& ex) { fail(e, ex); }
}
// Render-only failures never repeat simulation steps. Java redraws this same
// game state through frame(bitmap, 0, time) after a false result.
static std::string gpu_renderer_error132;
JNI(nativeFrameGpu) jboolean JNICALL Java_org_openbw_androidtest_GpuPresenter132_nativeFrameGpu(
    JNIEnv* e,jclass,jint steps,jdouble time) {
    gpu_renderer_error132.clear();
    try {
        if(native_replay::seeking){invalidate_render_caches165();native_replay::pump_seek();}
        else for(int i=0;i<steps;++i)native_step();
    }catch(const std::exception& ex){fail(e,ex);return false;}
    if(!g_ui || !glGetString(GL_VERSION) || g_ui->use_new_images)return false;
    try {
        g_ui->external_minimap=true;
        g_ui->hd2_output_requested=true;
        g_ui->hd2_visible_height=stardroid::remastered::live::hud_visible_rows(
            openbw_framebuffer_height(),g_ui->hud_bottom_inset>0);
        stardroid::gpu::set_bloom204(bloom_enabled204.load(std::memory_order_relaxed) &&
            stardroid::remastered::live::enhanced_effects.load(std::memory_order_relaxed));
        stardroid::gpu::use_automatic_optimizations166(static_cast<float>(g_ui->minimap_scale),
            stardroid::remastered::live::enhanced_effects.load(std::memory_order_relaxed));
        stardroid::remastered::live::SceneScope scope(&stardroid::gpu::scene());
        stardroid::gpu::DiagnosticFrame198 gpuTiming;
        native_diagnostics159::Scope timer159(native_diagnostics159::Stage::World,g_ui->st.current_frame);
        native_diagnostics159::poll(g_ui,g_campaign);
        openbw_render(time);
        stardroid::gpu::scene().flush();
        stardroid::gpu::resolve_bloom204(); // Unfogged observer and replay views.
        return stardroid::gpu::valid();
    }catch(const stardroid::gpu::ContextLost& ex){
        gpu_renderer_error132=ex.what();
        stardroid::gpu::abandon();
        return false;
    }catch(const stardroid::gpu::Error& ex){
        gpu_renderer_error132=ex.what();
        stardroid::gpu::release();
        return false;
    }catch(const std::bad_alloc&){
        gpu_renderer_error132="GPU rendering ran out of memory.";
        stardroid::gpu::release();
        return false;
    }catch(const std::exception& ex){fail(e,ex);return false;}
}
JNI(nativeRendererError) jstring JNICALL Java_org_openbw_androidtest_GpuPresenter132_nativeRendererError(JNIEnv* e,jclass){
    if(gpu_renderer_error132.empty())return nullptr;
    auto text=std::move(gpu_renderer_error132);gpu_renderer_error132.clear();return e->NewStringUTF(text.c_str());
}
JNI(text) jstring JNICALL Java_org_openbw_androidtest_NativeBridge_text(JNIEnv* e,jclass,jint id){try{return e->NewStringUTF(text_query(id));}catch(const std::exception& x){fail(e,x);return nullptr;}}
JNI(rawText) jbyteArray JNICALL Java_org_openbw_androidtest_NativeBridge_rawText(JNIEnv* e,jclass,jint id){try{const char* s=text_query(id);return bytes(e,reinterpret_cast<const uint8_t*>(s),strlen(s));}catch(const std::exception& x){fail(e,x);return nullptr;}}
// Independent reader: background map imports never replace the live game's archive.
JNI(mapScenario) jbyteArray JNICALL Java_org_openbw_androidtest_NativeBridge_mapScenario(JNIEnv* e,jclass,jstring path){try{
 bwgame::data_loading::mpq_file<> archive(utf(e,path).c_str());const char* name="staredit\\scenario.chk";
 auto* h=archive.mpq.find_hash_table_entry(name);if(!h)return nullptr;
 if(h->block_index>=archive.mpq.block_table.size()||archive.mpq.block_table[h->block_index].size>64*1024*1024)throw std::runtime_error("Map scenario exceeds 64 MB.");
 bwgame::a_vector<uint8_t> chk;archive(chk,name);return bytes(e,chk.data(),chk.size());
 }catch(const std::exception& x){fail(e,x);return nullptr;}}
JNI(archiveText) jbyteArray JNICALL Java_org_openbw_androidtest_NativeBridge_archiveText(JNIEnv* e,jclass,jstring path){try{
 bwgame::data_loading::mpq_file<> archive(utf(e,path).c_str());const char* name="rez\\stat_txt.tbl";
 auto* h=archive.mpq.find_hash_table_entry(name);if(!h)return nullptr;
 if(h->block_index>=archive.mpq.block_table.size()||archive.mpq.block_table[h->block_index].size>1024*1024)throw std::runtime_error("Invalid language table");
 bwgame::a_vector<uint8_t> table;archive(table,name);return bytes(e,table.data(),table.size());
 }catch(const std::exception& x){fail(e,x);return nullptr;}}
// Optional diagnostics must not set the live game's error or replace its MPQs.
JNI(patchData119) jbyteArray JNICALL Java_org_openbw_androidtest_NativeBridge_patchData119(JNIEnv* e,jclass,jstring path){try{
 if(!path)return nullptr;
 auto data=patch_probe119::inspect(utf(e,path).c_str());return bytes(e,data.data(),data.size());
 }catch(const std::exception&){return nullptr;}}
JNI(value) jint JNICALL Java_org_openbw_androidtest_NativeBridge_value(JNIEnv* e,jclass,jint id,jint n){try{if(id==15)return g_ui&&g_ui->rep_on&&native_replay::recording.present&&!native_replay::is_active();return value_query(id,n);}catch(const std::exception& x){fail(e,x);return 0;}}
JNI(saveCaptionRows) jbyteArray JNICALL Java_org_openbw_androidtest_NativeBridge_saveCaptionRows(JNIEnv* e,jclass){
 try{if(!g_campaign)return nullptr;auto rows=g_campaign->save_caption_rows222();
     return rows.empty()?nullptr:bytes(e,rows.data(),rows.size());}
 catch(const std::exception& x){fail(e,x);return nullptr;}
}
JNI(restoreCaptionRows) void JNICALL Java_org_openbw_androidtest_NativeBridge_restoreCaptionRows(JNIEnv* e,jclass,jbyteArray b){
 try{if(!g_campaign||!b)return;auto rows=net_java_bytes(e,b,13*(6+217));
     g_campaign->restore_caption_rows222(rows.data(),rows.size());}
 catch(const std::exception& x){fail(e,x);}
}
JNI(saveState) jbyteArray JNICALL Java_org_openbw_androidtest_NativeBridge_saveState(JNIEnv* e,jclass){try{auto data=save_game();return bytes(e,data.data(),data.size());}catch(const std::exception& x){fail(e,x);return nullptr;}}
JNI(restoreState) void JNICALL Java_org_openbw_androidtest_NativeBridge_restoreState(JNIEnv* e,jclass,jbyteArray b){try{if(!b)throw std::runtime_error("Missing saved game");size_t n=e->GetArrayLength(b);native_save::check(n<=native_save::MAX_BYTES);std::vector<uint8_t> data(n);e->GetByteArrayRegion(b,0,n,(jbyte*)data.data());restore_game(data);}catch(const std::exception& x){fail(e,x);}}
JNI(seekSound) void JNICALL Java_org_openbw_androidtest_NativeBridge_seekSound(JNIEnv*,jclass,jint ch,jint ms){std::lock_guard<std::mutex> l(naudio::mutex);if(ch<0||ch>=64||ms<0)return;auto& v=naudio::voices[ch];if(v.clip)v.seek252(std::min(double(v.clip->pcm.size()/v.clip->channels),double(ms)*v.clip->rate/1000.));}
JNI(soundPosition) jdouble JNICALL Java_org_openbw_androidtest_NativeBridge_soundPosition(JNIEnv*,jclass,jint ch){return ch>=0&&ch<64?naudio::position_ms(ch):-1;}
JNI(replay) jbyteArray JNICALL Java_org_openbw_androidtest_NativeBridge_replay(JNIEnv* e,jclass){try{auto b=native_replay::save();return b.empty()?nullptr:bytes(e,b.data(),b.size());}catch(const std::exception& x){fail(e,x);return nullptr;}}
JNI(replayInfo) jbyteArray JNICALL Java_org_openbw_androidtest_NativeBridge_replayInfo(JNIEnv* e,jclass,jbyteArray data){try{auto b=net_java_bytes(e,data,native_replay::MAX_FILE);auto info=native_replay::info(b.data(),b.size());return bytes(e,reinterpret_cast<const uint8_t*>(info.data()),info.size());}catch(const std::exception& x){fail(e,x);return nullptr;}}
// Read-only preview: use the same bounded decoder/validation as playback,
// without opening a game, mounting a map or changing the active replay.
JNI(replayScenario) jbyteArray JNICALL Java_org_openbw_androidtest_NativeBridge_replayScenario(JNIEnv* e,jclass,jbyteArray data){try{auto b=net_java_bytes(e,data,native_replay::MAX_FILE);auto replay=native_replay::parse(b.data(),b.size());return bytes(e,replay.map.data(),replay.map.size());}catch(const std::exception& x){fail(e,x);return nullptr;}}
JNI(replayOpen) void JNICALL Java_org_openbw_androidtest_NativeBridge_replayOpen(JNIEnv* e,jclass,jbyteArray data){try{auto b=net_java_bytes(e,data,native_replay::MAX_FILE);native_replay::open(b.data(),b.size());}catch(const std::exception& x){fail(e,x);}}
JNI(replaySeek) void JNICALL Java_org_openbw_androidtest_NativeBridge_replaySeek(JNIEnv* e,jclass,jint target){try{invalidate_render_caches165();native_replay::seek(target);}catch(const std::exception& x){fail(e,x);}}
JNI(replayCancelSeek) void JNICALL Java_org_openbw_androidtest_NativeBridge_replayCancelSeek(JNIEnv* e,jclass){try{invalidate_render_caches165();native_replay::cancel_seek();}catch(const std::exception& x){fail(e,x);}}
JNI(command) void JNICALL Java_org_openbw_androidtest_NativeBridge_command(JNIEnv* e,jclass,jint op,jint a,jint b,jint c,jint d){try{command(op,a,b,c,d);}catch(const std::exception& x){fail(e,x);}}
JNI(asset) jbyteArray JNICALL Java_org_openbw_androidtest_NativeBridge_asset(JNIEnv* e,jclass,jint slot,jstring name){try{auto data=read_asset(slot,utf(e,name));return data.empty()?nullptr:bytes(e,data.data(),data.size());}catch(const std::exception& x){fail(e,x);return nullptr;}}
JNI(chk) jbyteArray JNICALL Java_org_openbw_androidtest_NativeBridge_chk(JNIEnv* e,jclass){return bytes(e,openbw_campaign_chk(),openbw_campaign_chk_len());}
static int host_clip223(JNIEnv* e,jbyteArray bytes,int channel,bool loop,bool fade,bool fade_previous=false) {
 if(channel<0||channel>=64)throw std::runtime_error("Invalid sound channel");
 if(!bytes){naudio::stop(channel);return 0;}
 auto data=net_java_bytes(e,bytes,naudio::max_audio_bytes);auto clip=naudio::wav(data.data(),data.size());
 const int length=optional_audio102::duration(clip);
 return naudio::play_clip(std::move(clip),channel,loop,fade,fade_previous)?length:0;
}
JNI(sound) jint JNICALL Java_org_openbw_androidtest_NativeBridge_sound(JNIEnv* e,jclass,jbyteArray a,jint channel,jboolean loop){try{
 return host_clip223(e,a,channel,loop,false);
 }catch(const std::exception& x){fail(e,x);return 0;}}
JNI(radioAvailable223) jboolean JNICALL Java_org_openbw_androidtest_NativeBridge_radioAvailable223(JNIEnv*,jclass){
 return g_ui && !g_ui->spectator && !native_replay::is_active() && g_ui->my_race==bwgame::race_t::zerg
     && has_radio_track262();
}
JNI(music224) void JNICALL Java_org_openbw_androidtest_NativeBridge_music224(JNIEnv* e,jclass,jbyteArray a,jboolean loop,jboolean fade,jboolean fade_previous){try{
 host_clip223(e,a,63,loop,fade,fade_previous);
 }catch(const std::exception& x){fail(e,x);}}
JNI(soundOptions223) void JNICALL Java_org_openbw_androidtest_NativeBridge_soundOptions223(JNIEnv*,jclass,jint flags,jboolean mutedSpeech,jboolean masterMute){
 bwgame::play_ui::sound_flags223=flags & 7;
 std::lock_guard<std::mutex> lock(naudio::mutex);naudio::speech_mute224(mutedSpeech);naudio::master_muted223=masterMute;
}
JNI(campaignSound) jint JNICALL Java_org_openbw_androidtest_NativeBridge_campaignSound(JNIEnv*,jclass,jint i){return optional_audio102::voice(i);}
JNI(playCapturedEffect197) void JNICALL Java_org_openbw_androidtest_NativeCampaign_playCapturedEffect197(JNIEnv* env,jclass,jint index,jbyteArray path) {
    if (!path) return;
    const auto n = env->GetArrayLength(path);
    if (n <= 0 || n > 259) return;
    bwgame::a_string name(size_t(n), '\0');
    env->GetByteArrayRegion(path,0,n,reinterpret_cast<jbyte*>(&name[0]));
    if (!env->ExceptionCheck()) optional_audio102::effect(index,&name);
}
JNI(campaignEffect) void JNICALL Java_org_openbw_androidtest_NativeBridge_campaignEffect(JNIEnv*,jclass,jint i){optional_audio102::effect(i);}
JNI(mix) void JNICALL Java_org_openbw_androidtest_NativeBridge_mix(JNIEnv* e,jclass,jshortArray a,jint rate){jshort* p=e->GetShortArrayElements(a,nullptr);naudio::mix(p,e->GetArrayLength(a)/2,rate);e->ReleaseShortArrayElements(a,p,0);}
JNI(audio) void JNICALL Java_org_openbw_androidtest_NativeBridge_audio(JNIEnv*,jclass,jboolean paused,jfloat effects,jfloat music){set_audio_state(paused,effects,music);}
JNI(playing) jboolean JNICALL Java_org_openbw_androidtest_NativeBridge_playing(JNIEnv*,jclass,jint ch){return naudio::playing(ch);}
JNI(wire) void JNICALL Java_org_openbw_androidtest_NativeBridge_wire(JNIEnv* e,jclass,jobject b,jint n){try{const uint8_t* p=openbw_wire_rgba(n);int box=openbw_wire_box();bitmap(e,b,p,box,box);}catch(const std::exception& x){fail(e,x);}}
JNI(cargoWire) void JNICALL Java_org_openbw_androidtest_NativeBridge_cargoWire(JNIEnv* e,jclass,jobject b,jint n){try{const uint8_t* p=g_ui?g_ui->render_cargo_wireframe(size_t(n)):nullptr;bitmap(e,b,p,64,64);}catch(const std::exception& x){fail(e,x);}}
JNI(minimap) void JNICALL Java_org_openbw_androidtest_NativeBridge_minimap(JNIEnv* e,jclass,jobject b){try{
 if(!g_ui||!b)return;
 minimap_cache165.refresh(*g_ui,render_generation165,!g_ui->alerts.empty() ||
     !g_ui->minimap_blinks223.empty() || !g_ui->warned_dot225.empty() || !g_ui->notice_dot_until224.empty());
 if(minimap_bitmap165&&minimap_bitmap_version165==minimap_cache165.version()&&e->IsSameObject(minimap_bitmap165,b))return;
 bitmap(e,b,minimap_cache165.pixels(),128,128);
 // A new HUD bitmap always receives pixels, even at the same game frame.
 if(!minimap_bitmap165||!e->IsSameObject(minimap_bitmap165,b)) {
  release_minimap_bitmap165(e);minimap_bitmap165=e->NewWeakGlobalRef(b);
 }
 minimap_bitmap_version165=minimap_cache165.version();
 }catch(const std::exception& x){fail(e,x);}}
JNI(cursor) jboolean JNICALL Java_org_openbw_androidtest_NativeBridge_cursor(JNIEnv* e,jclass,jobject b){try{const uint8_t* p=openbw_cursor_rgba();if(!p)return false;int box=openbw_cursor_box();bitmap(e,b,p,box,box);return true;}catch(const std::exception& x){fail(e,x);return false;}}
JNI(movieOpenAsset) jintArray JNICALL Java_org_openbw_androidtest_NativeBridge_movieOpenAsset(JNIEnv* e,jclass,jint slot,jstring path,jboolean audio){try{auto b=read_asset(slot,utf(e,path));int id=open_movie(b.data(),b.size(),audio);auto& m=*movies[id];int values[]={id,int(m.width),int(m.height),int(m.frames),int(m.us/1000),int(std::min(double(std::numeric_limits<int>::max()),std::ceil(double(m.frames)*std::max(1000.0,m.us)/1000.0)))};jintArray v=e->NewIntArray(6);e->SetIntArrayRegion(v,0,6,values);return v;}catch(const std::exception& x){fail(e,x);return nullptr;}}
JNI(movieOpen) jintArray JNICALL Java_org_openbw_androidtest_NativeBridge_movieOpen(JNIEnv* e,jclass,jbyteArray a,jboolean audio){try{std::vector<uint8_t> b(e->GetArrayLength(a));e->GetByteArrayRegion(a,0,b.size(),(jbyte*)b.data());int id=open_movie(b.data(),b.size(),audio);auto& m=*movies[id];int values[]={id,int(m.width),int(m.height),int(m.frames),int(m.us/1000),int(std::min(double(std::numeric_limits<int>::max()),std::ceil(double(m.frames)*std::max(1000.0,m.us)/1000.0)))};jintArray v=e->NewIntArray(6);e->SetIntArrayRegion(v,0,6,values);return v;}catch(const std::exception& x){fail(e,x);return nullptr;}}
JNI(endGame) void JNICALL Java_org_openbw_androidtest_NativeBridge_endGame(JNIEnv* e,jclass){release_minimap_bitmap165(e);close_game();}
JNI(movieFrame) void JNICALL Java_org_openbw_androidtest_NativeBridge_movieFrame(JNIEnv* e,jclass,jint id,jdouble time,jboolean loop,jobject b){try{auto* m=movie_frame(id,time,loop);if(m)bitmap(e,b,m->rgba.data(),m->width,m->height);}catch(const std::exception& x){fail(e,x);}}
JNI(movieClose) void JNICALL Java_org_openbw_androidtest_NativeBridge_movieClose(JNIEnv*,jclass,jint id){if(id>=0&&id<24)movies[id].reset();}
#endif
