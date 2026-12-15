#include <sys/wait.h>
#include <unistd.h>
int scenes(int argc,char**argv){
#include "compare236/init.inc"
g.st.game->retail_parity238=!std::getenv("LEGACY_AI238");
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
    if(m==18)target->maelstrom_timer=30;
  }
  if(m>=50) {
    g.towns[2].campaign=(m&1);
    switch(m/2){
      case 26:target->parasite_flags=8;break;
      case 27:target->parasite_flags=4;break;
      case 28:target->blinded_by=8;break;
      case 29:target->blinded_by=4;break;
      case 30:target->storm_timer=2;break;
      case 31:caster->energy=fp8::integer(175);break;
      case 32:caster->energy=fp8::integer(100);break;
      case 33:caster->energy=fp8::integer(150);break;
    }
  }
  check(g.has_order_ai223(caster)&&g.unit_can_see_target(caster,target),"AI precondition");
  int en=caster->energy.integer_part();
  const bool legacy=!g.st.game->retail_parity238;
  auto rand_before=g.st.random_counts[42];
  g.st.lcg_rand_state=std::getenv("SEED238")?uint32_t(std::strtoul(std::getenv("SEED238"),nullptr,0)):0u;
  g.ai_combat_abilities(2);
  if (split)g.ai_combat_abilities(3);
  if (i==45 && b<0 && m>=50) {
    check(g.st.random_counts[42]-rand_before==(!legacy && (m&1)),"Queen random stream count");
    if (m==52 && !legacy && caster->order_type->id==Orders::CastParasite){
        check(!g.spell_order_valid(caster),"Late check passed with another player's mark");
    }
  }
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
