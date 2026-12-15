int area239(int argc,char**argv) {
 if(argc!=3)return 1;
#include "compare236/init.inc"
 g.st.game->retail_parity239=!std::getenv("LEGACY239");
 g.st.players[2].controller=player_t::controller_computer_game;
 g.st.alliances[2][1]=g.st.alliances[1][2]=0;
 for(int k=0;k<44;++k){
    g.st.tech_researched[2][TechTypes(k)]=true;
    g.st.game->tech_available[2][TechTypes(k)]=true;
 }
 int i,j,k,m;
 fflush(nullptr);
 while(std::cin>>i>>j>>k>>m) {
  auto pid=fork();
  if(pid<0)return 2;
  if(pid){
    int rc;
    if(waitpid(pid,&rc,0)!=pid || rc){fprintf(stderr,"failure %d %d %d %d\n",i,j,k,m);return 3;}
    continue;
  }
  auto spawn=[&](int n,int who,int x,int y) {
    auto*u=make(U(n),who,{x,y});g.move_unit(u,{x,y});
    u->sprite->visibility_flags=255;u->detected_flags=255;
    u->energy=fp8::integer(0);u->status_flags&=~0x3000;
    u->order_state=0;u->order_type=g.get_order_type(Orders::PlayerGuard);
    u->order_target.unit=nullptr;u->order_target.pos=u->position;
    check(u->position==xy(x,y) && g.u_completed(u),"unit setup");return u;
  };
  auto* a=spawn(i,2,800,960);
  auto* target=spawn(j,1,992,960);
  auto* worker=spawn(i==45||i==46?41:64,2,800,1088);
  auto* support=target;
  const bool alone=m==2;
  if(!alone)for(int y:{896,960,1024}){
    support=spawn(k,1,1056,y);
    if(k==8)support->energy=fp8::integer(100);
    if (m==1 || m==0) {
       if(k==103)g.u_set_status_flag(support,unit_t::status_flag_burrowed);
       g.u_set_status_flag(support,unit_t::status_flag_requires_detector);
       g.u_set_status_flag(support,unit_t::status_flag_cloaked);
       if(m==1)support->detected_flags&=~4u;
    }
    if(m==3)support->sprite->visibility_flags&=~4u;
    check(g.unit_can_see_target(a,support)==(m==0 || m==4),"wrong detection or fog");
  }
  a->order_type=g.get_order_type(Orders::Guard);
  a->energy=fp8::integer(i==45?175:200);a->military_home_region223=1;
  g.towns[2].campaign=i==45;
  int skip=-1;
  if(i==45 || i==63){
    skip=int(g.order_tech168(g.get_order_type(i==45?Orders::CastSpawnBroodlings:Orders::CastMindControl)));
    g.st.tech_researched[2][TechTypes(skip)]=false;
  }
  bool can=g.unit_can_attack_target(target,worker);
  if((i==71||i==45||i==63)&&can){
    target->order_type=g.get_order_type(Orders::AttackUnit);target->order_target.unit=worker;
  }
  check(g.unit_can_see_target(a,target) && g.has_order_ai223(a),"AI setup");
  g.st.lcg_rand_state=0;
  g.ai_combat_abilities(2);
  auto* picked=a->order_target.unit;
  printf("p %d %d %d %d %d %d %d %d %d",i,j,k,m,skip,int(target->order_type->id),target->subunit?int(target->subunit->unit_type->id):0,int(a->order_type->id),picked==target?1:!picked?0:2);
  for(auto*u:{a,target,worker,support}) printf(" %u %d %d %d %d",unsigned(u->status_flags),int(u->hp.raw_value),int(u->shield_points.raw_value),int(u->energy.raw_value),int(u->unit_type->id));
  printf("\n");fflush(nullptr);_exit(0);
 }
 return 0;
}
