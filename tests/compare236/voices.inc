#include <sys/wait.h>
#include <unistd.h>
static int voices236(int argc,char**argv){
#include "init.inc"
g.my_player=0;g.fog_player=-1;g.set_volume(100);
auto sound=[&]{
 for(int j=0;j<int(g.sound_channels.size());j++)if(g.sound_channels[j].playing&&native_sound::is_playing(j))return int(g.sound_channels[j].sound_type->id);
 return -1;
};
fflush(nullptr);int i;
while(std::cin>>i){
 pid_t id=fork();if(id<0)return 2;
 if(id){int rc;waitpid(id,&rc,0);if(rc)fprintf(stderr,"skip %d (status %d)\n",i,rc);continue;}
 try{
 auto*m=make(U(i),0,{1024,1024});
 check(int(m->unit_type->id)==i&&g.u_completed(m),"real type");
 for(int order:{0,1})for(int count:{0,4})for(int masked:{0,1,2}){
    if(order&&(count||i>=106))continue;
    if(count&&(masked||i>=106))continue;
    for(int j=0;j<int(g.sound_channels.size());j++){native_sound::stop(j);g.sound_channels[j].playing=false;}
    std::fill(g.last_played_sound.begin(),g.last_played_sound.end(),decltype(g.last_played_sound)::value_type{});
    g.current_selection_clear();g.current_selection_add(m);g.ack_unit=g.get_unit_id(m);g.ack_count=count;
    g.selection_speaker223={};g.selection_talking_until223={};g.sound_rotation=0x739ad25bu;g.previous_ack_sound=-1;
    int mutedCue=-1;
    for(int k=0;k<=masked;k++){
     g.sound_flags223=k<masked?(i>=106?3:5):7;g.last_selection_ack={};
     if(order)g.play_order_ack(m);else g.on_selection(false);
     if(k<masked)mutedCue=sound();
    }
    printf("f %d %d %d %d %d %d %d %u %d %d %d\n",i,order,count,masked,sound(),openbw_portrait_talking(),g.ack_count,unsigned(g.sound_rotation),int(g.primary_selected()==m),mutedCue,g.unit_portrait(U(i)));
 }
 fflush(nullptr);_exit(0);
 }catch(const std::exception&e){fprintf(stderr,"fixture %d %s\n",i,e.what());_exit(1);}
}
return 0;
}
