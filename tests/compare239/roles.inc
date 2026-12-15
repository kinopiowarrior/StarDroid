int roles239(int argc,char**argv){
#include "compare236/init.inc"
 for(int owner:{2,3}){
   g.st.players[owner].controller=player_t::controller_computer_game;
   for(int k=0;k<44;++k) {
     g.st.tech_researched[owner][TechTypes(k)]=true;
     g.st.game->tech_available[owner][TechTypes(k)]=true;
   }
 }
 auto create=[&](int n,int owner,xy pos){
   auto*u=make(U(n),owner,pos);
   g.move_unit(u,pos);
   u->military_home_region223=1;
   u->sprite->visibility_flags=255;u->detected_flags=255;
   u->energy=fp8::integer(0);
   u->order_type=g.get_order_type(n==34?Orders::MedicIdle:Orders::PlayerGuard);
   u->order_state=0;u->order_target.unit=nullptr;
   return u;
 };
 auto* first=create(34,2,{256,960});
 auto* next=create(34,2,{320,960});
 auto* third=create(34,3,{448,384});
 auto* far=create(0,2,{1776,960});
 far->parasite_flags=2;
 check(g.restoration_medic239(2)==first && g.restoration_medic239(3)==third,"per player");
 next->energy=fp8::integer(150);
 g.ai_combat_abilities(2);
 check(!next->order_target.unit && g.restoration_medic239(2)==first,"energy does not move role");
 g.st.game->eud_enabled95=true;
 check(!g.stock_spells239() && !g.restoration_medic239(2),"EUD guard");
 g.st.game->eud_enabled95=false;
 first->energy=fp8::integer(150);
 auto *local=create(39,2,{800,960});
 local->plague_timer=10;
 g.ai_combat_abilities(2);
 check(next->order_target.unit==local && first->order_target.unit==far,"ordinary and map-wide Restoration");
 auto fid=g.get_unit_id(first),nid=g.get_unit_id(next),tid=g.get_unit_id(third);
 auto save=save_game();
 g.st.restoration_medic239={};
 restore_game(save);
 auto& h=*g_campaign;
 first=h.get_unit(fid);next=h.get_unit(nid);third=h.get_unit(tid);
 check(first && next && third && h.get_unit(h.st.restoration_medic239[2])==first &&
       h.get_unit(h.st.restoration_medic239[3])==third,"role save/load");
 h.set_unit_owner(first,3,false);
 check(h.restoration_medic239(2)==next && h.restoration_medic239(3)==third,"transfer");
 h.kill_unit(third);
 check(h.restoration_medic239(3)==first,"replacement");
 h.kill_unit(next);
 check(h.restoration_medic239(2)==nullptr,"no survivor");
 puts("PASS MedicIdle, per-player identity, energy, EUD, range, transfer, save/load and death");
 return 0;
}
