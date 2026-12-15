int boundary237(int argc,char**argv){
#include "compare236/init.inc"
g.st.game->retail_parity238=!std::getenv("LEGACY_AI238");
g.my_player=0;g.fog_player=-1;g.set_volume(100);
auto sound=[&]{
 for(int j=0;j<int(g.sound_channels.size());j++)if(g.sound_channels[j].playing&&native_sound::is_playing(j))return int(g.sound_channels[j].sound_type->id);
 return -1;
};
fflush(nullptr);int i;
while(std::cin>>i){
 pid_t id=fork();
 if(id<0)return 2;
 if(id){int rc;waitpid(id,&rc,0);if(rc)return 2;continue;}
 try{
 auto*m=make(U(i),0,{1024,1024});
 check(int(m->unit_type->id)==i&&g.u_completed(m),"real type");
 const auto* ut=m->unit_type;
 if(g.ut_building(m)||g.u_invincible(m)||g.u_burrowed(m)||ut->first_pissed_sound<=0)_exit(0);
 const int boundary=4+std::abs(ut->last_pissed_sound-ut->first_pissed_sound)+1;
 for(int mode:{10,11,12}){
   g.current_selection_clear();g.current_selection_add(m);g.ack_unit=g.get_unit_id(m);g.ack_count=0;
   g.selection_speaker223={};g.selection_talking_until223={};g.sound_rotation=0x739ad25bu;g.previous_ack_sound=-1;
   for(int count=0;count<boundary+10;++count){
    bool order=false;
    bool mute=mode!=12 && count==boundary;
    if(mode!=11 && count==boundary+1){
        g.stasis_field(m->position,nullptr);
        check(m->stasis_timer>0,"stasis");
    }
    if(mode!=11 && count==boundary+2)g.remove_stasis(m);
    for(int j=0;j<int(g.sound_channels.size());j++){native_sound::stop(j);g.sound_channels[j].playing=false;}
    std::fill(g.last_played_sound.begin(),g.last_played_sound.end(),decltype(g.last_played_sound)::value_type{});
    g.sound_flags223=mute?(i>=106?3:5):7;g.last_selection_ack={};
    g.selection_speaker223={};g.selection_talking_until223={};
    if(order)g.play_order_ack(m);else g.on_selection(false);
    printf("s %d %d %d %d %d %d %d %d %d %d %d %u %d\n",i,mode,count,int(order),g.sound_flags223,int(m->status_flags),int(m->lockdown_timer),int(m->stasis_timer),sound(),openbw_portrait_talking(),g.ack_count,unsigned(g.sound_rotation),g.previous_ack_sound);
   }
   m->lockdown_timer=m->stasis_timer=0;
 }
 fflush(nullptr);_exit(0);
 }catch(const std::exception&e){fprintf(stderr,"fixture %d %s\n",i,e.what());_exit(1);}
}
return 0;
}
