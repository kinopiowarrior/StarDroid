int states240(int argc,char**argv){
#include "compare236/init.inc"
 g.st.players[2].controller=player_t::controller_computer_game;
 g.st.alliances[2][1]=g.st.alliances[1][2]=0;
 for(int k=0;k<44;k++) {
   g.st.tech_researched[2][TechTypes(k)]=true;
   g.st.game->tech_available[2][TechTypes(k)]=true;
 }
 int i,j,k,h,n,ax,ay,x,y,z,w;
 fflush(nullptr);
 while(std::cin>>i>>j>>k>>h>>n>>ax>>ay>>x>>y>>z>>w){
   pid_t pid=fork();
   if(pid<0)return 2;
   if(pid){int rc;if(waitpid(pid,&rc,0)!=pid||rc){fprintf(stderr,"failed %d %d %d %d %d\n",i,j,k,h,n);return 3;}continue;}
   auto spawn=[&](int type,int owner,xy pos){
     auto*u=make(U(type),owner,pos);
     g.move_unit(u,pos);
     u->sprite->visibility_flags=255;u->detected_flags=255;
     u->energy=fp8::integer(0);
     u->status_flags&=~0x3000;
     u->order_type=g.get_order_type(Orders::PlayerGuard);
     u->order_target.unit=nullptr;u->order_target.pos=pos;u->order_state=0;
     check(u->position==pos && g.u_completed(u),"placement");
     return u;
   };
   auto*c=spawn(i,2,{ax,ay});
   c->military_home_region223=1;
   c->order_type=g.get_order_type(Orders::Guard);
   c->energy=fp8::integer(h==5?175:200);
   const bool friendly=h==2||h==3||h==4||h==8;
   g.towns[2].campaign=(h==5||h==10);
   auto* a=spawn(j,n==38?0:friendly?2:1,{x,y});
   auto* b=k<0?nullptr:spawn(k,friendly?2:1,{z,w});
   auto* worker=h==1||h==4?spawn(64,h==4?1:2,{832,1504}):nullptr;
   for(auto*u:{a,b})if(u) {
      if(worker&&g.unit_can_attack_target(u,worker)){
        u->order_target.unit=worker;u->order_type=g.get_order_type(Orders::AttackUnit);
      }
      if(h==2)u->plague_timer=30;
      if(h==4 && u->hp.ceil().integer_part()>75)u->hp=fp8::integer(75);
      if(h==6 && g.ut_has_energy(u))u->energy=fp8::integer(200);
      if(h==8)u->parasite_flags=2;
      check(g.unit_can_see_target(c,u),"visibility");
   }
   switch (n) {
      case 31: g.kill_unit(a); break;
      case 32: g.u_set_status_flag(a,unit_t::status_flag_invincible);break;
      case 33: g.u_set_status_flag(a,unit_t::status_flag_hallucination);a->energy=fp8::integer(0);break;
      case 34: g.stasis_unit(a);break;
      case 35: a->sprite->visibility_flags=0;break;
      case 36: g.u_set_status_flag(a,unit_t::status_flag_requires_detector);a->detected_flags=0;break;
      case 37: g.u_set_status_flag(a,unit_t::status_flag_requires_detector);a->detected_flags=255;break;
   }
   check(g.has_order_ai223(c),"AI");
   g.st.lcg_rand_state=0;
   g.ai_combat_abilities(2);
   auto*picked=c->order_target.unit;
   check(picked==nullptr || picked==a || picked==b || picked==worker,"unclassified target");
   printf("s %d %d %d %d %d %d %d",i,j,k,h,n,int(c->order_type->id),!picked?0:picked==a?1:picked==b?2:3);
   for(auto*u:{c,a,b,worker}) if(u) printf(" %d %d %d %d %d %d %d %u %d %d %d",int(u->unit_type->id),u->owner,u->position.x,u->position.y,int(u->hp.raw_value),int(u->shield_points.raw_value),int(u->energy.raw_value),unsigned(u->status_flags),u==c?2:int(u->order_type->id),u->subunit?int(u->subunit->unit_type->id):0,u==c?0:int(u->order_target.unit==worker && worker));
   puts("");fflush(nullptr);_exit(0);
 }
 return 0;
}
