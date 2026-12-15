// Verify the Android event paths and PCM mixer with caller-owned original MPQs.
#define main previous_selection_checks
#include "native_selection_voice148.cpp"
#undef main

static unit_t* spawn(U type,xy pos) {
    auto* u=g_ui->create_initial_unit(g_ui->get_unit_type(type),pos,0);
    need(u && u->sprite,"Unit fixture failed");
    return u;
}

static bool heard(int sound,int pan,int level) {
    for(size_t i=0;i<g_ui->sound_channels.size();++i){
        auto& c=g_ui->sound_channels[i];
        if(c.playing && c.sound_type && int(c.sound_type->id)==sound && native_sound::is_playing(i)
            && c.volume==level && naudio::voices[i].pan==pan)return true;
    }
    return false;
}

static void selection() {
    auto& g=*g_ui;
    auto* a=spawn(U::Terran_Marine,{600,200});
    auto* b=spawn(U::Terran_Marine,{680,320});
    auto click=[&](unit_t* first,unit_t* second=nullptr){
        silence();g.last_selection_ack-=std::chrono::seconds(1);
        g.current_selection_clear();g.current_selection_add(first);
        if(second)g.current_selection_add(second);
        g.on_selection(false);
    };
    begin();click(a);
    silence();g.event_tick+=100;g.on_selection(false);
    need(active_sound()<0,"#343 rapid renders bypassed debounce");
    a->maelstrom_timer=30;g.u_set_status_flag(a,unit_t::status_flag_disabled);click(a);
    need(active_sound()==15 && g.selection_speaker223==g.get_unit_id(a) &&
        g.selection_talking_until223>std::chrono::steady_clock::now(),"#364 disabled response and talking portrait");
    a->maelstrom_timer=0;g.u_unset_status_flag(a,unit_t::status_flag_disabled);
    begin();for(int i=0;i<5;++i)click(a,b);
    need(active_sound()==280,"#257 same-squad fifth click missed its annoyed line");
    begin();for(int i=0;i<4;++i)click(a);
    g.campaign_speech_muted=true;click(b);
    need(active_sound()<0 && g.ack_unit==g.get_unit_id(a) && g.ack_count==4,"#258 mute changed speaker");
    g.campaign_speech_muted=false;click(a);need(active_sound()==280,"#258 mute lost annoyed sequence");
    g.sound_flags223 &= ~2;g.play_order_ack(a);g.sound_flags223 |= 2;click(a);
    need(normal(active_sound(),a),"#259 preference-off order retained annoyed progress");
    begin();g.sound_flags223 &= ~2;click(a);g.sound_flags223 |= 2;g.on_selection(false);
    need(active_sound()<0,"#260 preference toggle skipped selection debounce");
    g.last_selection_ack-=std::chrono::seconds(1);g.on_selection(false);need(normal(active_sound(),a),"Selection debounce did not expire");

    silence();set_audio_state(false,1,1);g.play_unit_ack(a,289,289);
    int ch=-1;for(size_t i=0;i<g.sound_channels.size();++i)if(native_sound::is_playing(i))ch=int(i);
    need(ch>=0,"#261 no voice to measure");
    auto sample=[&](){std::array<int16_t,2048> pcm{};naudio::voices[ch].position=1500;naudio::mix(pcm.data(),1024,22050);return pcm;};
    auto full=sample();need(std::any_of(full.begin(),full.end(),[](int16_t n){return n!=0;}),"#261 silent fixture");
    set_audio_state(false,.25f,1);need(full==sample(),"#261 slider changed existing PCM");
    set_audio_state(false,0,1);need(full==sample(),"#261 zero slider killed existing speech");
    silence();g.play_unit_ack(a,289,289);need(active_sound()<0,"Zero Effects admitted new speech");
    set_audio_state(false,.25f,1);g.play_unit_ack(a,289,289);
    need(active_sound()==289 && full!=sample(),"#261 new effect missed new volume");
    set_audio_state(false,1,1);silence();
}

