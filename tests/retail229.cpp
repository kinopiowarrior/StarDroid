// Worker queues and status-effect recovery, using actual unit data.
#define main other_trigger_fixture_main
#include "native_ums_triggers89.cpp"
#undef main

using O=Orders;
static void interrupted229(int worker,int resource, int variant) {
    if(!variant)setup();
    auto& g=*g_campaign;
    auto& rules=const_cast<game_state&>(g.game_st);
    bool gas=resource<176;
    xy center(480+variant%3*384,480+variant/3*384);
    auto* site=make(U(resource),gas?0:11,center);
    auto* a=make(U(worker),0,center+xy(160,0));
    auto* b=make(U(worker),0,center+xy(160,160));
    g.set_unit_resources(site,500);
    auto wait=gas?O::WaitForGas:O::WaitForMinerals;
    auto work=gas?O::HarvestGas:O::MiningMinerals;
    auto join=[&](unit_t* u){
        g.set_unit_order(u,g.get_order_type(wait),site);
        if(gas)g.order_WaitForGas(u);else g.order_WaitForMinerals(u);
    };
    auto& slot=site->building.resource;
    join(a);join(b);
    check(a->worker.is_gathering && a->order_type->id==work,"first worker acquired site");
    check(!b->worker.is_gathering && b->worker.gather_target==site && b->order_state==2,"second worker waits");
    check(!slot.gather_queue.empty() && &slot.gather_queue.front()==b,"waiter linked");
    auto waiting=[&](){
        check(b->order_type->id==wait && b->order_state==2 && !b->worker.is_gathering,"kept wait state");
        check(!slot.gather_queue.empty() && &slot.gather_queue.front()==b,"wait queue retained");
        check(!b->order_queue.empty() && b->order_queue.front().order_type->id==O::GatherWaitInterrupted,"wait sentinel retained");
    };
    b->stasis_timer=2;
    if(variant==1){
        g.remove_stasis(b);waiting();
        check(slot.is_being_gathered && a->worker.is_gathering,"busy site never stolen");
        g.gather_queue_next(a,site);
    }else{
        g.gather_queue_next(a,site);waiting();
        check(!slot.is_being_gathered,"disabled worker skipped on handoff");
        if(variant==2)rules.retail_parity229=false;
        if(variant==3 || variant==4)b->lockdown_timer=4;
        if(variant==3 || variant==5)b->maelstrom_timer=5;
        if(variant==6)g.u_set_status_flag(b,unit_t::status_flag_disabled);
        g.remove_stasis(b);
        if(variant>=2)waiting();
        if(variant==2){
            rules.retail_parity229=true;
            b->stasis_timer=1;g.remove_stasis(b);
        }
        if(variant==3){
            g.remove_lockdown(b);waiting();g.remove_maelstrom(b);
        }
        if(variant==4 || variant==5)g.restore_unit(b);
        if(variant==6){
            g.u_unset_status_flag(b,unit_t::status_flag_disabled);
            b->stasis_timer=1;g.remove_stasis(b);
        }
    }
    check(b->order_type->id==work && b->order_target.unit==site,"resumed correct order");
    check(slot.gather_queue.empty() && slot.is_being_gathered && b->worker.is_gathering && b->worker.gather_target==site,"one owner and no stale wait links");
    for(auto& o:b->order_queue)check(o.order_type->id!=O::GatherWaitInterrupted,"wait sentinel removed");
    b->stasis_timer=1;g.remove_stasis(b);
    check(b->order_type->id==work && slot.gather_queue.empty(),"no second pickup");
    if(!gas){
        b->order_state=5;b->main_order_timer=0;g.order_MiningMinerals(b);
        check(b->worker.resources_carried==8 && slot.resource_count==492 && !slot.is_being_gathered,"mines once then releases");
    }
}
static void wait_matrix229(){
    setup();auto& g=*g_campaign;
    int n=0,accepted=0;
    for(int kind:{7,41,64}) for(int site:{176,177,178,110,149,157,0,-1}){
        unit_t u{},target{};
        u.status_flags=target.status_flags=0;
        u.unit_type=g.get_unit_type(U(kind));target.unit_type=g.get_unit_type(U(std::max(site,0)));
        u.worker.gather_target=site<0?nullptr:&target;
        for(int disabled=0;disabled<16;++disabled)
        for(int active=0;active<2;++active) for(int busy=0;busy<2;++busy)
        for(int order:{82,86,87}) for(int state=0;state<3;++state){
            g.u_set_status_flag(&u,unit_t::status_flag_disabled,(disabled&1)!=0);
            u.lockdown_timer=(disabled>>1)&1;u.stasis_timer=(disabled>>2)&1;u.maelstrom_timer=(disabled>>3)&1;
            u.worker.is_gathering=active;target.building.resource.is_being_gathered=busy;
            u.order_type=g.get_order_type(O(order));u.order_state=state;
            bool resume=!g.unit_is_disabled(&u) && g.can_resume_wait229(&u);
            check(resume==(site>0 && !disabled && !active && !busy && order!=87 && state==2),"PC wait profile");
            ++n;accepted+=resume;
        }
    }
    check(n==13824 && accepted==36,"wait coverage");
}
static void script229(bool dump) {
    setup();auto& g=*g_campaign;
    auto& rules=const_cast<game_state&>(g.game_st);
    auto step=[&](unit_t* u){
        auto direction=g.direction_from_index(g.lcg_rand(48,0,255));
        auto distance=g.lcg_rand(48,1024,2048);
        return g.junkyard_destination229(u,direction,distance);
    };
    int changed=0;
    for(int kind:{0,41,69,77}) {
        auto* u=make(U(kind),2,{1024,1024});
        const auto& dim=u->unit_type->dimensions;
        for(uint32_t i=0;i<2048;++i){
            uint32_t seed=90173u*i+0x3335bu;
            g.st.lcg_rand_state=seed;
            rules.retail_parity229=false;
            xy before=step(u);auto state=g.st.lcg_rand_state;
            g.st.lcg_rand_state=seed;
            rules.retail_parity229=true;
            xy after=step(u);
            check(state==g.st.lcg_rand_state,"wander RNG consumption");
            changed+=before!=after;
            if(dump)std::cout<<"WALK "<<kind<<" "<<dim.from.x<<" "<<dim.from.y<<" "<<dim.to.x<<" "<<dim.to.y<<" "
                <<g.game_st.map_width<<" "<<g.game_st.map_height<<" "<<u->sprite->position.x<<" "<<u->sprite->position.y<<" "
                <<seed<<" "<<after.x<<" "<<after.y<<" "<<before.x<<" "<<before.y<<" "<<uint32_t(state)<<"\n";
        }
    }
    check(changed>0,"negative component coverage");
    if(dump)return;
    auto* a=make(U(0),2,{544,448});auto* b=make(U(0),1,{640,448});
    g.st.alliances[2][1]=0;
    g.set_unit_order(a,g.get_order_type(O::JunkYardDog),xy{700,512});
    g.queue_order_back(a,g.get_order_type(O::Move),xy{480,960});
    a->order_state=1;a->auto_target_unit=b;
    g.order_JunkYardDog221(a);
    check(a->order_target.unit==b && a->order_type==a->unit_type->attack_unit && !a->auto_target_unit,"wander starts combat");
    check(std::distance(a->order_queue.begin(),a->order_queue.end())==1 && a->order_queue.front().order_type->id==O::JunkYardDog &&
        a->order_queue.front().target.position==xy{} && !a->order_queue.front().target.unit,"wander resumes without stale move");
    auto* corsair=make(U(60),2,{768,704});
    auto* arbiter=make(U(71),2,{768,800});
    if(arbiter->order_type->id==O::InitializeArbiter)g.execute_main_order(arbiter);
    auto script=[&](uint8_t op,rect area){
        campaign_ai::thread t;t.owner=2;t.pc=4;t.script_area197=area;t.pos=(area.from+area.to)/2;
        g.scripts[0]={6,0,0,0,op,36};g.ai_run(t);
        check(t.done && g.ai_error.empty(),"scenario action");
    };
    for(int x:{256,705,800})for(int y:{118,613,728})for(int r:{106,391,800})for(int d:{123,432,728}){
        for(auto* u:{corsair,arbiter}){
            g.set_unit_order(u,g.get_order_type(O::Guard));u->energy=fp8::integer(250);
            script(u==corsair?103:104,{{x,y},{r,d}});
            check(u->order_target.pos==xy{x+(r-x)/2,y+(d-y)/2},"signed scenario spell center");
        }
    }
    g.regions112={};
    for(int i=0;i<5;i++)g.ai_region112(2,i).state=i==3?0:1;
    g.ai_region112(3,2).state=8;g.st.alliances[2][3]=g.st.alliances[3][2]=1;
    g.st.alliances[2][4]=1;g.st.alliances[4][2]=0;
    g.st.alliances[2][5]=0;g.st.alliances[5][2]=1;
    script(110,{});
    for(int p:{3,4,5})for(int i=0;i<5;++i){
        int expected=p!=3?0:i==2?8:(i==1||i==4)?4:0;
        check(g.ai_region112(p,i).state==expected,"ally region handoff");
    }
}
static void voice229(bool dump){
    setup();auto& g=*g_campaign;
    auto* m=make(U(0),0,{1024,1024});
    auto* h=make(U(106),0,{1440,1440});
    for(int i=0;i<228;++i){
        const auto* t=g.get_unit_type(U(i));
        for(int yes=0;yes<2;++yes){
            int lo=yes?t->first_yes_sound:t->first_what_sound;
            int hi=yes?t->last_yes_sound:t->last_what_sound;
            if(!lo || !hi)continue;
            for(int last:{-1,lo,hi,lo+1}) {
                g.previous_ack_sound=last;
                for(uint32_t seed=0;seed<64;seed++){
                    auto initial=(seed*0x0f070931u)^0x193a591bu;
                    g.sound_rotation=initial;
                    int r=g.voice_candidate229(lo,hi);
                    check(r>=lo && r<=std::max(hi,lo+1),"ack out of bounds");
                    check(lo>=hi || r!=last,"repeated normal voice");
                    check((g.sound_rotation==initial)==(lo==hi),"fixed response consumed a draw");
                    if(dump)std::cout<<lo<<" "<<hi<<" "<<last<<" "<<initial<<" "<<r<<" "<<g.sound_rotation<<"\n";
                }
            }
        }
    }
    if(dump)return;
    auto click=[&](unit_t* u,int count,int last){
        for(size_t i=0;i<g.sound_channels.size();i++){native_sound::stop(i);g.sound_channels[i].playing=false;}
        for(auto& t:g.last_played_sound)t={};
        g.current_selection_clear();g.current_selection_add(u);
        g.ack_unit=g.get_unit_id(u);g.ack_count=count;
        g.previous_ack_sound=last;g.last_selection_ack={};
        auto serial=g.sound_play_serial;auto rng=g.sound_rotation;
        g.on_selection(false);
        check(g.sound_play_serial!=serial,"response must start");
        check(g.previous_ack_sound==last && rng==g.sound_rotation,"fixed feedback changed random history");
    };
    click(m,4,287);click(m,6,289);
    m->lockdown_timer=5;click(m,1,290);m->lockdown_timer=0;
    h->hp=fp8::integer(2);click(h,0,287);
    h->hp=fp8::integer(800);click(h,0,287);
    auto save=g.previous_ack_sound;
    auto vol=g.global_volume;g.global_volume=0;
    check(!g.play_unit_ack(m,287,290) && g.previous_ack_sound==save,"failed playback changed previous response");
    g.global_volume=vol;
}
int main(int argc,char** argv)try{
    std::string p=argv[1];
    open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    if(argc>2){if(std::string(argv[2])=="walk")script229(true);else voice229(true);return 0;}
    script229(false);voice229(false);
    wait_matrix229();
    for(int worker:{7,41,64})for(int site:{176,177,178,110,149,157})
        for(int v=0;v<7;v++)interrupted229(worker,site,v);
    std::cout<<"PASS "<<checks<<" worker recovery, voices and AI script checks\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
