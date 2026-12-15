// Mission items, flags and hidden passenger orders.
#define main previous_trigger_fixture
#include "native_ums_triggers89.cpp"
#undef main
using O=Orders;

static void edges235(bool dump){
    setup();auto& g=*g_campaign;auto& st=g.st;
    auto& rules=const_cast<game_state&>(g.game_st);
    auto xs=std::move(st.unit_finder_x);auto ys=std::move(st.unit_finder_y);
    st.unit_finder_x.clear();st.unit_finder_y.clear();
    unit_t worker{},object{};sprite_t image{},item{};
    worker.status_flags=0;worker.unit_finder_visited.fill(false);worker.worker.powerup=nullptr;
    worker.sprite=&image;image.position={1024,1024};worker.owner=0;
    worker.order_type=g.get_order_type(O::Nothing);
    object.sprite=&item;object.owner=1;
    int changed=0,count=0;
    for(int id:{7,41,64}) {
        worker.unit_type=g.get_unit_type(U(id));
        auto d=worker.unit_type->dimensions;
        int l=d.from.x,t=d.from.y,r=d.to.x,b=d.to.y;
        g.unit_finder_insert(&worker,g.unit_sprite_inner_bounding_box(&worker));
        if(dump)std::cout<<"WORKER "<<id<<" "<<rules.max_unit_width<<" "<<rules.max_unit_height<<" "<<l<<" "<<t<<" "<<r<<" "<<b<<"\n";
        for(int kind:{128,129,215,216,217,218,219,220,221,222,223,224,225,226,227}){
            object.unit_type=g.get_unit_type(U(kind));
            for(int x:{-l-26,-l-25,-l-24,-l-23,-l,0,r,r+23,r+24,r+25})
            for(int y:{-t-26,-t-25,-t-24,-t-23,-t,0,b,b+23,b+24,b+25})
            for(int mode=0;mode<6;mode++){
                item.position=image.position+xy(x,y);
                worker.owner=mode==1;
                worker.worker.powerup=mode==2?&object:nullptr;
                g.u_set_status_flag(&worker,unit_t::status_flag_completed,mode!=3);
                g.u_set_status_flag(&worker,unit_t::status_flag_burrowed,mode==4);
                g.u_set_status_flag(&worker,unit_t::status_flag_hallucination,mode==5);
                rules.retail_parity235=false;
                bool prior=g.powerup_carrier235(&object)!=nullptr;
                rules.retail_parity235=true;
                bool now=g.powerup_carrier235(&object)!=nullptr;
                count++;changed+=prior!=now;
                if(dump)std::cout<<"AREA "<<kind<<" "<<x<<" "<<y<<" "<<mode<<" "<<prior<<" "<<now<<"\n";
                if(mode>1||(mode==1&&kind==215))check(!now,"Ineligible carrier");
                else if(!x&&!y)check(now,"Pickup center");
                check(!now||prior,"Expanded worker search became smaller");
            }
        }
        g.unit_finder_remove(&worker);
    }
    // Three workers compete for a flag or an objective. Sort by the first
    // indexed edge in the query, not the center or the distance to the item.
    constexpr int edge[]={-36,-35,-34,-19,-3,0,6,15,26,32,34,35,36};
    unit_t candidates[3]{};sprite_t bodies[3]{};
    int types[]={7,41,64};
    item.position=xy(1024,1024);
    for(int x=0;x<13;x++)for(int y=0;y<13;y++){
        for(int i=0;i<3;i++){
            auto& c=candidates[i];c.sprite=&bodies[i];c.owner=i;
            c.status_flags=0;c.unit_finder_visited.fill(false);c.worker.powerup=nullptr;
            c.unit_type=g.get_unit_type(U(types[i]));
            c.order_type=g.get_order_type(O::Nothing);
            c.sprite->position=item.position+xy(edge[(x+4*i)%13],edge[(y+3*i)%13]);
            g.unit_finder_insert(&c,g.unit_sprite_inner_bounding_box(&c));
        }
        for(int kind:{215,218})for(int mask=0;mask<8;mask++){
            object.unit_type=g.get_unit_type(U(kind));
            int answer=0,lowest=24;
            for(int i=0;i<3;i++){
                auto* c=&candidates[i];
                g.u_set_status_flag(c,unit_t::status_flag_completed,!(mask&(1<<i)));
                if((mask&(1<<i))||(kind==215&&i==1))continue;
                xy d=c->sprite->position-item.position;
                if(d.y < -35||d.y>=35)continue;
                int first=d.x-11 < -24?d.x+11:d.x-11;
                if(first>=-24 && first<lowest){lowest=first;answer=i+1;}
            }
            auto* chosen=g.powerup_carrier235(&object);
            check(chosen==(answer?&candidates[answer-1]:nullptr),"Multi-worker priority");
            if(dump)std::cout<<"GROUP "<<x<<" "<<y<<" "<<kind<<" "<<mask<<" "<<answer<<"\n";
        }
        for(auto& c:candidates)g.unit_finder_remove(&c);
    }
    st.unit_finder_x=std::move(xs);st.unit_finder_y=std::move(ys);
    check(changed>0 && count==27000,"Powerup boundary coverage");
    if(!dump)std::cout<<"Changed "<<changed<<" of "<<count<<" pickup combinations\n";
}

