int speaker240(int argc,char**argv){
#include "compare236/init.inc"
 g.my_player=0;g.fog_player=-1;g.st.players[0].controller=player_t::controller_occupied;
 g.st.locations[0].area={{800,800},{1200,1200}};
 g.st.locations[0].elevation_flags=0;
 int j,m;
 fflush(nullptr);
 while(std::cin>>j>>m){
   pid_t pid=fork();
   if(pid<0)return 2;
   if(pid){int rc;if(waitpid(pid,&rc,0)!=pid||rc){fprintf(stderr,"failed %d %d\n",j,m);return 3;}continue;}
   auto spawn=[&](int type,xy pos){
     auto*u=make(U(type),0,pos);g.move_unit(u,pos);
     u->sprite->visibility_flags=255;u->detected_flags=255;
     check(u->position==pos && g.u_completed(u),"placement");
     return u;
   };
   auto*a=spawn(j,m==2?xy(640,640):xy(920,928));
   auto*b=m>=3?spawn(j,xy(1088,1056)):nullptr;
   if(m==1||m==4)g.kill_unit(a);
   g.have_last_event=false;g.rescue_flashes.clear();
   auto speech=act(7,0,j,350,8);speech.time_n=3000;speech.sound_index=1;
   int duration=g.on_scenario_action(0,speech);
   auto out=[&](unit_t*u){
     printf(" %d %d %d %d %u",u->position.x,u->position.y,int(u->order_type->id),int(u->order_state),unsigned(u->status_flags));
   };
   printf("%d %d",j,m);out(a);if(b)out(b);else printf(" 0 0 0 0 0");
   printf(" %d %d %d %d %d\n",duration,int(g.rescue_flashes.count(a->sprite->index))+(b?2*int(g.rescue_flashes.count(b->sprite->index)):0),int(g.have_last_event),g.have_last_event?g.last_event_pos.x:0,g.have_last_event?g.last_event_pos.y:0);
   fflush(stdout);_exit(0);
 }
 return 0;
}
