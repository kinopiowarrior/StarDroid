int release241(int argc,char**argv){
#include "compare236/init.inc"
 g.st.alliances[2][1]=g.st.alliances[1][2]=0;
 g.st.players[2].controller=player_t::controller_occupied;
 int i,j;
 fflush(nullptr);
 while(std::cin>>i>>j){
   pid_t pid=fork();
   if(pid<0)return 2;
   if(pid){int rc;if(waitpid(pid,&rc,0)!=pid||rc){fprintf(stderr,"failed %d %d\n",i,j);return 3;}continue;}
   auto spawn=[&](int type,int owner,xy pos){
     auto*u=make(U(type),owner,pos);g.move_unit(u,pos);
     u->sprite->visibility_flags=255;u->detected_flags=255;
     u->order_type=g.get_order_type(Orders::PlayerGuard);
     u->order_target.unit=nullptr;u->order_target.pos=pos;u->order_state=0;
     check(u->position==pos && g.u_completed(u),"placement");
     return u;
   };
   auto*c=spawn(i,2,{960,960});
   auto*a=spawn(j,1,{1024,864});
   auto record=[&](auto *u){
      printf(" %d %d %d %d %u %d %d %d %d %d %u %d",int(u->unit_type->id),u->owner,u->position.x,u->position.y,
        unsigned(u->status_flags),int(u->hp.raw_value),int(u->shield_points.raw_value),int(u->energy.raw_value),
        u->subunit?int(u->subunit->unit_type->id):0,int(u->heading.raw_value),u->subunit?unsigned(u->subunit->status_flags):0u,u->subunit?int(u->subunit->heading.raw_value):0);
   };
     for(int p:{1,2}){
      if(p==2)g.set_unit_owner(a,2,false);
      for(int ai:{0,1}){
       g.st.players[2].controller=ai?player_t::controller_computer_game:player_t::controller_occupied;
       c->military_home_region223=ai?1:-1;
       check(bool(g.has_order_ai223(c))==bool(ai),"release AI");
       for(int mode=0;mode<=10;mode++){
         a->lockdown_timer=mode==1?20:0;a->stasis_timer=mode==2?20:0;
         a->parasite_flags=mode==3?4:0;a->plague_timer=mode==4?20:0;
         a->ensnare_timer=mode==5?20:0;a->irradiate_timer=mode==6?20:0;
         a->maelstrom_timer=mode==7?20:0;
         auto orig=a->status_flags;
         if(mode==8)g.u_set_status_flag(a,unit_t::status_flag_hallucination);
         if(mode==2||mode==9)g.u_set_status_flag(a,unit_t::status_flag_invincible);
         auto energy=a->energy;
         if(mode==10)a->energy=fp8::integer(200);
         printf("r %d %d %d %d %d",i,j,p,ai,mode);record(c);record(a);
         for(int id:{113,115,119,120,121,122,137,141,142,143,144,145,146,147,148,180,181,182,184,185,186}){
            c->order_type=g.get_order_type(Orders(id));c->order_target.unit=a;c->order_target.pos=a->position;
            printf(" %d",int(g.spell_order_valid(c)));
         }
         printf("\n");a->energy=energy;a->status_flags=orig;
       }
      }
     }
     fflush(nullptr);_exit(0);
 }
 return 0;
}
