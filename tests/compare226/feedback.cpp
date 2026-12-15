#include <map>
// Command packets, indexed artwork and the replay viewer using supplied stock game data.
#define main other_trigger_fixture_main
#include "native_ums_triggers89.cpp"
#undef main

static void choose(std::initializer_list<unit_t*> units) {
    g_ui->current_selection_clear();
    for (auto* u : units) g_ui->current_selection_add(u);
    g_ui->outgoing.clear();
    g_ui->rescue_flashes.clear();
    g_ui->fog_flashes223.clear();
    g_ui->marker_start = -1;
}
static std::vector<uint8_t> last_packet() {
    const auto& bytes=g_ui->outgoing;
    std::vector<uint8_t> packet;
    for (size_t i=0;i<bytes.size();) {
        check(i+2<=bytes.size(),"Short command header");
        size_t n=bytes[i]+256*bytes[i+1]; i+=2;
        check(i+n<=bytes.size(),"Short command");
        packet.assign(bytes.begin()+i,bytes.begin()+i+n); i+=n;
    }
    return packet;
}
static int active_sound(){
 const ui_functions::sound_channel* best=nullptr;
 for(auto& c:g_ui->sound_channels)if(c.playing&&native_sound::is_playing(&c-g_ui->sound_channels.data())&&(!best||c.serial>best->serial))best=&c;
 return best?int(best->sound_type->id):-1;
}
static void silence(){
 for(size_t i=0;i<g_ui->sound_channels.size();++i){native_sound::stop(i);g_ui->sound_channels[i].playing=false;}
 std::fill(g_ui->last_played_sound.begin(),g_ui->last_played_sound.end(),decltype(g_ui->last_played_sound)::value_type{});
}
int main(int argc,char** argv)try{
    std::string p=argv[1];open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");setup();
    auto& g=*g_campaign;g.st.alliances[0][1]=0;g.st.alliances[1][0]=0;g.sound_flags223=7;g.set_volume(100);
    for(int i=0;i<44;++i){g.st.tech_researched[0][TechTypes(i)]=true;g.st.game->tech_available[0][TechTypes(i)]=true;}
    std::map<int,unit_t*> actors,targets;
    for(int i:{0,1,2,5,7,9,11,12,34,45,46,63,67,71,60,69})actors[i]=make(U(i),0,{745,820});
    for(int i:{0,1,2,8,12,106,109,110,131,176,188}){targets[i]=make(U(i),i>=176?11:1,{1110,792});targets[i]->sprite->visibility_flags=255;}
    auto click=[&](int a,int t,int o,int energy=200) {
        auto* u=actors.at(a);auto* target=targets.at(t);
        choose({u});silence();g.error_text.clear();g.screen_pos=(target->position+u->position)/2-xy(320,220);
        check(g.select_get_unit_at(target->position)==target,"click proxy");
        g.pending_spell_order=Orders(o);g.pending_spell_unit=true;u->energy=fp8::integer(energy);
        g.start_target(o==94?g.T_LOAD:o==8?g.T_ATTACK:o==79?g.T_GATHER:g.T_SPELL);
        g.issue_target(target->position);auto pkt=last_packet();
        int actual=pkt.empty()?-1:pkt[0]==204?pkt[11]:pkt[0]==21?pkt[9]:pkt[0]+300;
        int snd=active_sound();
        printf("actor=%d target=%d order=%d energy=%d hp=%d packet=%d sound=%d flash=%zu circle=%d message=%s\n",a,t,o,energy,int(target->hp.raw_value/256),actual,snd,g.rescue_flashes.size(),int(g.marker_start>=0),g.error_text.c_str());
    };
    click(0,8,8);click(2,8,8);click(5,8,8);click(0,176,8);click(34,0,177);click(34,2,177);click(45,0,27);click(45,106,27);
    targets.at(106)->hp=fp8::integer(300);click(45,106,27);click(11,0,94);
    targets.at(0)->owner=0;click(11,0,94);click(63,0,182);targets.at(0)->owner=1;
    click(63,0,184);click(63,0,184,0);click(46,0,145);click(45,109,120);click(1,0,115);click(1,2,115,0);
    click(7,188,79);
    for(int i : {864,865,866,870,876,877,878,879,881,884,885,886,890,892,894,896,897,900,902,1325,1327,1330})printf("label %d %s\n",i,g.stat_name(i-1));
    targets.at(0)->owner=0; click(34,0,177);targets.at(0)->owner=1;
    g.u_set_status_flag(targets.at(0),unit_t::status_flag_invincible);targets.at(0)->stasis_timer=60;
    click(0,0,8);click(9,0,141);click(9,0,143);click(63,0,184);
    targets.at(0)->stasis_timer=0;g.u_unset_status_flag(targets.at(0),unit_t::status_flag_invincible);
    click(9,176,141);click(9,106,141,0);
    click(63,106,184,0);click(63,106,184,200);
    click(45,8,121);
    targets.at(110)->owner=0;g.u_unset_status_flag(targets.at(110),unit_t::status_flag_completed);click(7,110,79);
    g.poll_events();g.screen_pos={0,0};g.alerts.clear();
    auto* m=actors.at(0);m->sprite->visibility_flags=1;
    auto id=g.get_unit_id(m).raw_value;
    auto base=g.tick_origin225;
    auto show=[&](int n){
        g.advance_alerts225(base+std::chrono::milliseconds(n*100));
        auto area=g.get_minimap_bitmap_area();auto r=g.minimap_footprint225(m->unit_type,m->sprite->position,area);
        std::array<uint8_t,16384> buf{};g.draw_minimap_pixels(buf.data(),128,area,false);
        printf("dot tick=%d pixel=%u own=%u regular=%d warned=%d\n",n,buf[r.from.y*128+r.from.x],g.tileset_img.own_minimap_color,int(g.minimap_blinks223.count(id)),int(g.warned_dot225.count(id)));};
    g.fog_player=0;g.st.players[0].color=0;g.event_tick=0;g.alert_cooldown=30;g.add_alert(m);for(int i=0;i<=40;++i)show(i);
    for (int mode : {0,1}) {
        g.event_tick=0;g.alerts.clear();g.alert_cooldown=0;g.regional_warning_until223.clear();
        if(mode==0)g.add_alert(m);else g.unit_notice224(m,275);
        auto area=g.get_minimap_bitmap_area();auto r=g.minimap_footprint225(m->unit_type,m->sprite->position,area);
        for(auto& sweep:g.alerts)sweep.pos={140,130};base=g.tick_origin225;
        for(int n=0;n<10;n++) {
            g.advance_alerts225(base+std::chrono::milliseconds(n*100));
            std::array<uint8_t,16384> buf{};g.draw_minimap_pixels(buf.data(),128,area,false);
            printf("blink mode=%d tick=%d pixel=%u own=%u\n",mode,n,buf[r.from.y*128+r.from.x],g.tileset_img.own_minimap_color);
        }
    }
    g.alert_cooldown=30;g.add_alert(m);m->sprite->visibility_flags=0; base=g.tick_origin225;
    for(int n=1;n<=25;n++){
        g.advance_alerts225(base+std::chrono::milliseconds(n*100));
        auto area=g.get_minimap_bitmap_area();std::array<uint8_t,16384> buf{};g.draw_minimap_pixels(buf.data(),128,area,false);
    }
    printf("hidden after 25 redraws remaining=%d\n",int(g.minimap_blinks223.count(id))?g.minimap_blinks223[id]-g.event_tick:0);
    for (int kind:{11,69}){
       auto* ship=actors.at(kind);
       auto* passenger=targets.at(0);
       passenger->owner=1;click(kind,0,94);
       passenger->owner=0;
       for(int count=0;count<=8;count++){
          if(count)g.unit_load_target(ship,make(U::Terran_Marine,0,{880,1360}));
          if(count<7)continue;
          printf("cargo %d free=%d\n",kind,int(g.unit_space_left(ship)));
          click(kind,0,94);
          int packet=last_packet().empty()?-1:last_packet().at(0)==204?94:500;
          printf("t %d %d 94 7 0 0 %d %d 200 %d %d %d %d 0\n",count==7?13:14,kind,int(passenger->status_flags),int(passenger->hp.raw_value),packet,g.error_text==g.stat_name(890)?891:-1,int(last_packet().size()),int(ship->status_flags));
       }
    }
    close_game();return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
