#pragma once
// Diplomacy is expressed in the original BW command stream: 13 shares vision,
// 14 changes directed alliances (0 enemy, 1 ally, 2 ally with shared victory).
// The same bytes are synchronized, recorded and replayed; state already belongs
// to the save format and multiplayer checksum.
static bool diplomacy_player151(int p) {
 if(!g_ui||p<0||p>=8)return false;
 const auto& player=g_ui->st.players[p];
 return (player.controller==bwgame::player_t::controller_occupied ||
         player.controller==bwgame::player_t::controller_computer_game) &&
        !g_ui->player_defeated(p);
}
static bool diplomacy_available151() {
 return g_ui&&net_active&&!g_ui->spectator&&!g_ui->outcome&&
        diplomacy_player151(g_ui->my_player);
}
static int diplomacy_lock151() {
 return g_ui->game_st.team_game?1:g_ui->rep.game_type==3?2:0;
}
static bool diplomacy_victory151(int owner) {
 for(int p=0;p<8;++p)if((p==owner||diplomacy_player151(p))&&g_ui->st.alliances[owner][p]==2)return true;
 return false;
}
static const char* diplomacy_text151() {
 static bwgame::a_string text;text.clear();
 if(!diplomacy_available151())return text.c_str();
 int me=g_ui->my_player;unsigned allied=0;
 for(int p=0;p<8;++p)if(g_ui->st.alliances[me][p])allied|=1u<<p;
 text=bwgame::format("%d\t%d\t%u\t%u\t%d\n",me,diplomacy_lock151(),allied,
                    unsigned(g_ui->st.shared_vision[me]&255),g_ui->game_st.team_game||diplomacy_victory151(me));
 for(int p=0;p<8;++p)if(p!=me&&diplomacy_player151(p)) {
  bwgame::a_string name=g_ui->rep.player_names[p];
  for(char& ch:name)if(static_cast<unsigned char>(ch)<32||ch==127)ch=' ';
  if(name.empty())name=bwgame::format("Player %d",p+1);
  text+=bwgame::format("%d\t%d\t%d\t%d\t%s\n",p,g_ui->st.players[p].color,
      g_ui->st.alliances[p][me],int((g_ui->st.shared_vision[p]>>me)&1),name.c_str());
 }
 return text.c_str();
}
static void diplomacy_command151(unsigned allies,unsigned vision,unsigned victory,unsigned changed) {
 if(!diplomacy_available151()||diplomacy_lock151()||allies>255||vision>255||victory>1||(changed&~0x1ffffu))return;
 const int me=g_ui->my_player;
 auto alliances=g_ui->st.alliances[me];unsigned share=g_ui->st.shared_vision[me];
 bool allied_victory=(changed&0x10000u)?victory!=0:diplomacy_victory151(me);
 for(int p=0;p<8;++p)if(p!=me&&diplomacy_player151(p)) {
  if(changed&(1u<<p))alliances[p]=(allies&(1u<<p))?(allied_victory?2:1):0;
  if(changed&(1u<<(p+8)))share=(share&~(1u<<p))|(vision&(1u<<p));
 }
 if(changed&0x10000u) {
  // Store the global checkbox in the self-alliance even with no current allies.
  // Neutral/script-only owners and self vision are never changed by the dialog.
  for(int p=0;p<8;++p)if(p==me||(diplomacy_player151(p)&&alliances[p]))alliances[p]=allied_victory?2:1;
 }
 if(alliances!=g_ui->st.alliances[me]) {
  uint32_t packed=0;for(int p=0;p<12;++p)packed|=uint32_t(alliances[p]&3)<<(2*p);
  g_ui->cmds.begin(14);g_ui->cmds.u32(packed);g_ui->cmds.end();
 }
 if(share!=g_ui->st.shared_vision[me]) {
  g_ui->cmds.begin(13);g_ui->cmds.u16(share&255);g_ui->cmds.end();
 }
}
