int cast240(int argc,char** argv){
#include "compare236/init.inc"
 for(int p:{2,3}){
   g.st.alliances[p][1]=g.st.alliances[1][p]=0;
   g.st.players[p].controller=player_t::controller_computer_game;
   for(int k=0;k<44;k++) {
     g.st.tech_researched[p][TechTypes(k)]=true;
     g.st.game->tech_available[p][TechTypes(k)]=true;
   }
 }
 int i,j,order,mode,who,second,subject;
 fflush(nullptr);
 while(std::cin>>i>>j>>order>>mode>>who>>second>>subject){
   auto pid=fork();
   if(pid<0)return 2;
   if(pid){int rc;if(waitpid(pid,&rc,0)!=pid||rc){fprintf(stderr,"failed %d %d %d %d %d %d %d\n",i,j,order,mode,who,second,subject);return 3;}continue;}
   const int owner=who==2?3:2;
   if(!who)g.st.players[owner].controller=player_t::controller_occupied;
   auto spawn=[&](int type,int player,xy pos){
      auto*u=make(U(type),player,pos);g.move_unit(u,pos);
      u->sprite->visibility_flags=255;u->detected_flags=255;
      u->status_flags&=~0x3000; // let the unit finish its creation animation before the order check
      u->order_type=g.get_order_type(Orders::PlayerGuard);
      u->military_home_region223=who&&player!=1?1:-1;
      u->order_target.unit=nullptr;u->order_target.pos=pos;u->order_state=0;
      u->energy=fp8::integer(0);
      check(u->position==pos && g.u_completed(u),"placed");
      return u;
   };
   auto*a=spawn(i,owner,{288,416});
   auto*t=spawn(j,1,{416,416});
   auto*b=second<0?nullptr:spawn(second,2,{1472,1280});
   auto*v=second<0?nullptr:spawn(subject,1,{1600,1280});
   if(b){b->order_type=g.get_order_type(Orders::Guard);b->energy=fp8::integer(200);}
   a->energy=fp8::integer(200);
   a->order_type=g.get_order_type(Orders(order));
   a->order_target.unit=t;a->order_target.pos=t->position;
   a->order_state=1;
   a->heading=g.units_direction(a,t);
   a->move_target.pos=a->position;
   g.u_set_movement_flag(a,4);
   check(g.has_order_ai223(a)==(who!=0) && g.unit_can_see_target(a,t),"AI or visibility");
   check(g.unit_can_use_tech(a,g.get_tech_type(g.order_tech168(a->order_type))),"tech");
   if(mode==1)g.irradiate_unit(t,nullptr,1);
   if(mode==2)g.blind_unit(t,3);
   if(mode==3)g.maelstrom_unit(t);
   if(mode==4)g.lockdown_unit(t);
   int valid=g.spell_order_valid(a);
   printf("l %d %d %d %d %d %d %d",i,j,order,mode,who,second,subject);
   for(auto*u:{a,t,b,v})if(u)printf(" %d %d %d %d %u %d %d %d %d %d %d %d %d %d",int(u->unit_type->id),u->owner,u->position.x,u->position.y,
        unsigned(u->status_flags),int(u->hp.raw_value),int(u->shield_points.raw_value),int(u->energy.raw_value),u->subunit?int(u->subunit->unit_type->id):0,
        int(u->heading.raw_value),int(u->irradiate_timer),int(u->blinded_by),int(u->maelstrom_timer),int(u->lockdown_timer));
   g.st.lcg_rand_state=0;
   g.order_Spell(a);
   const int paid=200*256-int(a->energy.raw_value);
   const int launched=a->order_state==2 && int(a->order_type->id)==order;
   if(b)g.ai_combat_abilities(2);
   printf(" %d %d %d %d %d\n",valid,launched,paid,b&&b->order_type->id!=Orders::Guard?int(b->order_type->id):0,b?b->order_target.unit==v?1:b->order_target.unit?2:0:0);
   if(b) {
      check(g.st.spell_wait_mask240==(1u<<owner),"owner delay");
      if(who==1) {
        check(g.st.spell_owner240==0 && g.st.spell_delay240==60,"initial phase");
        for(int f=1;f<=69;f++){
           g.advance_spell_turn240();
           check(bool(g.st.spell_wait_mask240)==(f<69),"wrong turn for player 2");
        }
        g.ai_combat_abilities(2);
      }
      printf("q %d %d\n",int(b->order_type->id),b->order_target.unit==v?1:b->order_target.unit?2:0);
   }
   fflush(nullptr);_exit(0);
 }
 return 0;
}