static void construction() {
    auto& g=*g_ui;
    auto* scv=spawn(U::Terran_SCV,{600,160});
    auto* barracks=g.create_unit(g.get_unit_type(U::Terran_Barracks),{760,160},0);
    auto* factory=spawn(U::Terran_Factory,{600,360});
    auto* shop=g.create_unit(g.get_unit_type(U::Terran_Machine_Shop),{760,390},0);
    auto* pool=g.create_unit(g.get_unit_type(U::Zerg_Spawning_Pool),{280,360},0);
    need(barracks && shop && pool,"Incomplete structure fixture");
    g.poll_events();g.campaign_speech_muted=true;
    auto check=[&](unit_t* speaker,int sound){
        need(heard(sound,g.battlefield_sound_pan(speaker->sprite->position.x),19),"#262 construction announcement muted");
        need(g.production_portrait()==int(speaker->unit_type->id) && g.last_event_pos==speaker->sprite->position,"#286 wrong construction portrait or event location");
    };
    silence();scv->order_target.unit=barracks;scv->order_state=5;barracks->remaining_build_time=0;
    g.order_ConstructingBuilding(scv);check(scv,136);
    silence();factory->current_build_unit=shop;shop->remaining_build_time=0;
    g.secondary_order_BuildAddon(factory);check(factory,126);
    silence();pool->order_state=5;pool->remaining_build_time=0;
    g.order_IncompleteMorphing(pool);check(pool,135);
    need(pool->order_state==6 && !g.u_completed(pool),"#270 Zerg announcement must occur before final animation signal");
    int count=g.ready_notifications;pool->order_signal|=4;g.order_IncompleteMorphing(pool);g.poll_events();
    need(g.u_completed(pool) && g.ready_notifications==count,"#270 Zerg completion sounded twice");
    silence();g.unit_ready223(scv,scv->unit_type->ready_sound);
    need(active_sound()<0,"Muted trained unit played a ready voice");
    g.on_addon_order_accepted(factory,shop->unit_type);
    need(heard(5,0,19),"#263 muted add-on confirmation missing");
    g.campaign_speech_muted=false;
    for(bool upgrade:{false,true}){
        g.alerts.clear();g.have_last_event=false;g.notice_dot_until224.clear();silence();
        g.on_technology_complete(factory,upgrade);
        need(heard(upgrade?132:124,0,99) && g.alerts.size()==1 && g.alerts.front().pos==factory->sprite->position
            && g.last_event_pos==factory->sprite->position && g.have_last_event
            && g.notice_dot_until224[g.get_unit_id(factory).raw_value]==g.event_tick+8,"#287 research/upgrade event missing");
    }
    // Inspect the same indexed minimap buffer Android uploads. The location
    // sweep and the unit dot use separate graphics and have separate lifetimes.
    const auto area=g.get_minimap_bitmap_area();
    factory->sprite->visibility_flags=1;
    const auto origin=factory->sprite->position-factory->unit_type->placement_size/2;
    const int x=area.from.x+int(int64_t(origin.x)*(area.to.x-area.from.x)/g.game_st.map_width);
    const int y=area.from.y+int(int64_t(origin.y)*(area.to.y-area.from.y)/g.game_st.map_height);
    auto dot=[&](){
        std::array<uint8_t,128*128> pixels{};
        g.draw_minimap_pixels(pixels.data(),128,area,false);
        return pixels.at(128*y+x);
    };
    const int frame=g.event_tick;
    g.event_tick=(frame&~3)+2;
    need(dot()==17,"#287 completion index");
    ++g.event_tick;
    need(dot()==17,"#411 completion held for two sweep ticks");
    ++g.event_tick;
    auto regular=dot();g.notice_dot_until224.erase(g.get_unit_id(factory).raw_value);
    need(dot()==regular,"#287 completion dot did not alternate with the normal unit color");
    g.event_tick=frame;
    silence();g.on_landing_interrupted(factory);
    need(heard(145,300,99) && g.production_portrait()==int(U::Terran_Factory),"#264 interrupted landing");
    auto* probe=spawn(U::Protoss_Probe,{600,450});
    for(auto* worker:{scv,probe}){
        g.current_selection_clear();g.current_selection_add(worker);g.clear_pending();silence();
        g.raise_placement_error(855);
        need(heard(g.placement_error_sound(855),300,99) && g.production_portrait()==int(worker->unit_type->id),"#264 invalid placement source/portrait");
    }
}

