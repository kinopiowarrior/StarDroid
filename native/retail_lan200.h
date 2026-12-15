#pragma once
// The PC provider orders command streams by peer, independently of game slots.
namespace retail_lan200 {
using bytes_t=std::vector<uint8_t>;
struct sync_record {
 int update=0;
 uint16_t word=0;
 std::array<uint8_t,256> rows{};
 std::array<uint8_t,8> counts{};
 int camera_row=0;
};
static std::array<sync_record,16> history;
static std::array<bool,517> checked_sprites;
static int last_turn=-1,last_sent=0;
static bytes_t last_payload;
static int turns_applied=0;
static bool paused=false;
static std::array<uint8_t,8> pauses_left{};
static void request_pause(bool request){
 if(!retail_active200||!g_ui||request==paused)return;
 if(request&&!pauses_left[g_ui->my_player])return;
 g_ui->cmds.bare(request?16:17);
}
struct departure {int slot,reason;};
static std::vector<int> peer_slots;
static int turn_timeout=1000,turn_budget=0;
static uint32_t rotate(uint32_t value,int shift=3){return value<<shift|value>>(32-shift);}
static uint32_t resources(const bwgame::state& s){
 uint32_t h=s.current_minerals[11];
 for(int i=11;i>0;--i)h=rotate(rotate(h)^s.current_gas[i])^s.current_minerals[i-1];
 h=rotate(rotate(h)^s.current_gas[0]);return rotate(rotate(rotate(h)^s.lcg_rand_state)^uint32_t(s.current_frame));
}
static uint32_t units(const bwgame::state& s){
 uint32_t h=0;
 for(auto* u:bwgame::ptr(s.visible_units)){
  uint32_t v=uint32_t(u->unit_type->id);
  v=rotate(v)^uint32_t(u->shield_points.raw_value);v=rotate(v)^uint16_t(u->energy.raw_value);
  v=rotate(v)^uint32_t(int16_t(u->position.x));v=rotate(v)^uint32_t(int16_t(u->position.y));
  v=rotate(v)^uint32_t((u->hp.raw_value+255)/256);h=rotate(h^rotate(v));
 }
 return h;
}
static uint32_t tile_row(const bwgame::state& s,unsigned row){
 unsigned width=s.game->map_tile_width,base=row%s.game->map_tile_height*width;
 uint32_t h=0;
 for(unsigned i=0;i<width;++i){
  const auto& t=s.tiles[base+i];uint32_t flags=(uint32_t(t.flags)<<16)|(uint32_t(t.explored)<<8)|t.visible;
  h=rotate(h^(flags&0xbfffffffu));
 }
 return h;
}
static void capture_word(int update){
 auto& record=history[update%16];record.update=update;
 const auto& s=g_ui->st;
 uint32_t hash=((update&1)?resources(s):units(s))^tile_row(s,update-1)^0x10100;
 record.word=uint16_t(hash^(hash>>16));
}
static void capture_drawing(sync_record& record){
 record.rows.fill(0);record.camera_row=g_ui->screen_pos.y/32;
 const auto& s=g_ui->st;
 for(size_t row=0;row<std::min(record.rows.size(),s.sprites_on_tile_line.size());++row)
  for(const auto& sprite:s.sprites_on_tile_line[row]){
   size_t type=size_t(sprite.sprite_type->id);
   if(type<checked_sprites.size()&&checked_sprites[type])record.rows[row]^=uint8_t(sprite.visibility_flags);
  }
}
static std::array<uint8_t,8> minimap_counts(){
 std::array<uint8_t,8> counts{};const auto& s=g_ui->st;
 for(int owner=0;owner<12;++owner)for(auto* u:bwgame::ptr(s.player_units[owner])){
  unsigned type=unsigned(u->unit_type->id);
  if(!u->sprite||g_ui->ut_turret(u)||type==105||(type>=202&&type<=213))continue;
  unsigned flags=u->sprite->visibility_flags;
  if(u->status_flags&(bwgame::unit_t::status_flag_cloaked|bwgame::unit_t::status_flag_requires_detector))flags&=u->detected_flags;
  for(unsigned p=0;p<counts.size();++p)if(flags&(1u<<p))++counts[p];
 }
 return counts;
}
using slots_t=std::array<int,8>;
static slots_t room_colors{};
static constexpr unsigned extended_colors203[]={0x74a47c,0x7290b8,0x00e4fc,0xffc4e4,0x808000,
                                       0xd2f53c,0x000080,0xf032e6,0x808080,0x3c3c3c};
static void apply_room_colors(const slots_t& colors,const slots_t& controllers){
 // Classic imported art has sixteen indexed ramps. Preserve its standard ramps, and give each
 // distinct extended PC color a free ramp on this game instance, including on the minimap.
 auto& art=g_ui->img;const auto& palette=g_ui->tileset_img.wpe;
 art.remastered_player_tints = {};
 const auto red=art.player_unit_colors[0];
 int peak=1;for(uint8_t index:red)peak=std::max(peak,int(palette[4*index]));
 auto nearest=[&](int r,int g,int b){
  int best=1,distance=INT_MAX;
  for(int index=1;index<256;++index){
   int dr=palette[4*index]-r,dg=palette[4*index+1]-g,db=palette[4*index+2]-b;
   int d=dr*dr+dg*dg+db*db;if(d<distance){distance=d;best=index;}
  }
  return uint8_t(best);
 };
 std::array<int,22> mapping;mapping.fill(-1);
 std::array<bool,16> used{};
 for(int i=0;i<12;++i)mapping[i]=i;
 for(int i=8;i<12;++i)used[i]=true;
 for(int i=0;i<8;++i)if(controllers[i]&&colors[i]<12)used[colors[i]]=true;
 for(int i=0;i<8;++i){
  int color=colors[i],row=mapping[color];
  if(controllers[i]&&row<0){
   row=int(std::find(used.begin(),used.end(),false)-used.begin());used.at(row)=true;mapping[color]=row;
   unsigned rgb=extended_colors203[color-12];int r=(rgb>>16)&255,g=(rgb>>8)&255,b=rgb&255;
   art.player_minimap_colors[row]=nearest(r,g,b);
   art.remastered_player_tints[row] = {{{uint8_t(r),uint8_t(g),uint8_t(b)}},true};
   for(size_t j=0;j<red.size();++j){
    int shade=palette[4*red[j]];art.player_unit_colors[row][j]=nearest(r*shade/peak,g*shade/peak,b*shade/peak);
   }
  }
  g_ui->st.players[i].color=g_ui->rep.players[i].color=row<0?i:row;
 }
 room_colors=colors;
}
static void establish_team_sight(const slots_t& controllers,const slots_t& teams){
 auto& state=g_ui->st;
 // Ordinary PC team games establish shared sight before the map reveals starting units.
 // The configurable Android loader has already revealed each player's own tiles here.
 bool shares=false;
 for(int a=0;a<8;++a)if(controllers[a]){
  state.players[a].force=teams[a];
  for(int b=0;b<8;++b)if(controllers[b]&&teams[a]==teams[b]){
   state.alliances[a][b]=2;shares|=a!=b;
  }
 }
 if(!shares)return;
 std::array<uint8_t,256> visible{};
 for(unsigned bits=0;bits<visible.size();++bits){
  visible[bits]=uint8_t(bits);
  for(int p=0;p<8;++p)if(bits&(1u<<p))visible[bits]|=uint8_t(state.shared_vision[p]);
 }
 for(auto& tile:state.tiles){
  tile.visible=uint8_t(~visible[uint8_t(~tile.visible)]);
  tile.explored=uint8_t(~visible[uint8_t(~tile.explored)]);
 }
 for(auto& line:state.sprites_on_tile_line)for(auto& sprite:line){
  int bits=sprite.visibility_flags;
  g_ui->set_sprite_visibility(&sprite,(bits&~255)|visible[uint8_t(bits)]);
 }
}
static void start_room(int slot,const std::vector<int>& peers,const slots_t& races,const slots_t& controllers,
                       const slots_t& teams,const slots_t* colors,int mode,int speed,int turn_rate,uint32_t seed){
 if(slot<0||slot>=8||peers.size()<2||peers.size()>8)throw std::runtime_error("Invalid PC LAN players.");
 std::array<bool,8> occupied{};
 for(int peer:peers){
  if(peer<0||peer>=8||occupied[peer])throw std::runtime_error("Invalid PC LAN peer assignment.");
  occupied[peer]=true;
 }
 if(!occupied[slot])throw std::runtime_error("Local player is absent from the PC LAN roster.");
 slots_t setup_races{},setup_teams{};
 for(int i=0;i<8;++i){
  if(controllers[i]==2)throw std::runtime_error("Computer opponents are unavailable in a PC LAN game.");
  if(controllers[i]!=(occupied[i]?1:0))throw std::runtime_error("PC LAN roster disagrees with its peer list.");
  setup_races[i]=occupied[i]?races[i]:0;
  setup_teams[i]=mode==15&&occupied[i]?teams[i]:1;
 }
 if(mode!=2&&mode!=3&&mode!=15)throw std::runtime_error("Unsupported PC LAN game type.");
 static constexpr int durations[]={167,111,83,67,56,48,42};
 if(speed<0||speed>6||turn_rate<0||turn_rate>24)throw std::runtime_error("Invalid PC LAN turn timing.");
 for(int i=0;i<8;++i)if(colors&&((*colors)[i]<0||(*colors)[i]>21))
  throw std::runtime_error("Invalid PC LAN player color.");
 const int denominator=durations[speed]*(turn_rate?turn_rate:24);
 configured_init(640,480,slot,setup_races.data(),controllers.data(),2,true,mode==3,true,
                 setup_teams.data(),mode==15,false,false,nullptr,nullptr,peers.front(),0,24,0,0,false,&seed);
 for(int peer:peers)if(g_ui->game_st.start_locations[peer]==bwgame::xy())
  throw std::runtime_error("A PC LAN player has no starting location on this map.");
 if(mode==15)establish_team_sight(controllers,setup_teams);
 if(colors)apply_room_colors(*colors,controllers);
 else for(int i=0;i<8;++i)room_colors[i]=g_ui->st.players[i].color;
 peer_slots=peers;turn_timeout=std::max(1000,(1000000+denominator/2)/denominator);turn_budget=0;
 // The retail LAN profile retains original landing orders. Other Android sessions use their own versioned rules.
 g_ui->st.game->initial_rules200=false;g_ui->st.updated_rules200=false;
 g_ui->st.game->retail_morph_motion203=true;
  g_ui->st.game->pc_commands246 = true;
 // A build-200 Android replay footer cannot represent the retail game rules.
 g_ui->rep_on=false;
 checked_sprites.fill(false);
 for(const auto& t:g_ui->game_st.unit_types.vec){
  if(g_ui->ut_building(&t)||!(t.staredit_availability_flags&1)||!t.flingy||!t.flingy->sprite)continue;
  size_t id=size_t(t.flingy->sprite->id);if(id<checked_sprites.size())checked_sprites[id]=true;
 }
 paused=false;pauses_left.fill(3);history={};last_turn=-1;last_sent=0;turns_applied=0;last_payload.clear();
 capture_word(1);capture_word(2);capture_word(3);retail_active200=true;
}
static void start(int slot,int first,int second,uint32_t seed){
 const slots_t races={first,second},players={1,1},teams={1,2};
 start_room(slot,{0,1},races,players,teams,nullptr,15,6,24,seed);
}
static uint32_t load32(const uint8_t* b){return uint32_t(b[0])|uint32_t(b[1])<<8|uint32_t(b[2])<<16|uint32_t(b[3])<<24;}
static void append32(bytes_t& b,uint32_t x){for(int i=0;i<4;++i)b.push_back(uint8_t(x>>(8*i)));}
static uint32_t native_tag(uint32_t t){
 if(!t||t==65535)return 0;
 unsigned field=t&8191u;if(!field||field>3400)throw std::runtime_error("Invalid Remastered unit tag.");
 unsigned index=field==1?0:field>=1702?field-1701:field+1698;
 return (index+1)|((t>>13)<<12);
}
static uint32_t retail_tag(uint32_t t){
 if(!t)return 0;
 unsigned field=t&4095u;if(!field||field>3400)throw std::runtime_error("Invalid Android unit tag.");
 unsigned index=field-1;
 return (index==0?1:index<=1699?index+1701:index-1698)|((t>>12)<<13);
}
static size_t action_size(const uint8_t* p,size_t left){
 if(!left)return 0;
 switch(p[0]){
 case 99:case 100:case 101:if(left<2||p[1]>12)break;return 2+4*p[1];
 case 96:return 12;case 97:return 13;case 98:return 5;
 case 9:case 10:case 11:if(left<2||p[1]>12)break;return 2+2*p[1];
 case 12:return 8;case 13:return 3;case 14:return 5;case 19:return 3;case 20:return 10;case 21:return 11;
 case 27:case 28:case 29:case 16:case 17:case 24:case 25:case 39:case 42:case 46:case 49:case 51:case 52:case 54:case 90:return 1;
 case 26:case 30:case 33:case 34:case 37:case 38:case 40:case 43:case 44:case 45:case 48:case 50:case 87:return 2;
 case 31:case 32:case 35:case 41:case 53:return 3;case 47:case 88:return 5;
 }
 throw std::runtime_error("Unsupported PC LAN action.");
}
static void translate(bytes_t& result,const uint8_t* p,size_t n,bool sending){
 int op=p[0];bool selections=sending?(op>=200 && op<=202):(op>=99 && op<=101);
 bool orders=sending?(op==203||op==204):(op==96||op==97);
 bool unload=sending?op==205:op==98;
 if(selections||orders||unload){
  result.push_back(uint8_t(sending?(selections?op-101:op-107):(selections?op+101:op+107)));
  size_t at=1,end=n;
  if(selections){result.push_back(p[1]);at=2;}
  if(orders){result.insert(result.end(),p+1,p+5);at=5;end=9;}
  for(;at<end;at+=4)append32(result,sending?retail_tag(load32(p+at)):native_tag(load32(p+at)));
  result.insert(result.end(),p+end,p+n);
 }else if(sending&&(op==20||op==21)){
  result.push_back(uint8_t(op==20?96:97));result.insert(result.end(),p+1,p+5);
  auto* unit=g_ui->get_unit(bwgame::classic_unit_id(uint16_t(p[5])|(uint16_t(p[6])<<8)));
  append32(result,retail_tag(g_ui->get_unit_id(unit).raw_value));result.insert(result.end(),p+7,p+n);
 }else{
  if(action_size(p,n)!=n)throw std::runtime_error("Invalid PC LAN action size.");
  result.insert(result.end(),p,p+n);
 }
}
static uint8_t fold(const sync_record& r,int row,int player){
 uint32_t h=0;
 for(int i=row;i<std::min(row+16,256);++i)h=rotate(h^(r.rows[i]&(1u<<player)),1);
 h^=h>>16;return uint8_t(h^(h>>8));
}
static bytes_t local(int update,int top_row){
 if(!retail_active200||!g_ui||update<1||update==INT_MAX)throw std::runtime_error("PC LAN session is unavailable.");
 if(update==last_sent)return last_payload;
 if(update!=last_sent+1)throw std::runtime_error("PC LAN local turn out of order.");
 const auto& r=history[update%16];if(r.update!=update)throw std::runtime_error("PC LAN simulation is waiting for a turn.");
 if(top_row<0)top_row=r.camera_row;
 int row=update<=3?0:std::min(255,std::max(0,top_row-4));
 bytes_t out={55,uint8_t(((update&15)<<4)|((update&1)?2:1)),uint8_t(r.word),uint8_t(r.word>>8),
              fold(r,row,g_ui->my_player),uint8_t(row),r.counts[g_ui->my_player]};
 auto& pending=g_ui->outgoing;
 size_t drained=0;
 while(drained<pending.size()){
  if(pending.size()-drained<3)throw std::runtime_error("Incomplete local PC LAN action.");
  const auto* frame=pending.data()+drained;size_t n=frame[0]|(size_t(frame[1])<<8);
  if(!n||n>pending.size()-drained-2)throw std::runtime_error("Invalid local PC LAN action.");
  net_validate(frame,n+2,true);bytes_t wire;translate(wire,frame+2,n,true);
  if(wire.size()>493)throw std::runtime_error("Local action exceeds PC LAN turn capacity.");
  if(out.size()+wire.size()>500)break;
  out.insert(out.end(),wire.begin(),wire.end());drained+=n+2;
 }
 pending.erase(pending.begin(),pending.begin()+drained);last_sent=update;last_payload=out;return out;
}
static bytes_t parse(const bytes_t& stream,int expected_update,int sender){
 if(stream.size()>500)throw std::runtime_error("PC LAN turn exceeds 500 bytes.");
 if(!expected_update){
  if(stream.empty() || (stream.size()==1 && stream[0]==5))return {};
  throw std::runtime_error("Invalid PC LAN warm-up turn.");
 }
 bool have_sync=false;
 bytes_t out;
 for(size_t at=0;at<stream.size();){
  const uint8_t* p=stream.data()+at;size_t left=stream.size()-at;
  if(*p==55){
   if(left<7)throw std::runtime_error("Truncated PC LAN Sync.");
   const auto& r=history[p[1]>>4];
   if(have_sync||r.update!=expected_update||((r.update&1)?2:1)!=(p[1]&15)||r.word!=(uint16_t(p[2])|uint16_t(p[3])<<8))
     throw std::runtime_error("PC LAN simulation checksum differs.");
   if(fold(r,p[5],sender)!=p[4]||((r.counts[sender]^p[6])&1))
     throw std::runtime_error("PC LAN visibility checksum differs.");
   have_sync=true;at+=7;continue;
  }
  if(*p==5){++at;continue;} // SCGP keep-alive
  size_t n=action_size(p,left);if(n>left)throw std::runtime_error("Truncated PC LAN action.");
  out.push_back(uint8_t(n));out.push_back(uint8_t(n>>8));translate(out,p,n,false);at+=n;
 }
 if(!have_sync)throw std::runtime_error("Missing PC LAN Sync.");
 net_validate(out.data(),out.size(),true);return out;
}
using streams_t=std::array<const bytes_t*,8>;
static void apply_controls(int owner,const bytes_t& commands){
 for(size_t p=0;p<commands.size();){
  size_t n=commands[p]|(size_t(commands[p+1])<<8);int op=commands[p+2];
  if(op==16&&!paused&&pauses_left[owner]){paused=true;--pauses_left[owner];}
  else if(op==17)paused=false;
  p+=2+n;
 }
}
static void dispatch(int owner,const bytes_t& commands){
 for(size_t p=0;p<commands.size();){
  size_t n=commands[p]|(size_t(commands[p+1])<<8);const auto* cmd=commands.data()+p+2;
  if(cmd[0]==29){
   auto nothing=g_ui->get_order_type(bwgame::Orders::Nothing);
   for(auto* unit:g_ui->selected_units(owner))
    if(g_ui->unit_can_receive_order(unit,nothing,owner))g_ui->set_unit_order(unit,nothing);
  }else if(cmd[0]==88){
   // Network minimap pings have no world effect. A player sees their own and their allies' pings.
   int x=cmd[1]|int(cmd[2])<<8,y=cmd[3]|int(cmd[4])<<8;
   if((owner==g_ui->my_player||g_ui->st.alliances[owner][g_ui->my_player])&&
      x<g_ui->game_st.map_width&&y<g_ui->game_st.map_height)
    g_ui->add_minimap_sweep223(bwgame::xy(x,y),owner==g_ui->my_player?0:2);
  }else if(cmd[0]!=16&&cmd[0]!=17)g_ui->apply_commands(owner,commands.data()+p,n+2);
  p+=2+n;
 }
}
static void apply_room(int turn,const streams_t& streams,const std::vector<departure>& departures={}){

 if(!retail_active200||!g_ui||turn<0||turn>65535)throw std::runtime_error("PC LAN session is unavailable.");
 if(turn==last_turn)return;
 if(last_turn>=0&&turn!=((last_turn+1)&65535))throw std::runtime_error("PC LAN peer turn out of order.");
 const int update=turns_applied?std::max(1,turns_applied-1):0;
 std::array<bool,8> leaving{};
 for(const auto& d:departures){
  if(d.slot<0||d.slot>=8||d.reason<0||d.reason>255||leaving[d.slot]||
     std::find(peer_slots.begin(),peer_slots.end(),d.slot)==peer_slots.end())
   throw std::runtime_error("Invalid PC LAN departure.");
  leaving[d.slot]=true;
 }
 std::array<bytes_t,8> actions;
 for(int slot=0;slot<8;++slot){
  bool occupied=std::find(peer_slots.begin(),peer_slots.end(),slot)!=peer_slots.end();
  if(streams[slot]?!occupied:(occupied&&!leaving[slot]))throw std::runtime_error("Incomplete or unexpected PC LAN player stream.");
  if(streams[slot])actions[slot]=parse(*streams[slot],update,slot);
 }
 // The minimap count belongs to the previous turn's pre-command sample.
 auto next_counts=minimap_counts();
 // All streams have passed checks before the first player's order changes the world.
 // The provider prepends departures, then dispatches ordinary turns in descending peer-ID order.
 for(const auto& d:departures){
  uint8_t command[]={2,0,87,uint8_t(d.reason)};g_ui->apply_commands(d.slot,command,sizeof(command));
 }
 for(auto i=peer_slots.rbegin();i!=peer_slots.rend();++i)apply_controls(*i,actions[*i]);
 for(auto i=peer_slots.rbegin();i!=peer_slots.rend();++i)dispatch(*i,actions[*i]);
 peer_slots.erase(std::remove_if(peer_slots.begin(),peer_slots.end(),[&](int slot){return leaving[slot];}),peer_slots.end());
 // The turn record samples the world after command dispatch and before this turn's first simulation frame.
 capture_word(turns_applied+3);
 turn_budget+=turn_timeout;
 if(!paused)openbw_step();turn_budget-=1000;
 // A multi-frame turn retains its first drawing and hashes its final world state.
 auto& next=history[(turns_applied+4)%16];
 capture_drawing(next);next.counts=next_counts;
 while(turn_budget>0){if(!paused)openbw_step();turn_budget-=1000;}
 last_turn=turn;++turns_applied;
 capture_word(turns_applied+3);
}
static void apply(int turn,const bytes_t& first,const bytes_t& second){
 apply_room(turn,streams_t{&first,&second});
}
}
