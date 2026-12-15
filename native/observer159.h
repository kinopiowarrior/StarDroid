#pragma once
// Read-only live skirmish views. This role never changes a simulation owner.
static void observer_set_view159(int owner) {
 if(!g_ui||!g_ui->observer159||native_replay::is_active())return;
 if(owner < -1 || owner >= 8 || (owner>=0&&!(g_ui->observer_players159()&(1u<<owner))))return;
 g_ui->observer_view159=owner;g_ui->fog_player=owner;
 g_ui->current_selection_clear();g_ui->groups={};g_ui->outgoing.clear();
 g_ui->clear_pending();g_ui->targeting=false;g_ui->menu=0;
 g_ui->clear_fog_memory223();
 if(owner>=0)g_ui->center_on(g_ui->game_st.start_locations[owner]);
 g_ui->refresh_card();
}
static const char* observer_roster159() {
 static bwgame::a_string text;text.clear();
 if(!g_ui||!g_ui->observer159)return text.c_str();
 for(int p=0;p<8;++p)if(g_ui->observer_players159()&(1u<<p)) {
  auto name=g_ui->rep.player_names[p];for(char& c:name)if((unsigned char)c<32||c==127)c=' ';
  if(name.empty())name=bwgame::format("Computer %d",p+1);
  text+=bwgame::format("%d\t%d\t%s\n",p,int(g_ui->st.players[p].race),name);
 }
 return text.c_str();
}