static void late_placement() {
    auto& g=*g_ui;
    for(auto& tile:g.st.tiles){tile.explored=0;tile.visible=0;}
    struct Case {U builder,building;Orders order;};
    Case cases[]={{U::Terran_Factory,U::Terran_Machine_Shop,Orders::PlaceAddon},
        {U::Terran_SCV,U::Terran_Barracks,Orders::PlaceBuilding},
        {U::Protoss_Probe,U::Protoss_Pylon,Orders::PlaceProtossBuilding},
        {U::Zerg_Drone,U::Zerg_Hatchery,Orders::DroneBuild}};
    int index=0;
    for(const auto& c:cases){
        const xy pos={640+(index%2)*400,1200+(index/2)*250};++index;
        const auto* type=g.get_unit_type(c.building);
        for(bool blocked:{false,true}){
            auto* builder=spawn(c.builder,pos+xy(0,blocked?150:0));
            silence();
            g.st.current_minerals[0]=blocked?10000:0;g.st.current_gas[0]=10000;
            g.set_unit_order(builder,g.get_order_type(c.order),builder->sprite->position);
            builder->move_target.pos=builder->sprite->position;
            builder->order_state=c.order==Orders::PlaceProtossBuilding?2:1;
            if(c.order==Orders::PlaceAddon)builder->building.addon_build_type=type;
            else {builder->build_queue.clear();builder->build_queue.push_back(type);}
            if(blocked){
                xy site=builder->sprite->position;
                if(c.order==Orders::PlaceAddon)site+=type->addon_position+(type->placement_size-builder->unit_type->placement_size)/2;
                auto &t=g.st.tiles[g.tile_index(site)];
                t.flags=(t.flags & ~tile_t::flag_unk4) | tile_t::flag_unbuildable;
            }
            const int seq=g.error_seq;
            switch(c.order){
            case Orders::PlaceAddon:g.order_PlaceAddon(builder);break;
            case Orders::PlaceBuilding:g.order_PlaceBuilding(builder);break;
            case Orders::PlaceProtossBuilding:g.order_PlaceProtossBuilding(builder);break;
            default:g.order_DroneBuild(builder);
            }
            if(g.error_seq!=seq+1)std::cerr<<"builder "<<int(c.builder)<<" blocked "<<blocked<<" seq "<<seq<<"=>"<<g.error_seq<<" sound "<<active_sound()<<" state "<<int(builder->order_state)<<'\n';
            need(g.error_seq==seq+1,"#268/#269 delayed placement produced wrong number of notices");
            if(blocked)need(active_sound()==162+int(g.unit_race(builder)) && g.production_portrait()==int(c.builder),"#268 blocked site lost worker or parent feedback");
            else need(active_sound()==g.err_sound(g.E_MINERALS),"#269 delayed shortfall used wrong advisor");
        }
    }
    auto* factory=spawn(U::Terran_Factory,{1320,420});const auto* type=g.get_unit_type(U::Terran_Machine_Shop);
    silence();g.st.current_minerals[0]=10000;g.st.current_gas[0]=0;
    g.set_unit_order(factory,g.get_order_type(Orders::PlaceAddon),factory->position);
    factory->order_state=1;factory->building.addon_build_type=type;factory->move_target.pos=factory->position;
    g.order_PlaceAddon(factory);need(active_sound()==g.err_sound(g.E_GAS),"#269 late gas failure lost listener advisor");
}

