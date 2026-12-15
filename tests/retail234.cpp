// Visible cloak transitions, death cleanup and the standalone WarpIn order.
#define main other_trigger_fixture_main
#include "native_ums_triggers89.cpp"
#undef main
using O=Orders;

static void clear234() {
    auto& g=*g_campaign;
    for(size_t i=0;i<g.sound_channels.size();++i) {native_sound::stop(i);g.sound_channels[i].playing=false;}
    std::fill(g.last_played_sound.begin(),g.last_played_sound.end(),decltype(g.last_played_sound)::value_type{});
    g.have_last_event=false;g.notice_portrait_until223={};g.alerts.clear();g.notice_dot_until224.clear();
}
static int playing234() {
    for(size_t i=0;i<g_ui->sound_channels.size();++i) {
        auto& c=g_ui->sound_channels[i];
        if(c.playing && native_sound::is_playing(i))return int(c.sound_type->id);
    }
    return -1;
}

static void transitions234(bool dump){
    setup();auto& g=*g_campaign;
    auto* u=make(U::Terran_Ghost,0,home()+xy(128,64));
    auto* im=u->sprite->main_image;
    auto* original=im->image_type;
    auto type=*original;
    im->image_type=&type;
    g.screen_pos=u->sprite->position-xy(320,200);
    auto* script=g.iscript_unit;auto* moving=g.iscript_flingy;
    g.iscript_unit=u;g.iscript_flingy=u;
    for(int action:{0,1})for(int m=0;m<=17;m++)for(int always:{0,1})for(int hidden:{0,1}){
        clear234();
        u->secondary_order_timer=0;
        g.u_set_status_flag(u,unit_t::status_flag_requires_detector,action);
        g.u_set_status_flag(u,unit_t::status_flag_cloaked,action);
        im->flags=hidden*64;
        im->modifier=m;im->modifier_data1=0;im->modifier_data2=0;
        type.always_visible=always;
        if(!action)g.cloak_unit(u);else g.decloak_unit(u);
        check(playing234()==273+action,"Cloak sound");
        check(bool(im->flags & image_t::flag_hidden)==(always?bool(hidden):!action),"Cloak affected independent image visibility");
        if(dump)std::cout<<"FX "<<action<<" "<<m<<" "<<always<<" "<<hidden<<" "<<playing234();
        for(int tick=0;tick<=40;++tick) {
            if(tick){
                im->flags &= ~image_t::flag_redraw;
                if(im->modifier==2 || im->modifier==5)g.image_update_cloak(im);
                else if(im->modifier==4 || im->modifier==7)g.image_update_decloak(im);
            }
            if(dump)std::cout<<" "<<im->modifier<<","<<((im->flags>>6)&1)<<","<<im->modifier_data1<<","<<im->modifier_data2<<","<<
                ((u->status_flags>>8)&3)<<","<<int(u->secondary_order_timer)<<","<<(im->flags&1);
            check(im->modifier_data1>=0 && im->modifier_data1<=255,"Cloak phase must be a byte");
            if(!action && m==0){
                check(im->modifier==(tick<32?2:3),"Cloak duration");
                if(tick<=32)check(bool(im->flags&1)==(tick%4==0),"Cloak dirty frame");
            }
            if(action && m==3){
                check(im->modifier==(tick<36?4:0),"Decloak duration");
                if(tick<=36)check(bool(im->flags&1)==(tick%4==0),"Decloak dirty frame");
                else check(im->modifier_data1==255,"Terminal decloak frame");
            }
        }
        if(dump)std::cout<<"\n";
    }
    im->image_type=original;
    im->iscript_state.animation=iscript_anims::Death;
    for(int edge:{48,62,63}) {
        im->modifier=17;im->modifier_data1=edge;im->modifier_data2=2;
        u->order_signal=4;
        if(dump)std::cout<<"WARPFX "<<edge;
        for(int frame=1;frame<=54;++frame) {
            im->flags&=~image_t::flag_redraw;
            g.image_update_warpin(im);
            if(dump)std::cout<<" "<<im->modifier_data1<<","<<im->modifier_data2<<","<<(im->flags&1)<<","<<int(u->order_signal);
            check((im->flags&1)==(frame%3==0),"Warp dirty frame");
            check(int(u->order_signal)==(frame>=(64-edge)*3?5:4),"Warp completion signal");
        }
        if(dump)std::cout<<"\n";
    }
    g.iscript_unit=script;g.iscript_flingy=moving;
}
static void warp234(bool dump){
    setup();auto& g=*g_campaign;
    auto* u=make(U::Terran_Marine,0,home()+xy(64,64));
    auto* saved=u->unit_type;auto test=*saved;u->unit_type=&test;
    auto* script=g.iscript_unit;auto* moving=g.iscript_flingy;g.iscript_unit=u;g.iscript_flingy=u;
    for(int t=0;t<228;t++) {
        auto* ut=g.get_unit_type(U(t));
        if(dump)std::cout<<"DAT "<<t<<" "<<ut->flags<<"\n";
        test.flags=unit_type_t::flags_t((saved->flags&~unit_type_t::flag_initially_cloaked)|(ut->flags&unit_type_t::flag_initially_cloaked));
        for(int stage:{0,1,2})for(int signal:{0,1,2,3}){
            g.u_unset_status_flag(u,unit_t::status_flag_requires_detector);
            g.u_unset_status_flag(u,unit_t::status_flag_cloaked);
            g.u_unset_status_flag(u,unit_t::status_flag_order_not_interruptible);
            g.u_unset_status_flag(u,unit_t::status_flag_iscript_nobrk);
            check(u->order_queue.empty(),"Independent warp fixture still has an order");
            g.set_unit_order(u,g.get_order_type(O::WarpIn),u->sprite->position);
            u->order_state=stage;u->order_signal=signal;
            u->heading=direction_t::from_raw((t*11+stage*3)&255);
            g.execute_main_order(u);
            const bool done=u->order_type->id!=O::WarpIn;
            bool cloaked=g.u_requires_detector(u);
            if(dump)std::cout<<"ORDER "<<t<<" "<<stage<<" "<<signal<<" "<<int(u->order_signal)<<" "<<int(u->order_state)<<" "<<done<<" "<<cloaked<<"\n";
            check(done==(stage==1&&(signal&1)),"Warp exit frame");
            check(cloaked==(done && g.ut_initially_cloaked(ut)),"Permanent cloak at warp exit");
            if(!done)check(u->order_state==stage+int(stage==0 && (signal&1)) && int(u->order_signal)==(stage>1?signal:signal&~1),"Warp signals");
            if(stage==0 && (signal&1))check(u->sprite->main_image && u->sprite->main_image->image_type==u->sprite->sprite_type->image,"Wrong replacement image");
        }
    }
    u->unit_type=saved;
    g.iscript_unit=script;g.iscript_flingy=moving;
    for(auto id:{U::Protoss_Observer,U::Protoss_Dark_Templar,U::Terran_Ghost,U::Protoss_Pylon}){
        auto* actor=make(id,0,home()+xy(224,112));
        g.u_unset_status_flag(actor,unit_t::status_flag_order_not_interruptible);
        g.u_unset_status_flag(actor,unit_t::status_flag_iscript_nobrk);
        g.set_unit_order(actor,g.get_order_type(O::WarpIn),actor->position);
        check(actor->order_type->id==O::WarpIn,"Cannot set warp fixture order");
        g.u_unset_status_flag(actor,unit_t::status_flag_requires_detector);
        g.u_unset_status_flag(actor,unit_t::status_flag_cloaked);
        g.queue_order_back(actor,g.get_order_type(O::Stop),{});
        actor->order_signal=1;g.execute_main_order(actor);
        check(actor->order_type->id==O::WarpIn && actor->order_state==1,"First warp signal");
        actor->order_signal|=1;g.execute_main_order(actor);
        check(actor->order_type->id==O::Stop && g.u_requires_detector(actor)==g.ut_initially_cloaked(actor),"Queued order lost to warp");
    }
}
static void death234(bool dump) {
    setup();auto& g=*g_campaign;auto& rules=const_cast<game_state&>(g.game_st);
    for(auto id:{U::Terran_Ghost,U::Terran_Wraith,U::Protoss_Observer,U::Protoss_Dark_Templar,U::Terran_Marine,U::Zerg_Hydralisk,U::Terran_Barracks}) {
        for(int variant:{0,1,2,3}){
            if(variant==2 && id!=U::Zerg_Hydralisk)continue;
            auto* u=make(id,0,home()+xy(256,160));
            g.screen_pos=u->sprite->position-xy(320,200);
            rules.retail_parity234=variant!=3;
            g.u_set_status_flag(u,unit_t::status_flag_burrowed,variant==2);
            g.u_set_status_flag(u,unit_t::status_flag_requires_detector,variant!=1);
            g.u_set_status_flag(u,unit_t::status_flag_cloaked,variant!=1);
            u->sprite->main_image->modifier=variant==1?0:3;
            clear234();
            g.kill_unit(u);g.order_Die(u);
            bool changed=!g.ut_building(u) && variant!=1 && variant!=3;
            bool sound=false;
            for(auto& c:g.sound_channels)if(c.playing&&c.sound_type && int(c.sound_type->id)==274)sound=true;
            if(dump && variant!=3)std::cout<<"DEATH "<<int(id)<<" "<<variant<<" "<<((u->status_flags>>8)&3)<<" "<<sound<<"\n";
            check(g.u_requires_detector(u)==(!changed && variant!=1),"Cloak flags on death");
            check(sound==(changed && variant!=2),"Unexpected decloak sound on death");
            rules.retail_parity234=true;
        }
    }
}
static void buried234(bool dump) {
    setup();auto& g=*g_campaign;auto& rules=const_cast<game_state&>(g.game_st);
    for(int type=0;type<228;type++){
        if(dump)std::cout<<"UNBURROW "<<type<<" ";
        for(int cmd=0;cmd<int(O::None);cmd++){
            bool surface=g.needs_unburrow234(U(type),O(cmd));
            if(dump)std::cout<<surface;
            if(type==13||cmd==0||cmd==117||cmd==118||cmd==156)check(!surface,"Automatic unburrow exception");
        }
        if(dump)std::cout<<"\n";
    }
    for(int mode:{0,1,2,3}){
        int owner=mode==1?0:1;
        auto* u=make(U::Zerg_Lurker,owner,home()+xy(192,256+mode*96));
        g.st.players[1].controller=player_t::controller_computer_game;
        rules.retail_parity234=mode!=2;
        check(g.has_order_ai223(u)==(owner==1),"Lurker AI fixture");
        g.u_set_status_flag(u,unit_t::status_flag_burrowed);
        g.u_set_status_flag(u,unit_t::status_flag_no_collide);
        g.u_set_status_flag(u,unit_t::status_flag_order_not_interruptible);
        g.u_unset_status_flag(u,unit_t::status_flag_iscript_nobrk);
        u->order_type=g.get_order_type(O::Burrowed);
        auto dest=u->sprite->position+xy(180,0);
        g.queue_order_back(u,g.get_order_type(mode==3?O::AttackFixedRange:O::Move),dest);
        g.activate_next_order(u);
        if(mode==0){
            check(u->order_type->id==O::Unburrowing && !u->order_queue.empty() &&
                u->order_queue.front().order_type->id==O::Move && u->order_queue.front().target.position==dest,"Unburrow lost queued target");
            u->order_signal=0;
            g.order_Unburrowing(u);g.order_Unburrowing(u);
            check(g.u_burrowed(u),"Early unburrow");
            u->order_signal|=4;g.u_unset_status_flag(u,unit_t::status_flag_iscript_nobrk);
            g.order_Unburrowing(u);
            check(!g.u_burrowed(u) && u->order_state==3 && u->order_type->id==O::Unburrowing,"Lost unburrow cleanup frame");
            g.order_Unburrowing(u);
            check(!g.u_burrowed(u) && u->order_type->id==O::Move && u->order_target.pos==dest &&
                  u->order_queue.empty(),"Unburrow did not resume original command");
        }else check(u->order_type->id==O::Burrowed && u->order_queue.front().order_type->id!=O::Unburrowing,"Forced unburrow");
        rules.retail_parity234=true;
    }
}
static void dispatch234(bool dump) {
    setup();auto& g=*g_campaign;
    auto* u=make(U::Terran_Marine,0,home()+xy(64,64));
    for (int id:{5,8,12,13,16,24,37,38,39,40,63,68,73,78,102,104,109,110,123,131,138,149,188}) {
        for (int timer:{0,1,2,8,9,255}) {
            u->order_type=g.get_order_type(O(id));u->order_state=2;u->order_process_timer=timer;
            g.execute_main_order(u);
            if(dump)std::cout<<"INACTIVE "<<id<<" "<<timer<<" "<<int(u->order_type->id)<<" "<<int(u->order_state)<<" "<<int(u->order_process_timer)<<"\n";
            check(int(u->order_type->id)==id && u->order_state==2 && u->order_process_timer==(timer?timer-1:8),"Visible order dispatch");
        }
    }
}
static void escorts234(bool dump) {
    for(auto kind:{U::Protoss_Carrier,U::Hero_Gantrithor,U::Protoss_Reaver,U::Hero_Warbringer}){
        setup();auto& g=*g_campaign;auto& rules=const_cast<game_state&>(g.game_st);
        auto* u=make(kind,1,{381,678});auto* t=make(U::Terran_Marine,2,{763,714});
        bool reaver=g.unit_is_reaver(u);
        u->military_home_region223=1; // Heroes can lack guard AI until attached to a region.
        if(reaver)u->reaver.inside_count=1;
        else u->carrier.inside_count=1;
        g.st.alliances[1][2]=0;
        t->sprite->visibility_flags=0xff;
        check(g.unit_can_attack_target(u,t),"Invalid escort fixture");
        xy dest=t->sprite->position;
        auto init=[&](O id,bool target){
            g.u_unset_status_flag(u,unit_t::status_flag_order_not_interruptible);
            g.u_unset_status_flag(u,unit_t::status_flag_iscript_nobrk);
            g.u_unset_status_flag(u,unit_t::status_flag_ready_to_attack);
            g.u_unset_status_flag(u,unit_t::status_flag_8);
            u->order_type=g.get_order_type(id);u->order_state=0;u->order_process_timer=0;u->main_order_timer=4;
            u->next_target_waypoint=u->sprite->position;u->move_target.pos=u->sprite->position;
            u->order_target.unit=target?t:nullptr;u->order_target.pos=dest;
            u->auto_target_unit=u->order_target.unit;
        };
        for(int stage:{0,1,7})for(int same:{0,1})for(int target:{0,1}){
            init(O::CarrierIgnore2,target);
            u->order_state=stage;
            if(same)u->move_target.pos=dest;
            // The pursuit pass may also change this waypoint. Keep the target
            // within reach so only the initial move updates it.
            if(target)u->order_target.pos=u->sprite->position+xy(16,0);
            if(target)g.move_unit(t,u->order_target.pos);
            if(same)u->move_target.pos=u->order_target.pos;
            auto goal=u->order_target.pos;
            g.execute_main_order(u);
            if(dump)std::cout<<"ESCORT "<<int(kind)<<" "<<stage<<" "<<same<<" "<<target<<" "<<goal.x<<" "<<goal.y<<" "
                <<int(u->order_type->id)<<" "<<int(u->order_state)<<" "<<(u->next_target_waypoint==goal)<<"\n";
            check(u->order_state==(stage?stage:1) && u->order_type->id==(reaver&&target?O::ReaverFight:O::CarrierIgnore2),"Escort transition");
            check((u->next_target_waypoint==goal)==!stage,"Escort waypoint");
            if(target)g.move_unit(t,dest);
        }
        for(int legacy:{0,1})for(int ai:{0,1})for(int holding:{0,1})for(int ready:{0,1})for(int forced:{0,1}){
            rules.retail_parity234=!legacy;
            g.st.players[1].controller=ai?player_t::controller_computer_game:player_t::controller_occupied;
            init(holding?(reaver?O::ReaverHoldPosition:O::CarrierHoldPosition):(reaver?O::ReaverFight:O::CarrierFight),true);
            g.u_set_status_flag(u,unit_t::status_flag_ready_to_attack,ready);
            g.u_set_status_flag(u,unit_t::status_flag_8,forced);
            g.carrier_reaver_attack(u,0,0);
            const bool chase=(!ready&&!holding)||(!legacy&&ai&&forced);
            if(dump&&!legacy)std::cout<<"CHASE "<<int(kind)<<" "<<ai<<" "<<holding<<" "<<ready<<" "<<forced<<" "<<(u->order_target.unit!=nullptr)<<"\n";
            check((u->order_target.unit==t)==chase && (u->auto_target_unit==t)==chase,"Lost pursuit state");
            check((u->next_target_waypoint==dest)==chase,"Pursuit waypoint");
        }
        rules.retail_parity234=true;
        for(int ai:{0,1})for(int timer:{0,1,7})for(int holding:{0,1}) {
            g.st.players[1].controller=ai?player_t::controller_computer_game:player_t::controller_occupied;
            init(holding?(reaver?O::ReaverHoldPosition:O::CarrierHoldPosition):(reaver?O::ReaverFight:O::CarrierFight),true);
            g.u_set_status_flag(u,unit_t::status_flag_ready_to_attack);
            u->main_order_timer=timer;
            g.execute_main_order(u);
            bool back=u->order_type->id==O::ComputerAI;
            if(dump)std::cout<<"HANDOFF "<<int(kind)<<" "<<ai<<" "<<timer<<" "<<holding<<" "<<back<<"\n";
            check(back==bool(ai && !timer),"Idle fighter handoff");
        }
        if(reaver) {
            auto* shuttle=make(U::Protoss_Shuttle,1,{534,778});
            check(shuttle!=nullptr,"Missing shuttle");
            g.st.players[1].controller=player_t::controller_computer_game;
            u->military_home_region223=1;g.ai_region112(1,1).state=0;
            init(O::CarrierIgnore2,false);
            u->order_target.pos=xy(1600,704);
            if(kind==U::Hero_Warbringer){
                check(!g.pickup_needed232(u,u->order_target.pos),"Unexpected long-distance pickup for a hero");
                g.execute_main_order(u);
                check(u->order_type->id==O::CarrierIgnore2 && u->order_state==1,"Hero escort activation");
                u->reaver.inside_count=0;
                continue;
            }
            check(g.pickup_needed232(u,u->order_target.pos),"Transfer test position");
            auto planned=u->order_target.pos;
            g.execute_main_order(u);
            check(u->order_type->id==O::Pickup4 && u->order_state==0 && !u->order_queue.empty() &&
                u->order_queue.front().order_type->id==O::CarrierIgnore2 && u->next_target_waypoint==planned,"Escort overwrote pickup");
            u->reaver.inside_count=0;
        }else u->carrier.inside_count=0;
    }
}
static void hangar234(bool dump){
    setup();auto& g=*g_campaign;
    auto& rules=const_cast<game_state&>(g.game_st);
    for(auto kind:{U::Protoss_Carrier,U::Hero_Gantrithor,U::Protoss_Reaver,U::Hero_Warbringer}){
        for(int leaving:{0,1,2})for(int old:{0,1}){
            auto* u=make(kind,0,home()+xy(224,128));
            bool carrier=g.unit_is_carrier(u);
            g.trigger_add_unit_hangar(u,4);
            auto& inside=carrier?u->carrier.inside_units:u->reaver.inside_units;
            auto& outside=carrier?u->carrier.outside_units:u->reaver.outside_units;
            std::vector<unit_t*> stored,sent;
            for(int i=0;i<leaving;i++){
                unit_t* fighter=g.release_fighter(u);
                check(fighter && fighter->fighter.parent==u,"Release fixture");
                fighter->remove_timer=i==1?4:0;
            }
            for(auto* child:ptr(inside))stored.push_back(child);
            for(auto* child:ptr(outside))sent.push_back(child);
            check(int(sent.size())==leaving && int(stored.size())+leaving==4,"Fighter fixture counts");
            rules.retail_parity234=!old;
            g.kill_unit(u);
            uint32_t seed=0x40a2ed67u+int(kind)*73+leaving;
            g.st.lcg_rand_state=seed;
            // Isolate hangar cleanup from random sounds in the parent death animation.
            g.destroy_unit_impl(u);
            int still=carrier?u->carrier.inside_count:u->reaver.inside_count;
            int visible=carrier?u->carrier.outside_count:u->reaver.outside_count;
            check((old?!inside.empty():inside.empty()) && still==(old?4-leaving:0),"Delayed hangar cleanup");
            check(!visible && outside.empty(),"Orphaned launched units");
            if(dump && !old)std::cout<<"HANGAR "<<int(kind)<<" "<<leaving<<" "<<seed<<" "<<still<<" "<<visible<<" "<<uint32_t(g.st.lcg_rand_state);
            for(auto* child:sent){
                check(!child->fighter.parent && !g.unit_dying(child),"Lost a launched fighter immediately");
                if(dump && !old)std::cout<<" "<<child->remove_timer;
            }
            if(dump && !old)std::cout<<"\n";
            for(auto* child:stored){
                check((child->fighter.parent!=nullptr)==bool(old) && g.unit_dying(child),"Delayed parent link");
                g.order_Die(child);
            }
            check(inside.empty() && !(carrier?u->carrier.inside_count:u->reaver.inside_count),"Twice-removed fighter");
            rules.retail_parity234=true;
        }
    }
}
static void queued234(bool dump){
    setup();auto& g=*g_campaign;
    auto& rules=const_cast<game_state&>(g.game_st);
    auto* t=make(U::Terran_Marine,2,home()+xy(256,256));
    for (auto id:{U::Terran_Wraith,U::Terran_Ghost,U::Hero_Sarah_Kerrigan,U::Hero_Tom_Kazansky}){
        auto* u=make(id,1,home()+xy(384,96));
        u->military_home_region223=1;
        auto reset=[&]{
            while(!u->order_queue.empty())g.remove_queued_order(u,&u->order_queue.front());
            g.u_unset_status_flag(u,unit_t::status_flag_order_not_interruptible);
            g.u_unset_status_flag(u,unit_t::status_flag_iscript_nobrk);
            u->order_type=g.get_order_type(O::Move);u->order_state=0;
            u->order_target.pos=xy(222,333);u->order_target.unit=nullptr;
            u->order_unit_type=nullptr;u->auto_target_unit=t;
        };
        for(int legacy:{0,1})for(int ai:{0,1})for(int aimed:{0,1})for(int cmd=1;cmd<189;cmd++){
            reset();rules.retail_parity234=!legacy;
            g.st.players[1].controller=ai?player_t::controller_computer_game:player_t::controller_occupied;
            order_target_t to(xy(256,384),aimed?t:nullptr);
            g.queue_order_back(u,g.get_order_type(O(cmd)),to);
            g.activate_next_order(u);
            check(u->order_queue.empty() && int(u->order_type->id)==cmd,"Order activation");
            if(dump&&!legacy)std::cout<<"ATTACKER "<<int(id)<<" "<<ai<<" "<<aimed<<" "<<cmd<<" "<<(u->auto_target_unit==t)<<"\n";
            check((u->auto_target_unit==t)==(!legacy && ai),"Retaliation target at order change");
        }
        rules.retail_parity234=true;
        for(int tail:{0,1})for(int aimed:{0,1})for(int locked:{0,1})for(int nobrk:{0,1}){
            reset();
            g.u_set_status_flag(u,unit_t::status_flag_order_not_interruptible,locked);
            g.u_set_status_flag(u,unit_t::status_flag_iscript_nobrk,nobrk);
            auto* before=u->secondary_order_type;
            if(tail)g.queue_order_back(u,g.get_order_type(O::Stop),xy(410,215));
            if(aimed)u->order_target.unit=t;else u->order_unit_type=t->unit_type;
            order_target_t to(xy(276,450));to.unit_type=t->unit_type;
            g.set_queued_order(u,false,g.get_order_type(O::Cloak),to);
            if(dump)std::cout<<"SUSPEND "<<int(id)<<" "<<tail<<" "<<aimed<<" "<<locked<<" "<<nobrk<<" "<<int(u->order_type->id)<<"\n";
            auto it=u->order_queue.begin();
            if(nobrk){
                check(it!=u->order_queue.end() && it->order_type->id==O::Cloak && !it->target.unit_type && it->target.position==to.position,"Cloak behind animation lock");
                ++it;
            }else check(u->order_type->id==O::Cloak && u->order_target.pos==to.position && !u->order_unit_type,"Cloak activation");
            check(it!=u->order_queue.end() && it->order_type->id==O::Move && it->target.position==xy(222,333) &&
                  it->target.unit==(aimed?t:nullptr) && it->target.unit_type==(aimed?nullptr:t->unit_type),"Forgot suspended command");
            ++it;
            check((it!=u->order_queue.end())==bool(tail),"Queue tail lost");
            if(tail)check(it->order_type->id==O::Stop && it->target.position==xy(410,215),"Queue tail modified");
            check(u->secondary_order_type==before,"Wrong cloak pathway");
        }
        reset();
        g.st.players[1].controller=player_t::controller_computer_game;
        g.set_unit_order(u,g.get_order_type(O::Move),xy(200,410));
        check(u->auto_target_unit==t,"Lost return-fire target");
        g.remove_target_references(u,t);
        check(!u->auto_target_unit,"Stale return-fire target");
    }
}
static void construction234(bool dump){
    setup();auto& g=*g_campaign;
    auto& rules=const_cast<game_state&>(g.game_st);
    auto* a=make(U::Terran_SCV,0,home()+xy(240,200));
    auto* b=make(U::Terran_SCV,1,home()+xy(240,320));
    auto* barracks=make(U::Terran_Barracks,0,home()+xy(480,112));
    auto* refinery=make(U::Terran_Refinery,0,home()+xy(640,144));
    for(int legacy:{0,1})for(int replay:{0,1})for(auto* u:{a,b})for(unit_t* building:{(unit_t*)nullptr,barracks,refinery}){
        rules.retail_parity234=!legacy;g.playback100.active=replay;
        clear234();
        g.u_unset_status_flag(u,unit_t::status_flag_order_not_interruptible);
        g.u_unset_status_flag(u,unit_t::status_flag_iscript_nobrk);
        g.set_unit_order(u,g.get_order_type(O::ConstructingBuilding),building);
        if(building)building->connected_unit=u;
        g.screen_pos=u->sprite->position-xy(320,200);
        int sequence=g.ready_notifications;
        g.order_ConstructingBuilding(u);
        bool announced=building&&!legacy&&!replay&&u==a;
        check(g.ready_notifications==sequence+int(announced),"Completion after construction already finished");
        check(!building||!building->connected_unit,"Stale construction link");
        check((u->order_type->id==O::Harvest1)==(u==a && building==refinery),"Post-build refinery order");
        if(announced)check(g.last_ready_sound==136 && g.last_ready_type==int(building->unit_type->id) &&
                g.last_event_pos==u->sprite->position && playing234()==136,"Wrong speaker or completion sound");
        if(dump&&!legacy)std::cout<<"FINISH "<<replay<<" "<<int(u->owner)<<" "<<(building?int(building->unit_type->id):-1)<<" "<<(g.ready_notifications!=sequence)
            <<" "<<(u->order_type->id==O::Harvest1)<<"\n";
    }
    g.playback100.active=false;
    rules.retail_parity234=true;
    for(auto& tile:g.st.tiles) {tile.flags&=~(tile_t::flag_unbuildable|tile_t::flag_partially_walkable|tile_t::flag_has_creep);tile.explored=0;tile.visible=0;}
    using pair=std::pair<U,U>;
    for(auto [parent,addon]:{pair{U::Terran_Factory,U::Terran_Machine_Shop},pair{U::Terran_Starport,U::Terran_Control_Tower},
        pair{U::Terran_Science_Facility,U::Terran_Physics_Lab},pair{U::Terran_Science_Facility,U::Terran_Covert_Ops},
        pair{U::Terran_Command_Center,U::Terran_Comsat_Station},pair{U::Terran_Command_Center,U::Terran_Nuclear_Silo}}){
        auto* type=g.get_unit_type(addon);
        auto* u=g.create_completed_unit(g.get_unit_type(parent),xy(1088,128+int(addon)*8),0);
        check(u!=nullptr,"Add-on site fixture");
        xy pos{};
        for(int y=320;y<1800&&!pos.x;y+=64)for(int x=192;x<1792;x+=96) {
            xy site=xy(x,y)+type->addon_position+(type->placement_size-u->unit_type->placement_size)/2;
            if(g.can_place_building(u,0,type,site,true,false)){pos=xy(x,y);break;}
        }
        check(pos.x!=0,"No open add-on site");
        auto& pool=g.st.units_container;
        const size_t old_limit=pool.allocation_limit;
        pool.allocation_limit=pool.size;
        std::vector<unit_t*> reserved;
        while(unit_t* slot=pool.top()){reserved.push_back(slot);pool.pop();}
        for(int legacy:{0,1})for(int viewer:{0,1}){
            g.my_player=viewer;
            rules.retail_parity234=!legacy;
            g.st.current_minerals[0]=g.st.current_gas[0]=10000;
            g.st.last_error=0;g.error_text.clear();
            u->order_state=1;u->order_type=g.get_order_type(O::PlaceAddon);
            u->building.addon_build_type=type;u->move_target.pos=u->sprite->position;u->order_target.pos=pos;
            int before=g.error_seq;
            g.order_PlaceAddon(u);
            bool notified=g.error_seq!=before;
            if(dump&&!legacy)std::cout<<"POOL "<<int(addon)<<" "<<viewer<<" "<<notified<<" "<<g.st.last_error<<"\n";
            check(g.st.current_minerals[0]==10000&&g.st.current_gas[0]==10000&&!u->current_build_unit,"Charged for missing add-on");
            check(notified==(!viewer&&!legacy) && g.st.last_error==(legacy?61:0),"Add-on allocation notice");
            if(notified)check(g.error_text==g.eud96_network_error(61),"Wrong unit cap string");
            if(!legacy){
                int seen=g.error_seq;g.display_last_error_for_player(0);
                check(g.error_seq==seen,"Stale error repeated");
            }
        }
        for(auto* slot:reserved)pool.push(slot);
        pool.allocation_limit=old_limit;g.my_player=0;
    }
}
int main(int argc,char** argv)try{
    std::string p=argv[1];
    open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    transitions234(argc>2);warp234(argc>2);death234(argc>2);buried234(argc>2);dispatch234(argc>2);escorts234(argc>2);hangar234(argc>2);queued234(argc>2);construction234(argc>2);
    if(argc==2)std::cout<<"PASS "<<checks<<" cloak, warp, dispatch, fighter and order checks\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
