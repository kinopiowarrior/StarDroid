// Exercise the normal Android command/event paths with caller-owned original archives.
#define main existing_selection_checks
#include "native_selection_voice148.cpp"
#undef main

int main(int argc,char** argv) {
 try {
    need(argc==5,"Expected StarDat, BrooDat, patch_rt and a melee map");
    for(int i=1;i<=4;++i)open_archive(i-1,argv[i]);
    int races[8]={2,1,1,1,1,1,1,1},slots[8]={1,2};
    configured_init(640,480,0,races,slots,0,true,false,false,nullptr,false,false,true);
    auto& g=*g_ui;g.my_race=race_t::protoss;g.screen_pos={0,0};g.fog_player=-1;g.events_seeded=true;
    auto unit=[&](U t,int x,int y){return g.create_initial_unit(g.get_unit_type(t),{x,y},0);};
    auto* m=unit(U::Terran_Marine,600,200);auto* f=unit(U::Terran_Firebat,640,300);
    auto heard=[&](int id,int pan,int level){
        for(size_t i=0;i<g.sound_channels.size();++i) {
            auto& c=g.sound_channels[i];
            if(c.playing && c.sound_type && int(c.sound_type->id)==id && native_sound::is_playing(i)
                && naudio::voices[i].pan==pan && c.volume==level)return true;
        }
        return false;
    };
    begin();g.current_selection_add(m);g.on_selection(false);
    need(heard(active_sound(),300,99),"Selection lost battlefield pan");
    begin();g.play_order_ack(m);need(heard(active_sound(),300,99),"Order lost battlefield pan");
    begin();g.unit_ready223(m,275);g.unit_ready223(f,295);
    need(heard(275,300,99) && heard(295,300,99),"Different ready announcements did not overlap");
    begin();g.sound_flags223=0;g.unit_ready223(m,275);
    need(active_sound()<0 && g.production_portrait()==int(U::Terran_Marine),"Ready portrait lost when its sound was disabled");
    g.play_order_ack(m);need(active_sound()<0,"Unit responses switch ignored");
    g.sound_flags223=7;g.current_selection_add(m);g.set_volume(0);g.on_selection(false);
    g.set_volume(100);g.on_selection(false);need(active_sound()<0,"Failed selection bypassed debounce");
    begin();g.ack_count=4;g.ack_unit=g.get_unit_id(m);g.campaign_speech_muted=true;g.play_order_ack(m);
    need(g.ack_count==4,"Muted order reset annoyed sequence");g.campaign_speech_muted=false;
    g.set_volume(100);g.fog_player=0;m->sprite->visibility_flags=0;
    need(g.sound_audible(m,m->sprite->position),"Owned live unit visibility exception missing");
    g.playback100.active=true;need(!g.sound_audible(m,m->sprite->position),"Owned hidden replay unit leaked");
    g.playback100.active=false;g.fog_player=-1;
    g.on_units_rescued(1,0,race_t::terran,m);need(heard(34,300,99),"Captured unit supplied rescue race or wrong pan");
    silence();g.campaign_speech_muted=true;g.on_units_rescued(1,0,race_t::terran,m);
    need(heard(34,300,19),"Rescue mute attenuation");silence();
    g.on_technology_complete(m,false);g.on_technology_complete(m,true);
    need(heard(124,0,19) && heard(132,0,19) && g.production_portrait()==int(U::Terran_Marine),"Overlapping muted technology notices/portrait");
    g.campaign_speech_muted=false;
    need(g.err_sound(g.E_MINERALS,m->unit_type)==149 && g.err_sound(g.E_GAS,m->unit_type)==152,"Foreign producer resource advisor");
    auto* base=unit(U::Terran_Barracks,1200,900);auto* second=unit(U::Terran_Barracks,1900,900);
    auto* near=unit(U::Terran_Marine,1450,900);
    g.alerts.clear();g.alert_cooldown=0;g.regional_warning_until223.clear();silence();
    g.st.alliances[0][1]=true;g.on_combat_damage(base,1);
    need(heard(119,0,99) && g.alert_cooldown==100 && g.production_portrait()==int(U::Terran_Barracks),"Attack listener race/grounded warning/portrait");
    g.advance_alerts225(g.tick_origin225+std::chrono::milliseconds(10100));
    silence();g.on_combat_damage(near,1);need(active_sound()<0,"Nearby attack cooldown absent");
    g.on_combat_damage(second,1);need(heard(119,0,99),"Second distant off-screen warning lost");
    begin();g.current_selection_add(m);g.play_unit_ack(m,289,289);
    need(g.portrait_duration223(289)==1000,"1546ms Marine recording did not schedule a 1000ms talk animation");
    need(openbw_portrait_talking()!=0,"Selection did not talk after a successful voice");
    g.selection_talking_until223=std::chrono::steady_clock::now()-std::chrono::milliseconds(1);
    need(openbw_portrait_talking()==0 && active_sound()==289,"Talk animation followed the longer audio instead of the timer");
    begin();g.current_selection_add(m);g.play_unit_ack(m,287,287);
    need(g.loaded_sounds[287]->length_ms==721 && g.portrait_duration223(287)==1000,"Short Marine recording did not get one-second callback");
    std::vector<int16_t> tail(1600);naudio::mix(tail.data(),800,1000);
    g.selection_talking_until223-=std::chrono::milliseconds(800);
    need(active_sound()<0 && openbw_portrait_talking(),"A drained 721ms WAV cut off its portrait before 1,000ms");
    g.selection_talking_until223-=std::chrono::milliseconds(201);
    need(!openbw_portrait_talking(),"Short line's portrait exceeded its independent callback");
    g.alert_cooldown=0;g.regional_warning_until223.clear();g.screen_pos={0,0};g.view_width=640;g.view_height=480;
    m->sprite->position={704,100};silence();g.on_combat_damage(m,1);
    need(g.alert_cooldown==0 && active_sound()<0,"Two-tile margin announced an on-screen fight");
    m->sprite->position={736,100};g.on_combat_damage(m,1);need(heard(122,0,99),"Offscreen forces warning missing");
    auto* queen=unit(U::Zerg_Queen,980,960);
    auto* hq=g.create_initial_unit(g.get_unit_type(U::Terran_Command_Center),{1152,960},1);
    hq->hp=fp8::integer(300);g.poll_events();g.set_unit_order(hq,g.get_order_type(Orders::InfestedCommandCenter),queen);
    hq->order_state=2;hq->remaining_build_time=0;g.ready_notifications=0;
    g.order_InfestedCommandCenter(hq);g.poll_events();
    need(hq->owner==0 && hq->unit_type->id==U::Zerg_Infested_Command_Center && g.ready_notifications==0,"Infestation emitted a production announcement");
    for(auto type:{U::Zerg_Ultralisk,U::Hero_Torrasque}){
        auto* u=unit(type,700,700);std::set<int> ids;for(int i=0;i<40;++i){begin();g.play_unit_ack(u,886,883);ids.insert(active_sound());}
        need(ids==std::set<int>({886,887}),"Reversed selection range");
    }
    std::cout<<"PASS "<<checks<<" stock-data checks for replay fog, original pan, announcements, alerts, portraits, switches and selection\n";
 }catch(const std::exception& ex){std::cerr<<ex.what()<<'\n';return 1;}
}
