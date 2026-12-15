#include <sys/wait.h>
#include <unistd.h>
int disabled_target(int argc,char**argv){
#include "compare236/init.inc"
g.st.game->retail_parity239=!std::getenv("LEGACY239");
g.st.players[2].controller=player_t::controller_computer_game;
g.st.alliances[2][1]=g.st.alliances[1][2]=0;
g.st.alliances[3][1]=g.st.alliances[1][3]=0;
g.st.players[3].controller=player_t::controller_computer_game;
for(int who:{2,3})for(int k=0;k<44;k++){
 g.st.tech_researched[who][TechTypes(k)]=true;
 g.st.game->tech_available[who][TechTypes(k)]=true;
}
int i,b,j,m;
fflush(nullptr);
int errors=0;
while(std::cin>>i>>b>>j>>m){
 pid_t pid=fork();
 if(pid<0)return 2;
 if(pid){int rc;waitpid(pid,&rc,0);if(rc){++errors;fprintf(stderr,"skip %d %d %d %d status %d\n",i,b,j,m,rc);}continue;}
 try{
  auto start=[&](int n,int player,xy pos,Orders order){
    auto*u=make(U(n),player,pos);
    g.move_unit(u,pos);u->sprite->visibility_flags=255;u->detected_flags=255;
    u->energy=fp8::integer(g.ut_has_energy(u)?200:0);
    u->status_flags&=~0x3000;u->order_state=0;u->order_type=g.get_order_type(order);
    u->order_target.unit=nullptr;u->order_target.pos=pos;
    check(u->position==pos && g.u_completed(u),"Placement");
    return u;
  };
  const bool support=m>=10 && m<50;
  const bool split=(m==6 || m==7);
  const bool attack=m==2||m==3;
  auto* other=b>=0?start(b,split?3:2,{800,1088},Orders::Guard):nullptr;
  if(std::getenv("ORDINARY239")){auto* leader=start(34,2,{256,384},Orders::Guard);leader->energy=fp8::integer(0);}
  auto* caster=start(i,2,{800,960},Orders::Guard);
  auto* target=start(j,support?2:1,{992,1024},attack?Orders::AttackUnit:Orders::PlayerGuard);
  target->energy=fp8::integer((m==4||m==5)&&g.ut_has_energy(target)?200:0);
  if(attack){
     if (!g.unit_can_attack_target(target,caster))_exit(0);
     target->order_target.unit=caster;
  }
  caster->military_home_region223=1;
  if(other)other->military_home_region223=1;
  if(other && !split){
    bool seen=false;
    for(auto*u:ptr(g.st.player_units[2])) {
      if(u==caster)seen=true;
      if(u==other)check(seen,"caster order");
    }
  }
  if(m<10 && (m&1))caster->energy=fp8::integer(0);
  if (support) {
    if(m==11)target->blinded_by=2;
    if(m==12){target->acid_spore_count=1;target->acid_spore_time[0]=30;}
    if(m==13)target->parasite_flags=2;
    if(m==14)target->ensnare_timer=30;
    if(m==15)target->plague_timer=30;
    if(m==16)target->irradiate_timer=30;
    if(m==17)target->lockdown_timer=30;
    if(m>=18) {
        if(!g.ut_organic(target)) _exit(0);
        const int base=g.visible_hp_plus_shields(target);
        if(m>=19 && base<61) _exit(0);
        if(m>=19){
            int life=m==19?60:61;
            int hp=std::min(life,int(target->hp.ceil().integer_part()));
            target->hp=fp8::integer(hp);
            target->shield_points=fp8::integer(life-hp);
            check(g.visible_hp_plus_shields(target)==life,"exact durability");
        }
        if(m!=21){
            auto* src=start(63,1,{1580,1540},Orders::PlayerGuard);
            src->sprite->visibility_flags=0;
            g.maelstrom(target->position,src);
            check(target->maelstrom_timer==22 && g.unit_is_disabled(target) && !g.unit_is_disabled(caster),"Maelstrom failed");
        }
    }
  }
  check(g.has_order_ai223(caster)&&g.unit_can_see_target(caster,target),"AI precondition");
  int en=caster->energy.integer_part();
  g.st.lcg_rand_state=0;
  g.ai_combat_abilities(2);
  if (split)g.ai_combat_abilities(3);
  auto record=[&](unit_t* u){
    if(!u){printf(" 0 0 0 0 0");return;}
    auto* dest=u->order_target.unit;
    printf(" %d %d %d %d %d",int(u->status_flags),int(u->hp.raw_value),int(u->shield_points.raw_value),int(u->order_type->id),dest==target?1:!dest?0:dest==caster?2:dest==other?3:4);
  };
  printf("q %d %d %d %d %d %d %d %d %d %d %d",i,b,j,m,en,int(target->status_flags),int(target->hp.raw_value),int(target->shield_points.raw_value),int(target->energy.raw_value),int(target->order_type->id),target->subunit?int(target->subunit->unit_type->id):0);
  record(caster);record(other);
  printf(" %d\n",int(g.u_flying(target)));
  fflush(nullptr);_exit(0);
 }catch(const std::exception& e){fprintf(stderr,"fixture %d %d %d %d %s\n",i,b,j,m,e.what());_exit(1);}
}
return errors?1:0;
}
