#include <sys/wait.h>
#include <unistd.h>
static int recheck236(int argc,char**argv){
#include "init.inc"
g.st.players[2].controller=player_t::controller_computer_game;
g.st.alliances[2][1]=g.st.alliances[1][2]=0;
{std::vector<unit_t*> old;for(auto*u:g.find_units(g.map_bounds()))old.push_back(u);for(auto*u:old)g.move_unit(u,{168,168});}
int i,ord,j,mode,dist,pair;
fflush(nullptr);
int fails=0;
while(std::cin>>i>>ord>>j>>mode>>dist>>pair){
 pid_t pid=fork();
 if(pid<0)return 2;
 if(pid){int rc;waitpid(pid,&rc,0);if(rc){++fails;fprintf(stderr,"skip %d %d %d %d status %d\n",i,ord,j,mode,rc);}continue;}
 try{
   const bool firing=mode==9||mode==6||mode==8||mode==14||mode==15;
   const bool hurt=mode==2||mode==8;
   const bool support=ord==148||ord==137||ord==141||ord==119||ord==180;
   auto o=Orders(ord);
   int tech=int(g.order_tech168(g.get_order_type(o)));
   for(int k=0;k<44;k++){g.st.tech_researched[2][TechTypes(k)]=true;g.st.game->tech_available[2][TechTypes(k)]=true;}
   auto start=[&](int n,int player,xy pos,Orders order){
     auto*u=make(U(n),player,pos);
     g.move_unit(u,pos);u->sprite->visibility_flags=255;u->detected_flags=255;
     u->energy=fp8::integer(g.ut_has_energy(u)?(player==1&&(mode==1||mode==10)?50:200):0);
     if(player==1&&hurt){u->hp.raw_value/=2;if(u->unit_type->has_shield)u->shield_points=fp8::integer(0);}
     if(player==2&&order==Orders::PlayerGuard&&hurt)u->hp.raw_value/=2;
     u->status_flags&=~0x3000;u->order_state=0;u->order_type=g.get_order_type(order);
     u->order_target.unit=nullptr;u->order_target.pos=pos;
     return u;
   };
   auto*a=start(i,2,{800,960},Orders::Guard);
   a->military_home_region223=1;
   auto* typ=g.get_unit_type(U(j));
   auto* t=start(j,1,{800+dist,960},firing?Orders::AttackUnit:(typ->flags&1)?Orders::Nothing:Orders::PlayerGuard);
   int initShield=typ->shield_points*256;
   auto*t2=pair?start(j,1,{800+dist,1016},t->order_type->id):nullptr;
   if(firing){t->order_target.unit=a;if(t2)t2->order_target.unit=a;}
   auto* friendly=support?start(j,2,{896,1024},Orders::PlayerGuard):nullptr;
   if(friendly){
     friendly->lockdown_timer=mode==16?12:0;friendly->ensnare_timer=mode==17?12:0;
     friendly->irradiate_timer=mode==18?12:0;friendly->plague_timer=mode==19?12:0;
   }
   int sid=t->subunit?int(t->subunit->unit_type->id):0;
   check(g.has_order_ai223(a)&&g.unit_can_see_target(a,t)&&g.u_completed(t)&&!g.u_invincible(t)&&!g.us_hidden(t),"selection");
   check(g.ai_spell_ready(a,o)&&a->energy==fp8::integer(200),"spell ready");
   if (mode==90) check(g.ut_hero(a),"hero control");
   g.ai_combat_abilities(2);
   auto tar=a->order_target.unit;
   printf("p %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",
       i,ord,j,mode,dist,pair,sid,int(a->status_flags),int(t->status_flags),int(t->hp.raw_value),int(t->shield_points.raw_value),int(t->energy.raw_value),int(t->order_type->id),int(a->order_type->id),tar==t?1:tar==t2&&tar?2:tar==friendly&&tar?3:tar==a?4:tar?5:0,tech,1,int(a->hp.raw_value),int(a->shield_points.raw_value),int(t->position.x-a->position.x),int(t->position.y-a->position.y),int(a->order_target.pos.x-a->position.x),int(a->order_target.pos.y-a->position.y),int(t->lockdown_timer),int(initShield));
   fflush(nullptr);_exit(0);
 }catch(const std::exception&e){fprintf(stderr,"fixture %d %d %d: %s\n",ord,j,mode,e.what());_exit(1);}
}
return fails?1:0;
}