static void hidden235(bool dump){
    setup();auto& g=*g_campaign;
    auto* worker=make(U::Terran_SCV,0,{760,820});
    for(int kind:{128,129,215,216,217,218,219,220,221,222,223,224,225,226,227}) {
        auto* object=make(U(kind),1,{1380,1040});
        g.move_unit(object,worker->position);g.hide_unit(object);
        g.set_unit_order(object,g.get_order_type(O::PowerupIdle));
        g.execute_hidden_unit_main_order(object);
        check(worker->worker.powerup==object&&g.us_hidden(object)&&object->ctf_carrier105==worker,"Hidden objective first-tick pickup");
        check(object->order_type->id==O::Nothing&&worker->carrying_flags==4,"Missing pickup order");
        g.drop_carried_items(worker);
        g.move_unit(object,{1380,1040});
        g.hide_unit(object);
        bool flag=kind==215;
        g.set_unit_order(object,g.get_order_type(flag?O::UnusedPowerup:O::PowerupIdle));
        object->remaining_build_time=0;object->order_state=0;
        g.execute_hidden_unit_main_order(object);
        if(dump)std::cout<<"ITEM "<<kind<<" "<<int(object->order_type->id)<<" "<<int(object->order_state)<<" "<<object->remaining_build_time<<" "<<g.us_hidden(object)<<"\n";
        check(!g.us_hidden(object)&&!object->ctf_carrier105,"Unclaimed item stayed hidden");
        if(flag) {
            check(object->remaining_build_time==337&&object->order_state==1,"Dropped flag countdown");
            for(int i=0;i<337;i++)g.order_flag105(object,true);
            check(object->order_type->id==O::UnusedPowerup && !object->remaining_build_time,"Early flag return");
            g.order_flag105(object,true);
            check(object->order_type->id==O::PowerupIdle&&object->position==object->building.powerup.origin,"Late flag return");
        }
        g.move_unit(object,{1440,1360});
    }
    auto* passenger=make(U::Terran_Marine,1,{840,530});
    g.hide_unit(passenger);
    for(int owner:{1,11})for(int timer:{0,1,2,8,255}){
        passenger->owner=owner;
        g.u_set_status_flag(passenger,unit_t::status_flag_loaded);
        passenger->order_type=g.get_order_type(O::Pickup4);passenger->order_process_timer=timer;
        g.u_unset_status_flag(passenger,unit_t::status_flag_order_not_interruptible);
        g.u_unset_status_flag(passenger,unit_t::status_flag_iscript_nobrk);
        g.execute_hidden_unit_main_order(passenger);
        if(dump)std::cout<<"RIDE "<<owner<<" "<<timer<<" "<<int(passenger->order_type->id)<<" "<<int(passenger->order_process_timer)<<"\n";
        check(passenger->order_type->id==(owner==11&&!timer?O::Nothing:O::Pickup4),"Hidden neutral passenger");
    }
    passenger->owner=1;
    g.u_unset_status_flag(passenger,unit_t::status_flag_loaded);g.show_unit(passenger);
    auto* ship=make(U::Terran_Dropship,1,{1480,1240});
    ship->order_target.unit=passenger;
    g.u_set_status_flag(ship,unit_t::status_flag_disabled);
    auto& rules=const_cast<game_state&>(g.game_st);
    for(int legacy:{1,0}) {
        rules.retail_parity235=!legacy;
        passenger->order_type=g.get_order_type(O::Pickup4);
        passenger->order_target.unit=nullptr;
        passenger->order_target.pos=xy(708,1100);
        g.order_pickup_wait(passenger);
        check((passenger->order_target.unit==ship)==bool(legacy),"Invalid matched pickup retained");
        check(passenger->order_target.pos==xy(708,1100),"Pickup lost destination");
    }
}
int main(int argc,char** argv)try{
    std::string p=argv[1];
    open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    edges235(argc>2);hidden235(argc>2);
    if(argc==2)std::cout<<"PASS "<<checks<<" item, flag and pickup checks\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