static void campaign() {
    auto& g=*g_campaign;
    auto* a=spawn(U::Terran_Marine,{600,200});
    g.poll_events();g.alerts.clear();g.have_last_event=false;
    g.st.locations.clear();g.st.locations.push_back({g.square_at(a->sprite->position,16),0});
    trigger::action action{};action.type=7;action.location=1;action.extra_n=int(U::Terran_Marine);
    action.time_n=12000;g.on_scenario_action(0,action);
    need(g.transmission_focus224() && g.have_last_event && g.last_event_pos==a->sprite->position,"#288 transmission did not establish focus");
    size_t alerts=g.alerts.size();auto* b=spawn(U::Terran_Firebat,{1100,720});silence();g.poll_events();
    need(heard(b->unit_type->ready_sound,g.battlefield_sound_pan(b->sprite->position.x),99) &&
        g.alerts.size()==alerts && g.last_event_pos==a->sprite->position &&
        !g.notice_dot_until224.count(g.get_unit_id(b).raw_value),"#288 ready unit stole transmission focus or lost its sound");
    auto save=save_game();restore_game(save);need(g_ui->transmission_focus224(),"#288 lost active dialogue focus in save/load");
    auto& restored=*g_campaign;restored.on_cinematic_skip111(0);need(!restored.transmission_focus224(),"Skipped dialogue retained focus");
    auto* c=spawn(U::Terran_Firebat,{900,840});silence();restored.poll_events();
    need(restored.last_event_pos==c->position && restored.notice_dot_until224.count(restored.get_unit_id(c).raw_value),"Normal ready event did not restore focus");
    restored.st.locations[0].area=restored.square_at({1450,850},16);
    action={};action.type=44;action.location=1;action.extra_n=int(U::Terran_Marine);action.group_n=0;action.num_n=1;
    int before=restored.st.unit_counts[0][U::Terran_Marine];
    int count=restored.ready_notifications;alerts=restored.alerts.size();silence();restored.scenario_create_units223(0,action);restored.poll_events();
    need(restored.st.unit_counts[0][U::Terran_Marine]==before+1 && restored.ready_notifications==count &&
        restored.alerts.size()==alerts && active_sound()<0,"#273 trigger creation announced production");
    auto* p=spawn(U::Protoss_Pylon,{500,900});restored.playback100.active=true;restored.fog_player=-1;restored.center_on(p->position);
    silence();p->sprite->visibility_flags=0;restored.play_sound(529,p->sprite->position,p,false);
    need(active_sound()<0 && restored.sound_audible(nullptr,p->position),"#272 unseen replay sprite leaked audio, or map position was blocked");
    p->sprite->visibility_flags=0x80;restored.play_sound(529,p->sprite->position,p,false);
    need(active_sound()==529,"#272 visible replay source silenced");
    native_replay::active=true;
    for(bool changing_view:{true,false}){
        restored.unit_notice224(p,529);
        restored.transmission_focus_until224=std::chrono::steady_clock::now()+std::chrono::seconds(10);
        need(!restored.notice_dot_until224.empty(),"Replay focus fixture did not create a dot");
        if(changing_view)native_replay::set_view(0);else native_replay::clear_seek_presentation();
        need(restored.notice_dot_until224.empty() && !restored.transmission_focus224(),
            "Old listener's completion or transmission focus survived replay view/seek");
    }
    native_replay::set_view(-1);native_replay::active=false;restored.center_on(p->position);
    restored.st.game->retail_parity224=false;p->sprite->visibility_flags=0;silence();
    restored.play_sound(529,p->sprite->position,p,false);
    need(active_sound()==529,"Pre-224 replay lost its historical reveal-map policy");

}

static void multiplayer_focus(){
    close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
    net_init(640,480,0,1,1,true);
    auto* speaker=spawn(U::Terran_Marine,{600,200});
    g_ui->unit_notice224(speaker,275);
    g_ui->transmission_focus_until224=std::chrono::steady_clock::now()+std::chrono::seconds(30);
    auto snapshot=net_save();
    net_restore(snapshot);
    need(g_ui->transmission_focus224() && !g_ui->notice_dot_until224.empty(),
        "Host lost its own saved notice and transmission");
    net_init(640,480,1,1,1,true);net_restore(snapshot);
    need(g_ui->my_player==1 && !g_ui->transmission_focus224() && g_ui->notice_dot_until224.empty(),
        "Guest inherited the host's notice or transmission focus");
}

int main(int argc,char** argv){
    try{
        need(argc==5,"Expected StarDat, BrooDat, patch_rt and an empty map");
        for(int i=1;i<=4;++i)open_archive(i-1,argv[i]);
        int races[8]={2,1,1,1,1,1,1,1},slots[8]={1,2};
        configured_init(640,480,0,races,slots,0,true,false,false,nullptr,false,false,true);
        g_ui->my_race=race_t::protoss;g_ui->screen_pos={0,0};g_ui->fog_player=-1;
        selection();construction();late_placement();
        configured_init(640,480,0,races,slots,0,true,false,false,nullptr,false,false,true);
        g_ui->my_race=race_t::protoss;g_ui->screen_pos={0,0};g_ui->fog_player=-1;
        campaign();multiplayer_focus();
        std::cout<<"PASS "<<checks<<" checks for selection/mixer, construction failures and completion, replay visibility and campaign event focus\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
