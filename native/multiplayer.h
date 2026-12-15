#pragma once
#include "ums_compat.h"
// Eight slots, fixed ordered input and bounded payloads. Runs on the render worker.
static int net_remaining=0;
// The observer receives the same eight command streams and carries no slot in
// the room. The native UI uses the host perspective to initialize its console.
static void net_enable_observer204(){
 g_ui->observer159=true;g_ui->spectator=true;g_ui->observer_view159=-1;g_ui->fog_player=-1;
 g_ui->outgoing.clear();g_ui->current_selection_clear();g_ui->clear_pending();g_ui->targeting=false;
 g_ui->refresh_card();
}
// A player's defeat is not the end of a multi-side match. Keep that device
// in lockstep as a read-only viewer until the remaining opponents resolve it.
// Do not set observer159: that local-skirmish role suppresses remote commands.
static bool net_regular_match169() {
 return net_active&&g_ui&&(!g_campaign||g_campaign->melee_ai);
}
static bool net_opponents_remain169() {
 return net_regular_match169()&&g_ui->events_seeded&&g_ui->match_opponents169(g_ui->match_survivors169());
}
static bool net_can_observe_defeat169() {
 return net_opponents_remain169()&&g_ui->outcome==2;
}
static void net_observe_defeat169() {
 if(!net_can_observe_defeat169()||g_ui->defeated_observer169)return;
 g_ui->defeated_observer169=true;g_ui->spectator=true;g_ui->fog_player=-1;
 g_ui->paused_replay_inspection=true;
 g_ui->outgoing.clear();g_ui->current_selection_clear();g_ui->groups={};
 g_ui->clear_pending();g_ui->targeting=false;g_ui->menu=0;
 g_ui->refresh_card();
}
static void net_validate(const uint8_t* data,size_t size,bool retail=false) {
 if(size>16384)throw std::runtime_error("Multiplayer command batch is too large");
 for(size_t p=0;p<size;) {
  if(size-p<3)throw std::runtime_error("Truncated multiplayer command");
  size_t n=data[p]|(size_t(data[p+1])<<8);p+=2;
  if(n==0||n>size-p)throw std::runtime_error("Invalid multiplayer command length");
  unsigned op=data[p];size_t expected=0;
  switch(op) {
   case 217:throw std::runtime_error("Repeated critter selection is single-player only");
   case 216:throw std::runtime_error("Cinematic skip is single-player only");
   case 200:case 201:case 202:if(n<2||data[p+1]>12)throw std::runtime_error("Invalid unit selection");expected=2+4*data[p+1];break;
   case 203:expected=12;break;case 204:expected=13;break;case 205:expected=5;break;
   case 206:expected=3;break;case 207:expected=5;break;case 208:expected=2;break;case 209:expected=1;break;
   case 211:if(n<2||!data[p+1]||data[p+1]>180)throw std::runtime_error("Invalid EUD chat length");expected=2+data[p+1];break;
   case 212:expected=2;break;
   case 213:expected=6;break;
   case 215:expected=6;break;
   case 214:expected=3;break;
   case 27:case 28:case 29:case 88:
    if(!retail)throw std::runtime_error("Unsupported multiplayer command");
    expected=op==88?5:1;break;
   case 10:case 11:
    if(!retail)throw std::runtime_error("Unsupported multiplayer command");
    [[fallthrough]];
   case 9:if(n<2||data[p+1]>12)throw std::runtime_error("Invalid unit selection");expected=2+2*data[p+1];break;
   case 13:expected=3;break;case 14:expected=5;break;
   case 19:expected=3;break;
   case 12:expected=8;break;case 20:expected=10;break;case 21:expected=11;break;
   case 16:case 17:case 24:case 25:case 39:case 42:case 46:case 49:case 51:case 52:case 54:case 90:expected=1;break;
   case 26:case 30:case 33:case 34:case 37:case 38:case 40:case 43:case 44:case 45:case 48:case 50:case 87:expected=2;break;
   case 31:case 32:case 35:case 41:case 53:expected=3;break;case 47:expected=5;break;
   default:throw std::runtime_error("Unsupported multiplayer command");
  }
  if(n!=expected)throw std::runtime_error("Malformed multiplayer command");
  if(op==13||op==14) {
   if(g_ui&&(g_ui->game_st.team_game||g_ui->rep.game_type==3))throw std::runtime_error("Diplomacy is locked for this game type");
   if(op==13&&data[p+2])throw std::runtime_error("Invalid multiplayer shared vision");
   if(op==14) {
    uint32_t packed=0;for(int k=0;k<4;++k)packed|=uint32_t(data[p+1+k])<<(8*k);
    if(packed>>24)throw std::runtime_error("Invalid multiplayer alliances");
    for(int k=0;k<12;++k)if(((packed>>(2*k))&3)>2)throw std::runtime_error("Invalid multiplayer alliance state");
   }
  }
  if(op==19&&(data[p+1]>2||data[p+2]>=10))throw std::runtime_error("Invalid multiplayer control group");
  if(op==215&&data[p+5]>45)throw std::runtime_error("Invalid drop-window countdown");
  if(op==213&&!bwgame::eud_mouse105::valid_event(data[p+1],unsigned(data[p+2])|(unsigned(data[p+3])<<8),unsigned(data[p+4])|(unsigned(data[p+5])<<8)))throw std::runtime_error("Invalid EUD pointer event");
  if(op==206&&data[p+2]>1)throw std::runtime_error("Invalid EUD key state");
  if((op==212||op==214)&&(data[p+1]>4||(op==214&&data[p+1]<2)))throw std::runtime_error("Invalid EUD chat mode");
  if((op==212||op==214)&&data[p+1]&&g_campaign&&!g_campaign->eud101_valid_chat_mode101(data[p+1]))
   throw std::runtime_error("EUD chat mode disagrees with its session");
  if(op==211&&!bwgame::valid_eud_chat96(data+p+2,n-2))throw std::runtime_error("Invalid EUD chat bytes");
  auto reference=[&](size_t at){uint32_t raw=0;for(int k=0;k<4;k++)raw|=uint32_t(data[p+at+k])<<(8*k);
   if(raw>0x7fffffffu||(raw&4095)>3400)throw std::runtime_error("Invalid extended unit reference");};
  if(op>=200&&op<=202)for(size_t i=0;i<data[p+1];i++)reference(2+4*i);
  if(op==203||op==204)reference(5);if(op==205)reference(1);
  p+=n;
 }
}
static void configured_init(int width,int height,int slot,const int* races,const int* controllers,int difficulty,bool expansion,bool ffa,bool network,const int* teams=nullptr,bool team_game=false,bool heroes=false,bool use_map_settings=false,const int* colors=nullptr,const std::array<std::string,8>* player_names=nullptr,int host_slot98=-1,unsigned eud_timing_profile99=0,unsigned eud_provider_rate99=24,unsigned eud_options109=0,unsigned match_options113=0,bool local_observer159=false,const uint32_t* retail_seed200=nullptr) {
 const bool network_observer204=network&&slot==-1;
 if(network_observer204)slot=host_slot98;
 if(local_observer159&&(network||use_map_settings))throw std::runtime_error("Observer requires a local non-UMS custom game");
 if(match_options113&~15u)throw std::runtime_error("Invalid Match Options");
 if(slot<0||slot>7||!bwgame::valid_ai_difficulty112(difficulty))throw std::runtime_error("Invalid game setup");
 if((eud_options109&~3u)||(!use_map_settings&&eud_options109))throw std::runtime_error("Invalid EUD options");
 if(!bwgame::eud99_valid_timing99(eud_timing_profile99,eud_provider_rate99))throw std::runtime_error("Invalid EUD timing profile");
 if(!use_map_settings&&eud_timing_profile99)throw std::runtime_error("EUD timing profiles require Use Map Settings");
 bwgame::mp_slot slots[8];size_t n=0;unsigned ai=0;
 for(int i=0;i<8;++i) {
  if(races[i]<0||races[i]>2||controllers[i]<0||controllers[i]>2 ||
     (!network && (local_observer159?controllers[i]==1:(i==slot?controllers[i]!=1:controllers[i]==1))))throw std::runtime_error("Invalid game slot");
  if(controllers[i]){slots[n++]={i,bwgame::race_t(races[i])};if(controllers[i]==2)ai|=1u<<i;}
 }
 if(local_observer159&&n<2)throw std::runtime_error("Observer needs at least two computer players");
 if(!local_observer159&&controllers[slot]!=1)throw std::runtime_error("Local slot is not a player");
 // All lobby callers pass occupant ID0's slot. The legacy native entry points
 // define the lowest occupied human as host; they never use the local viewer.
 if(host_slot98==-1){host_slot98=slot;if(network)for(int i=0;i<8;++i)if(controllers[i]==1){host_slot98=i;break;}}
 if(host_slot98<0||host_slot98>=8||(!local_observer159&&controllers[host_slot98]!=1)||(!network&&host_slot98!=slot))throw std::runtime_error("Invalid shared host slot");
 if(use_map_settings&&(ffa||team_game||heroes))throw std::runtime_error("Use Map Settings controls teams and game rules");
 if(team_game&&(!teams||ffa))throw std::runtime_error("Invalid team settings");
 if(teams)for(int i=0;i<8;i++)if(teams[i]<1||teams[i]>8)throw std::runtime_error("Invalid team number");
 if(local_observer159&&team_game){bool opposing=false;for(size_t a=0;a<n;++a)for(size_t b=a+1;b<n;++b)opposing|=teams[slots[a].slot]!=teams[slots[b].slot];if(!opposing)throw std::runtime_error("Observer needs at least two opposing teams");}
 if(!use_map_settings&&colors) {
  bool used[12]={};
  for(int i=0;i<8;i++){int color=colors[i];if(color<0||color>=12||used[color])throw std::runtime_error("Invalid player colors");used[color]=true;}
 }
 if(player_names)for(const auto& name:*player_names) {
  if(name.size()>24)throw std::runtime_error("Player name exceeds classic roster size");
  for(unsigned char byte:name)if(byte<32||byte==127)throw std::runtime_error("Invalid player name bytes");
 }
 if(use_map_settings) {
  bwgame::data_loading::mpq_file<bwgame::data_loading::js_file_reader<>> map("openbw.map");
  bwgame::a_vector<uint8_t> scenario;map(scenario,"staredit/scenario.chk");
  validate_ums_map_compatibility(scenario.data(),scenario.size());
  // Reject incompatible authored units/tech before replacing an existing game.
  // Legacy non-UMS saves may retain BW terrain under Classic combat rules.
  stardroid_map116::validate(scenario.data(),scenario.size(),expansion);
 }
 close_game();g_skirmish_expansion=expansion;custom_bot_slot=-1;g_terran_ai_level=difficulty;
 init_game(width,height,slot,slots,n,false,-1,use_map_settings?0:ai,ffa,use_map_settings,controllers,local_observer159,retail_seed200);net_active=network;net_remaining=0;
 g_ui->st.eud95.options109=eud_options109;
 g_ui->st.eud95.timing_profile99=eud_timing_profile99;g_ui->st.eud95.provider_rate99=eud_provider_rate99;
 if(player_names)for(int i=0;i<8;++i)if(controllers[i]==1&&!(*player_names)[i].empty()) {
  const auto& name=(*player_names)[i];g_ui->rep.player_names[i].assign(name.begin(),name.end());
  auto& row=g_ui->st.eud95.player_names96[i];row.fill(0);std::copy(name.begin(),name.end(),row.begin());
 }
 g_ui->rep.player_name=g_ui->rep.player_names[slot];
 g_ui->rep.host_name98.fill(0);const auto& host_name98=g_ui->rep.player_names[host_slot98];
 std::copy_n(host_name98.begin(),std::min(size_t(24),host_name98.size()),g_ui->rep.host_name98.begin());
 // Color choices belong to normal custom games; scenario COLR remains authoritative.
 // The classic replay header copies rep.players rather than the live state.
 if(!use_map_settings&&colors)for(int i=0;i<8;i++)g_ui->st.players[i].color=g_ui->rep.players[i].color=colors[i];
 g_ui->network_scenario=network;
 configure_hero_mode(heroes);
 configure_match_options113(match_options113);
 bwgame::game_load_functions rules(g_ui->st);rules.game_st.team_game=team_game;
 if(team_game)for(int i=0;i<8;i++) {
  g_ui->st.shared_vision[i]=0;
  for(int j=0;j<8;j++) {
   bool allied=i==j||(controllers[i]&&controllers[j]&&teams[i]==teams[j]);
   g_ui->st.alliances[i][j]=allied?1:0;
   if(allied)g_ui->st.shared_vision[i]|=1u<<j;
  }
 }
 if(local_observer159) {
  g_ui->observer_view159=-1;g_ui->fog_player=-1;
  if(n)g_ui->center_on(g_ui->game_st.start_locations[slots[0].slot]);
 }
 g_ui->test_instant=false;g_ui->rep.game_name=use_map_settings?"StarDroid Use Map Settings":network?"OpenBW Local Multiplayer":"OpenBW Custom Game";
 openbw_set_external_cursor(1);openbw_mouse_move(-100,-100);
 if(g_campaign)g_campaign->base_defence_enabled=!use_map_settings&&(network||nearby_defenders);
 start_worker_harvesting113();
 native_replay::begin();
 // The recorded match retains its ordinary human roster and replay rules.
 if(network_observer204)net_enable_observer204();
}
static void net_init(int width,int height,int slot,int first,int second,bool expansion) {
 int races[]={first,second,1,1,1,1,1,1},controllers[]={1,1,0,0,0,0,0,0};
 configured_init(width,height,slot,races,controllers,2,expansion,false,true);
}
static std::vector<uint8_t> net_save() {
 native_save::check(net_active&&g_ui&&!g_ui->observer159&&net_remaining==0,"Wait for the current multiplayer turn before saving");
 native_save::HostState host;return native_save::save(*g_ui,g_campaign,host);
}
static void net_restore(std::vector<uint8_t>& bytes) {
 native_save::check(net_active&&g_ui,"No multiplayer game");
 int local=g_ui->my_player;auto race=g_ui->my_race;
 // Multiplayer checkpoints are always written by the playing host.
 bool was_observer204=g_ui->observer159;
 if(was_observer204)g_ui->observer159=false;
 try {native_save::restore(*g_ui,g_campaign,bytes,true);}
 catch(...){if(was_observer204)net_enable_observer204();throw;}
 g_ui->defeated_observer169=false;g_ui->paused_replay_inspection=false;
 int saved_player=g_ui->my_player;
 g_ui->my_player=local;g_ui->my_race=race;g_ui->kit=bwgame::kit_for(race);g_ui->fog_player=local;
 // Simulation command selections belong to all players and are retained. UI state
 // and unsubmitted taps belong to one device and must never leak to its opponent.
 g_ui->current_selection_clear();g_ui->groups={};g_ui->outgoing.clear();g_ui->eud109_pending_groups109.clear();g_ui->pending_larva_morphs.clear();g_ui->clear_pending();g_ui->targeting=false;
 // The local player's checkpoint already contains their camera. Moving it to
 // the start location would generate a new EUD camera command on resume and
 // change gameplay. A guest needs its synchronized EUD camera as well; ordinary
 // games retain the previous behavior of opening at the guest's start location.
 if(saved_player!=local) {
  if(g_campaign&&g_ui->game_st.eud_enabled95)g_campaign->eud95_project_camera95(local);
  else g_ui->screen_pos=g_ui->game_st.start_locations[local]-bwgame::xy(320,240);
 }
 g_ui->clamp_viewport();
 // Same-local snapshots retain the exact collector baseline, including a
 // first capture or a pan not yet recorded as input. A guest was rebased by
 // project_camera95 above. A resized local viewport is rebased by collection.
 if(saved_player!=local){g_ui->transmission_focus_until224={};g_ui->notice_dot_until224.clear();g_ui->warned_dot225.clear();g_ui->minimap_blinks223.clear();g_ui->clear_fog_memory223();for(int p=0;p<12;p++)for(auto* u:bwgame::ptr(g_ui->st.player_units[p]))if(u->sprite&&g_ui->unit_persists_in_fog(u)&&g_ui->building_in_sight197(u)&&!g_ui->unit_hidden_by_fog(u))g_ui->snapshot_fog_sprite(u->sprite, u);}g_ui->events_seeded=false;g_ui->last_life.clear();g_ui->last_stim.clear();g_ui->announced.clear();g_ui->alerts.clear();g_ui->advisor_queue.clear();
 if(g_campaign&&g_campaign->use_map_settings) {
  g_campaign->objectives=g_campaign->scenario_objectives[local];
  g_campaign->campaign_speech_muted=g_campaign->scenario_speech_muted[local];
  g_campaign->events.clear();
 }
 g_ui->outcome=0;g_ui->rep_on=false;g_ui->rep_out.clear();net_remaining=0;
 if(was_observer204)net_enable_observer204();
 for(int ch=0;ch<naudio::first_frontend_channel224;ch++)naudio::stop(ch);
 naudio::stop(62); // Discard mission speech; preserve the lobby's own transition.
}
static uint64_t net_assets() {
 uint64_t h=14695981039346656037ull;
 for(int i=0;i<3;i++) {
  if(!archives[i].data)throw std::runtime_error("Missing multiplayer core data");
  h=native_save::hash_bytes(archives[i].data,archives[i].size,h);
 }
 return h;
}
// Tile cache/state are directly EUD-addressable in build99. Hash their exact
// packed values (including visibility bytes) independently of native padding.
template<class Mix> static void net_hash_terrain99(const bwgame::state& st,Mix&& mix) {
 mix(st.tiles.size());for(const auto& tile:st.tiles)
  mix(uint32_t(tile.visible)|(uint32_t(tile.explored)<<8)|(uint32_t(tile.flags)<<16));
 mix(st.tiles_mega_tile_index.size());for(auto value:st.tiles_mega_tile_index)mix(value);
}
template<class Mix> static void net_hash_independent_flingy100(const bwgame::state& st,Mix&& mix) {
 const auto& f=st.independent_flingy100;
 // A never-used slot has no contribution, preserving the old hash projection
 // for migrated saves. After allocation, dormant motion still affects reuse.
 const uint64_t words[]={uint64_t(st.independent_flingy_active100),f.index,
  uint64_t(f.hp.raw_value),f.sprite?uint64_t(f.sprite->index)+1:0,
  uint64_t(f.move_target.pos.x),uint64_t(f.move_target.pos.y),f.move_target.unit?uint64_t(f.move_target.unit->index)+1:0,
  uint64_t(f.next_movement_waypoint.x),uint64_t(f.next_movement_waypoint.y),
  uint64_t(f.next_target_waypoint.x),uint64_t(f.next_target_waypoint.y),uint64_t(f.movement_flags),
  uint64_t(f.heading.raw_value),uint64_t(f.flingy_turn_rate.raw_value),uint64_t(f.next_velocity_direction.raw_value),
  f.flingy_type?uint64_t(f.flingy_type->id)+1:0,uint64_t(f.flingy_movement_type),
  uint64_t(f.position.x),uint64_t(f.position.y),uint64_t(f.exact_position.x.raw_value),uint64_t(f.exact_position.y.raw_value),
  uint64_t(f.flingy_top_speed.raw_value),uint64_t(f.current_speed.raw_value),uint64_t(f.next_speed.raw_value),
  uint64_t(f.velocity.x.raw_value),uint64_t(f.velocity.y.raw_value),uint64_t(f.flingy_acceleration.raw_value),
  uint64_t(f.current_velocity_direction.raw_value),uint64_t(f.desired_velocity_direction.raw_value),uint64_t(f.order_signal)};
 if(std::any_of(std::begin(words),std::end(words),[](uint64_t value){return value!=0;})) {
  mix(0x464c494e47593100ull);for(auto value:words)mix(value);
 }
}
static uint64_t net_hash() {
 if(!g_ui||!net_active)throw std::runtime_error("No multiplayer game");
 auto& st=g_ui->st;uint64_t h=14695981039346656037ull;
 auto mix=[&](uint64_t n){for(int i=0;i<8;i++){h^=uint8_t(n>>(8*i));h*=1099511628211ull;}};
 auto status_timers108=[&](const auto& unit){
  // Raw EUD timer edits affect the next damage/expiry tick even when the
  // position/HP checksum has not changed yet. Dormant phase determines the
  // first tick after a later timer write, so it belongs in the hash too.
  mix(unit.defensive_matrix_timer);mix(unit.stim_timer);mix(unit.ensnare_timer);mix(unit.lockdown_timer);
  mix(unit.irradiate_timer);mix(unit.stasis_timer);mix(unit.plague_timer);mix(unit.storm_timer);mix(unit.maelstrom_timer);
  mix(unit.cycle_counter);
 };
 mix(st.units_container.allocation_limit);mix(bwgame::sim_checksum(st));mix(g_ui->game_st.hero_mode);mix(g_ui->game_st.team_game);
 // Preserve legacy zero-option hashes; every active option changes agreement.
 if(g_ui->game_st.match_options113){mix(0x4d4f313133ull);mix(g_ui->game_st.match_options113);}
 for(auto& player:st.players){mix(player.color);mix(player.initially_active);}
 if(st.updated_rules197)mix(0x52554c45313937ull);
 if(st.updated_rules198)mix(0x52554c45313938ull);
 if(st.updated_rules200)mix(0x52554c45323030ull);
 if(st.combat_ai217 && g_campaign && g_campaign->melee_ai && g_campaign->melee_ai_level!=3)
  mix(0x434149323137ull);
 if(st.updated_opponents196 && g_campaign && g_campaign->use_map_settings)mix(0x4f5050313936ull);
 for(auto vision:st.shared_vision)mix(vision);
 for(auto& row:st.alliances)for(auto alliance:row)mix(alliance);
 net_hash_independent_flingy100(st,mix);
 // Secondary-order position can survive death and slot reuse. Include every
 // allocated slot, including dead/free units, only when the new DWORD matters.
 using unit_pool101=std::decay_t<decltype(st.units_container)>;
 for(size_t offset=0;offset<st.units_container.size;++offset) {
  const auto* unit=st.units_container.try_get(unit_pool101::index_for(offset));
  if(unit->secondary_order_position101) {
   mix(0x53454350313031ull);mix(unit->index);mix(unit->secondary_order_position101);
   mix(unit->secondary_order_type?unsigned(unit->secondary_order_type->id):0xffffffffu);
  }
  // This CUnit word is readable live and can survive death/free-slot reuse.
  // Include dormant as well as active values; it is not a presentation cache.
  if(unit->shield_construction_rate.raw_value) {
   mix(0x53485246313039ull);mix(unit->index);mix(unit->shield_construction_rate.raw_value);
  }
 }
 // Same-order slot reuse also preserves secondary state and its build target.
 // Cover dormant copies without changing the older live-unit checksum
 // projection. This adds reuse-state coverage, not a complete CUnit checksum.
 for(const auto& unit:st.units_container.free_list) {
  // Dormant motion affects the next allocation in stock games. The
  // legacy PC wire checksum is separate and deliberately unchanged.
  if(g_ui->stock_rules246() && (unit.current_speed.raw_value || unit.velocity.x.raw_value ||
     unit.velocity.y.raw_value || unit.current_velocity_direction.raw_value ||
     unit.desired_velocity_direction.raw_value || unit.move_target.pos != xy{} ||
     unit.next_movement_waypoint != xy{} || unit.repulse_flags || unit.repulse_direction.raw_value ||
     unit.repulse_index || unit.next_hit_near_target_position_index || unit.air_strength || unit.ground_strength)) {
   mix(0x4d4f5645323436ull);mix(unit.index);
   mix(unit.current_speed.raw_value);mix(unit.velocity.x.raw_value);mix(unit.velocity.y.raw_value);
   mix(unit.current_velocity_direction.raw_value);mix(unit.desired_velocity_direction.raw_value);
   mix(unit.move_target.pos.x);mix(unit.move_target.pos.y);
   mix(unit.next_movement_waypoint.x);mix(unit.next_movement_waypoint.y);
   mix(unit.repulse_flags);mix(unit.repulse_direction.raw_value);mix(unit.repulse_index);
   mix(unit.next_hit_near_target_position_index);mix(unit.air_strength);mix(unit.ground_strength);
  }
  if(unit.secondary_order_state||unit.current_build_unit) {
   mix(0x53454346313031ull);mix(unit.index);mix(unit.secondary_order_state);
   mix(unit.current_build_unit?uint64_t(unit.current_build_unit->index)+1:0);
   mix(unit.secondary_order_type?unsigned(unit.secondary_order_type->id):0xffffffffu);
  }
 }
 if(g_ui->game_st.eud_enabled95) {
  // Disabled capability is the exact old ABI/hash. New games must disagree
  // with old continuations even before their first newly supported EUD read.
  if(st.eud_fields168)mix(0x455544313638ull);
  if(st.eud_fields171) {
   mix(0x455544313731ull);
   // These authoritative bases are now visible through the aggregate score
   // read views. Keep them out of legacy continuation hashes.
   if(g_campaign) {
    mix(0x53434f52313731ull);
    for(auto value:g_campaign->score_kills)mix(value);
    for(auto value:g_campaign->score_razings)mix(value);
   }
  }
  if(st.eud_fields169) {
   mix(0x455544313639ull);
   for(size_t offset=0;offset<st.units_container.size;++offset) {
    const auto* unit=st.units_container.try_get(unit_pool101::index_for(offset));
    if(unit->eud_buttonset169!=0xffff) {
     mix(0x425554313639ull);mix(unit->index);mix(unit->eud_buttonset169);
    }
    if(unit->unused_0x106) {
     mix(0x534352313639ull);mix(unit->index);mix(unit->unused_0x106);
    }
   }
  }
  const auto& e=st.eud95;
  for(const auto* bullet:bwgame::ptr(st.active_bullets)){mix(bullet->index);mix(bullet->flingy_movement_type);}
  mix(0x4555443935ull);mix(e.initialized);mix(e.cp);mix(e.str_pointer);mix(e.current);mix(e.owner);
  mix(e.strings.size());mix(e.triggers.size());mix(e.memory_hash);
  for(auto n:e.heads)mix(n);for(auto n:e.tails)mix(n);
  auto memory=[&](const std::unordered_map<uint32_t,uint32_t>& values) {
   std::vector<uint32_t> addresses;addresses.reserve(values.size());
   for(auto& p:values)addresses.push_back(p.first);std::sort(addresses.begin(),addresses.end());
   mix(addresses.size());for(auto address:addresses){mix(address);mix(values.at(address));}
  };
  memory(e.dat_overrides);memory(e.scratch);memory(e.button_words);memory(e.requirement_words);
  memory(e.graphics_words96);memory(e.terrain_words97);
  // Authored repulsion writes change later native flying movement. Include
  // every live cell and canonical unused allocation byte in lockstep hashes.
  mix(0x524550554c533132ull);mix(st.repulse_field.size());
  h=native_save::hash_bytes(st.repulse_field.data(),st.repulse_field.size(),h);
  memory(e.repulse_unused_words102);
  net_hash_terrain99(st,mix);
  mix(e.iscript_pointer98);mix(e.iscript_extent98);memory(e.iscript_words98);
  // Runtime animation cursors become map-readable bytecode state once the
  // iscript source is edited. Include every live image, including hidden ones.
  std::vector<uint8_t> free_images98(st.images_container.size,0);
  using image_pool98=std::decay_t<decltype(st.images_container)>;
  for(const auto& image:st.images_container.free_list){const size_t offset=image_pool98::offset_for(image.index);if(offset<free_images98.size())free_images98[offset]=1;}
  for(size_t offset=0;offset<st.images_container.size;++offset){const size_t index=image_pool98::index_for(offset);
   if(free_images98[offset]||bwgame::eud95_pool_retired95(e.pools[2],index))continue;
   const auto* image=st.images_container.try_get(index);const auto& script=image->iscript_state;
   mix(index);mix(script.current_script?uint32_t(script.current_script->id):0xffffffffu);
   mix(script.raw_header98);mix(script.raw_mode98);mix(script.program_counter);mix(script.return_address);mix(script.animation);mix(script.wait);
   mix(image->remap_palette104);
   mix(image->frame_index_base);mix(image->frame_index);
   if(image->grp!=g_ui->global_st.image_grp[unsigned(image->image_type->id)]){
    mix(0x475250414c494153ull);mix(g_ui->eud109_grp_pointer109(image->grp));
   }
  }
  mix(e.options109);mix(e.recovered109);mix(e.last_recovery_kind109);mix(e.last_recovery_address109);mix(e.repulse_layout109);
  for(auto interval:e.speed_intervals97)mix(interval);mix(e.legacy_tech_flags97);
  // Keep the old hash projection for migrated legacy sessions. Any explicitly
  // selected version/rate is canonical, including before its first trigger.
  if(e.timing_profile99){mix(0x54494d453939ull);mix(e.timing_profile99);mix(e.provider_rate99);}
  for(auto word:e.portrait_init_words97)mix(word);mix(e.game_brightness97);
  mix(e.stat_text_pointer96);mix(e.stat_text_extent96);memory(e.stat_text_words96);
  for(auto pointer:e.ai_script_pointers96)mix(pointer);memory(e.ai_script_words96);
  for(const auto& row:e.player_names96)h=native_save::hash_bytes(row.data(),row.size(),h);
  // Authored CUnit scalars remain readable during native death animations;
  // player-list checksums no longer see these still-allocated records.
  for(const auto& unit:st.dead_units){
   mix(0x54494d45313038ull);mix(unit.index);status_timers108(unit);
   if(unit.unused_0x08c105){
    mix(0x554e4944313035ull);mix(unit.index);mix(unit.unused_0x08c105);
   }
   if(unit.hp.raw_value||unit.energy.raw_value||unit.status_flags||unit.wireframe_randomizer||unit.movement_state){
    mix(0x4445414445313035ull);mix(unit.index);mix(unit.hp.raw_value);
    mix(unit.energy.raw_value);mix(unit.status_flags);mix(unit.wireframe_randomizer);mix(unit.movement_state);
   }
  }
  for(unsigned p=0;p<12;++p)if(st.players[p].force!=g_ui->rep.players[p].force){
   mix(0x464f5243313035ull);mix(p);mix(st.players[p].force);
  }
  // The retail initial roster has its own EUD address and may differ from
  // live ownership/race after authored actions. Preserve both identities.
  for(const auto& player:g_ui->rep.players){mix(player.controller);mix(int(player.race));mix(player.force);mix(player.color);}
  std::array<uint8_t,24> room_title97{};for(size_t i=0;i<room_title97.size()&&i<g_ui->rep.game_name.size();++i)room_title97[i]=uint8_t(g_ui->rep.game_name[i]);
  h=native_save::hash_bytes(room_title97.data(),room_title97.size(),h);
  h=native_save::hash_bytes(g_ui->rep.host_name98.data(),g_ui->rep.host_name98.size(),h);
  // The host-name buffer is25 bytes, so its final aligned EUD word includes
  // the first three bytes of the immediately adjacent recorded map title.
  std::array<uint8_t,3> map_title_prefix98{};for(size_t i=0;i<map_title_prefix98.size()&&i<g_ui->rep.map_name.size();++i)map_title_prefix98[i]=uint8_t(g_ui->rep.map_name[i]);
  h=native_save::hash_bytes(map_title_prefix98.data(),map_title_prefix98.size(),h);
  h=native_save::hash_bytes(e.legacy_locations96.data(),e.legacy_locations96.size(),h);
  for(const auto& row:e.text_bytes96)h=native_save::hash_bytes(row.data(),row.size(),h);
  for(const auto& row:e.text_deadlines96)for(auto deadline:row)mix(deadline);
  for(auto index:e.text_index96)mix(index);
  for(const auto& pool:e.pools){mix(pool.base);mix(pool.count);mix(pool.pending_head);mix(pool.pending_tail);mix(pool.retired_indices.size());for(auto index:pool.retired_indices)mix(index);}
  mix(e.bullet_count_bias);
  if(e.damage_factors103!=bwgame::eud_damage_defaults103){mix(0x44414d4147453133ull);for(auto word:e.damage_factors103)mix(word);}
  if(e.archive_changed101) {
   mix(0x41524348313031ull);for(auto link:e.archive_links101)mix(link);
  }
  if(!e.minimap_words101.empty()){mix(0x4d494e49313031ull);memory(e.minimap_words101);}
  if(!e.presentation_words102.empty()){mix(0x50524553313032ull);memory(e.presentation_words102);}
  if(e.pause_remaining104!=bwgame::eud_pause104::defaults||e.game_paused104){mix(0x5041555345313034ull);for(auto n:e.pause_remaining104)mix(n);mix(e.game_paused104);}
  if(e.drop_last_closed105!=bwgame::eud_drop105::initial_last||e.drop_remaining105!=bwgame::eud_drop105::initial_remaining){mix(0x44524f50313035ull);mix(e.drop_last_closed105);mix(e.drop_remaining105);}
  if(eud_redraw103::dirty(e.screen_redraw_tiles103)){mix(0x5245445241573133ull);h=native_save::hash_bytes(e.screen_redraw_tiles103.data(),e.screen_redraw_tiles103.size(),h);}
  auto free_pool=[&](const auto& pool){mix(pool.allocation_limit);mix(pool.size);size_t count=0;for(const auto& object:pool.free_list){mix(object.index);++count;}mix(count);};
  free_pool(st.bullets_container);free_pool(st.sprites_container);free_pool(st.images_container);free_pool(st.orders_container);
  mix(e.reads);mix(e.writes);mix(e.executed);mix(e.payload_executed);
  for(auto& row:st.eud_keys95)for(auto n:row)mix(n);
  if(std::any_of(st.eud_chat_recipients105.begin(),st.eud_chat_recipients105.end(),[](uint8_t mask){return mask!=255;})) {
   mix(0x43484154313035ull);for(auto mask:st.eud_chat_recipients105)mix(mask);
  }
  if(std::any_of(st.eud_chat_mode101.begin(),st.eud_chat_mode101.end(),[](uint8_t mode){return mode!=0;})) {
   mix(0x43484154313031ull);for(auto mode:st.eud_chat_mode101)mix(mode);
  }
  for(auto& row:st.eud_key_pulses95)for(auto n:row)mix(n);
  for(auto& p:st.eud_cameras95){mix(p.x);mix(p.y);}
  bool action_state105=false;
  for(const auto& selection:g_ui->current_action_state.selection)if(!selection.empty())action_state105=true;
  for(const auto& owner:g_ui->current_action_state.control_groups)for(const auto& group:owner)if(!group.empty())action_state105=true;
  if(action_state105){
   mix(0x41435453454c3135ull);
   for(unsigned owner=0;owner<8;++owner){
    const auto& selection=g_ui->current_action_state.selection[owner];mix(selection.size());
    for(const auto* unit:selection)mix(g_ui->get_unit_id(unit).raw_value);
    for(const auto& group:g_ui->current_action_state.control_groups[owner]){mix(group.size());for(auto id:group)mix(id.raw_value);}
   }
  }
  if(std::any_of(st.eud_command_buffers105.begin(),st.eud_command_buffers105.end(),[](const auto& q){return !bwgame::eud_commands105::empty(q);})){
   mix(0x434d444255463135ull);for(const auto& q:st.eud_command_buffers105){mix(q.used);h=native_save::hash_bytes(q.bytes.data(),q.bytes.size(),h);}
  }
  if(std::any_of(st.eud_pointer105.begin(),st.eud_pointer105.end(),[](const auto& p){return !bwgame::eud_mouse105::empty(p);})) {
   mix(0x504f494e54455235ull);for(const auto& p:st.eud_pointer105){mix(p.flags);mix(p.x);mix(p.y);}
  }
  for(auto& row:st.eud_supply_max95)for(auto n:row)mix(n.raw_value);
  for(auto& row:st.eud_owner_aux95)for(auto n:row)mix(n);
  // Legacy EUD bootstraps use every byte of MRGN as virtual trigger data,
  // including names that ordinary scenario execution never consults.
  for(auto& location:st.locations)mix(location.string_index);
 }
 if(g_campaign) {
  mix(g_campaign->ai_clock);mix(g_campaign->ai_random);
  if (g_campaign->game_st.retail_parity224) {
   for (auto flags : g_campaign->readiness224) mix(flags);
   for (bool watched : g_campaign->watched_areas224) mix(watched);
   for (const auto& group : g_campaign->detached_town_units224) {
    mix(group.size());
    for (auto id : group) mix(id.raw_value);
   }
  }
  if(g_campaign->game_st.retail_parity223){mix(g_campaign->script_return223);mix(g_campaign->next_town_update223);mix(g_campaign->town_update_owner223);}
  if(g_ui->game_st.retail_parity221) {
   for(auto seconds:g_campaign->last_nuke_seconds221)mix(seconds);
  }
  if (g_campaign->paced_normal207()) mix(0x4e57415645323037ull);
  mix(g_campaign->melee_ai);if(g_campaign->melee_ai)mix(g_campaign->melee_ai_level);
  mix(g_campaign->use_map_settings);mix(g_campaign->network_scenario);
  mix(g_campaign->units_paused);mix(g_campaign->countdown_ms);mix(g_campaign->timer_paused);mix(g_campaign->timer_visible);
  mix(g_campaign->scenario_paused_frames);
  if(g_campaign->scenario_camera_recording111()) {
   mix(0x43454e5445523131ull);
   for(const auto& p:st.eud_cameras95){mix(p.x);mix(p.y);}
   mix(g_campaign->scenario_center_active111);mix(g_campaign->scenario_center_pending111);
   mix(g_campaign->scenario_center_owner111);mix(g_campaign->scenario_center_target111.x);mix(g_campaign->scenario_center_target111.y);
   mix(g_campaign->scenario_center_accel111);mix(g_campaign->scenario_center_phase111);
   mix(g_campaign->scenario_center_node112);mix(g_campaign->scenario_center_list_owner112);mix(g_campaign->scenario_center_action112);
  }
  for(auto& row:g_campaign->deaths)for(auto v:row)mix(uint32_t(v));
  for(auto& row:g_campaign->scores)for(auto v:row)mix(uint32_t(v));
  for(auto& row:g_campaign->kills)for(auto v:row)mix(uint32_t(v));
  for(auto v:g_campaign->switches)mix(v);
  for(auto v:g_campaign->scenario_objectives)mix(v);
  for(auto v:g_campaign->scenario_speech_muted)mix(v);
  for(auto& b:g_campaign->scenario_boards){mix(b.type);mix(b.text);mix(b.location);mix(b.unit);mix(b.goal);mix(b.computers);}
  std::vector<unsigned> deathIds(g_campaign->counted_deaths.begin(),g_campaign->counted_deaths.end());
  std::sort(deathIds.begin(),deathIds.end());for(auto v:deathIds)mix(v);
  mix(st.trigger_timer);
  for(auto v:st.trigger_wait_timers)mix(v);
  for(auto v:st.trigger_waiting)mix(v);
  for(auto& row:st.running_triggers) {
   mix(row.size());for(auto& t:row){mix(t.flags);mix(t.current_action_index);for(auto& a:t.actions)mix(a.flags);}
  }
  for(auto& l:st.locations){mix(l.area.from.x);mix(l.area.from.y);mix(l.area.to.x);mix(l.area.to.y);mix(l.elevation_flags);}
  for(auto* list:{&g_campaign->threads,&g_campaign->spawned}){mix(list->size());for(auto& t:*list){mix(t.owner);mix(t.town_index);mix(t.pc);mix(t.wake);mix(t.file);mix(t.id);mix(t.done);mix(t.kill_state111);mix(t.pos.x);mix(t.pos.y);for(auto v:t.calls)mix(v);
   if(st.updated_rules197){mix(t.script_area197.from.x);mix(t.script_area197.from.y);mix(t.script_area197.to.x);mix(t.script_area197.to.y);mix(t.has_town197);}
  }}
  auto town=[&](const bwgame::campaign_ai::town& t){
   mix(t.active);mix(t.campaign);mix(t.supply);mix(t.center.x);mix(t.center.y);mix(t.built);mix(t.trained);mix(t.attacks);mix(t.orders);mix(t.opcodes);mix(t.expansion_number);mix(t.pending);mix(t.old_peons);mix(t.nuke_rate);
   if(g_campaign->game_st.retail_parity225)mix(t.mineral225.raw_value);
   if(g_campaign->game_st.retail_parity223){mix(t.resource_area223);mix(t.worker_limit223);mix(t.attacked223);mix(t.structures223.size());for(auto id:t.structures223)mix(id.raw_value);mix(t.research_order223.size());for(auto entry:t.research_order223)mix(entry);}
   for(auto& q:t.builds){mix(q.type);mix(q.amount);mix(q.priority);}
   mix(t.player_needs112.size());for(const auto& q:t.player_needs112){mix(q.type);mix(q.amount);mix(q.priority);}
   for(auto& q:t.techs){mix(q.type);mix(q.amount);mix(q.priority);}
   for(auto& q:t.upgrades){mix(q.type);mix(q.amount);mix(q.priority);}
   for(auto v:t.defence)mix(v);for(auto v:t.wave)mix(v);for(auto v:t.limits)mix(v);
   for(auto v:t.defence_floor96)mix(v);
   for(auto id:t.attackers)mix(id.raw_value);for(auto id:t.workers)mix(id.raw_value);
   for(auto& lift:t.lifts){mix(lift.transport.raw_value);mix(lift.phase);mix(lift.started);mix(lift.retry);mix(lift.build_type);mix(lift.target.x);mix(lift.target.y);mix(lift.landing.x);mix(lift.landing.y);for(auto id:lift.passengers)mix(id.raw_value);}
  };
  for(auto& t:g_campaign->towns)town(t);
  for(auto& row:g_campaign->extra_towns){mix(row.size());for(auto& t:row)town(t);}
  for(const auto& p:g_campaign->request_policies112){mix(p.wanted_unit);mix(p.default_build);mix(p.farms_timing);}
  for(const auto& pending:g_campaign->pending_spending112){mix(pending.size());for(const auto& q:pending){mix(q.type);mix(q.amount);mix(q.priority);}}
  for(const auto& p:g_campaign->region_policy112s){
   mix(p.repeat_attacks);mix(p.difficulty);mix(p.default_min);mix(p.max_force);mix(p.target_expansion);
   mix(p.attack_phase);mix(p.attack_town);mix(p.target_region);mix(p.staging_region);mix(p.started);mix(p.last_progress);
   mix(p.target.x);mix(p.target.y);mix(p.staging.x);mix(p.staging.y);mix(p.target_unit.raw_value);
  }
  for(const auto& regions:g_campaign->regions112){mix(regions.size());for(const auto& r:regions){mix(r.region);mix(r.state);mix(r.flags);mix(r.last_scouted);mix(r.detector.raw_value);}}
  for(const auto& owner:g_campaign->assaults158) {
   mix(owner.size());
   for(const auto& assault:owner) {
    mix(assault.target.x);mix(assault.target.y);mix(assault.target_unit.raw_value);mix(assault.last_progress);
    mix(assault.units.size());for(auto id:assault.units)mix(id.raw_value);
   }
  }
  // Exact160 recordings disable the new policy and retain their old hash.
  // Campaign, UMS and custom difficulties cannot execute this policy.
  if(g_campaign->melee_ai&&!g_campaign->use_map_settings&&g_campaign->melee_ai_level==3&&g_campaign->supply_recovery161) {
   mix(0x53555031u);mix(161u);
  }
  for(size_t owner=0;owner<g_campaign->supply_watches161.size();++owner) {
   const auto& watches=g_campaign->supply_watches161[owner];if(watches.empty())continue;
   mix(0x53555731u);mix(owner);mix(watches.size());
   for(const auto& watch:watches) {
    mix(watch.worker.raw_value);mix(watch.type);mix(watch.position.x);mix(watch.position.y);
    mix(watch.target.x);mix(watch.target.y);mix(watch.last_progress);
   }
  }
  for(auto wide:g_campaign->wide_placement)mix(wide);
  for(auto disabled:g_campaign->transports_off95)mix(disabled);
  for(auto target:g_campaign->generic_targets111){mix(target.x);mix(target.y);}
  for(const auto& owner:g_campaign->defence_lists96)for(const auto& list:owner)for(auto unit:list)mix(unit);
  for(auto scripted:g_campaign->defence_scripted97)mix(scripted);
  for(auto destination:g_campaign->panic_blocks97)mix(destination);
  if(g_campaign->campaign_normal256())for(const auto& q:g_campaign->jobs256) {
   mix(q.size());for(const auto& j:q){mix(j.type);mix(j.priority);mix(j.base);mix(j.guard);mix(j.amount);mix(j.kind);mix(j.region);}
  }
  if(g_campaign->campaign_normal256())for(const auto& q:g_campaign->reinforcements256) {
   mix(q.size());for(const auto& r:q){mix(r.producer.raw_value);mix(r.slot);mix(r.type);mix(r.region);}
  }
  for(const auto& guards:g_campaign->resource_guards97) {
   mix(guards.size());for(const auto& guard:guards){mix(guard.type);mix(guard.home.x);mix(guard.home.y);mix(guard.unit.raw_value);mix(guard.producer.raw_value);mix(guard.wake);mix(guard.deaths);if(g_campaign->campaign_normal256())mix(guard.slot256);}
  }
  for(const auto& regions:g_campaign->defence_regions97) {
   mix(regions.size());for(const auto& region:regions) {
    mix(region.region);mix(region.source.raw_value);mix(region.victim.raw_value);mix(region.wake);mix(region.until);
    mix(region.defenders.size());for(auto id:region.defenders)mix(id.raw_value);
    mix(region.training.size());for(const auto& training:region.training){mix(training.producer.raw_value);mix(training.unit.raw_value);mix(training.type);}
    mix(region.requests.size());for(const auto& request:region.requests){mix(request.type);mix(request.category);}
   }
  }

 }

 if (g_ui->game_st.retail_parity223) mix(st.chase_clear_timer223);
 for(int owner=0;owner<12;owner++) {
  mix(st.current_minerals[owner]);mix(st.current_gas[owner]);mix(st.players[owner].victory_state);
  for(auto n:st.upgrade_levels[owner])mix(n);
  for(auto n:st.tech_researched[owner])mix(n);
  for(auto n:st.supply_used[owner])mix(n.raw_value);
  for(auto* u:bwgame::ptr(st.player_units[owner])) {
   mix(u->ctf_placed105);mix(g_ui->get_unit_id(u->ctf_carrier105).raw_value);
   mix(u->index);mix(u->unit_id_generation);mix(u->map_owner);mix(int(u->unit_type->id));mix(u->status_flags);
   if(g_ui->game_st.retail_parity223)mix(u->military_home_region223);
   if(g_campaign && g_campaign->campaign_normal256() && g_ui->ut_resource(u))
       mix(u->building.resource.claimed256);
   mix(u->energy.raw_value);mix(u->shield_points.raw_value);mix(u->remaining_build_time);
   if(g_ui->game_st.eud_enabled95){mix(u->flingy_movement_type);mix(u->parasite_flags);mix(u->blinded_by);mix(u->detected_flags);
    status_timers108(*u);
    mix(u->repulse_flags);mix(u->repulse_direction.raw_value);mix(u->repulse_index);
    mix(u->wireframe_randomizer);
    if(u->unused_0x08c105){mix(0x554e4954313035ull);mix(u->unused_0x08c105);}}
   mix(u->order_state);mix(u->main_order_timer);mix(u->order_target.pos.x);mix(u->order_target.pos.y);
   mix(g_ui->get_unit_id(u->order_target.unit).raw_value);
   for(auto* t:u->build_queue)mix(int(t->id));
  }
 }
 return h;
}
static void net_apply(const uint8_t* a,size_t an,const uint8_t* b,size_t bn) {
 if(!net_active||!g_ui||net_remaining!=0||g_ui->st.current_frame%bwgame::native_network_turn_frames97)throw std::runtime_error("Multiplayer frame order differs");
 net_validate(a,an);net_validate(b,bn); // Validate both before either can mutate the world.
 if(an)g_ui->apply_commands(0,a,an);if(bn)g_ui->apply_commands(1,b,bn);net_remaining=bwgame::native_network_turn_frames97;
}
static void net_apply_all(const std::array<std::vector<uint8_t>,8>& commands) {
 if(!net_active||!g_ui||net_remaining!=0||g_ui->st.current_frame%bwgame::native_network_turn_frames97)throw std::runtime_error("Multiplayer frame order differs");
 for(auto& c:commands)net_validate(c.data(),c.size());
 for(int i=0;i<8;i++)if(!commands[i].empty())g_ui->apply_commands(i,commands[i].data(),commands[i].size(),true);
 net_remaining=bwgame::native_network_turn_frames97;
}
static void net_step() {
 if(!net_active||!g_ui||net_remaining<=0)throw std::runtime_error("Missing multiplayer input");
 native_diagnostics159::Scope timer159(native_diagnostics159::Stage::Simulation,g_ui->st.current_frame);
 openbw_step();--net_remaining;
}
static void net_peer_left() {
 if(!net_active||!g_ui)return;
 bwgame::a_vector<uint8_t> input;bwgame::bw_cmd cmd(input);cmd.player_leave(1);
 g_ui->apply_commands(1-g_ui->my_player,input.data(),input.size());
 for(int i=0;i<32&&!g_ui->outcome;i++){openbw_step();g_ui->poll_events();}
 g_ui->poll_events();net_active=false;net_remaining=0;
}
