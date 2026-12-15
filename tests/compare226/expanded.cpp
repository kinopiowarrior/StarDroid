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
int main(int argc,char** argv)try{
    std::string p=argv[1];
    open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    setup(); auto& g=*g_campaign;
    for(int i=0;i<228;++i) {
        auto* t=g.get_unit_type(U(i));auto d=t->dimensions;
        printf("b %d %d %d %d %d\n",i,d.from.x,d.from.y,d.to.x,d.to.y);printf("u %d %u %u %d %d %d %d %d %d %d %d\n",i,unsigned(t->flags),unsigned(t->group_flags),int(t->hitpoints.raw_value),int(t->space_required),int(t->space_provided),int(t->right_click_action),int(WeaponTypes(t->ground_weapon)),int(WeaponTypes(t->air_weapon)),t->target_acquisition_range,t->armor);
    }
    for(int i=0;i<130;++i){
        auto* w=g.get_weapon_type(WeaponTypes(i));printf("w %d %d %d %d %d\n",i,w->target_flags,w->target_error_message,w->min_range,w->max_range);
    }
    for(int i=0;i<189;++i){
        auto* o=g.get_order_type(Orders(i));printf("o %d %d %d %d %d\n",i,int(g.order_uses_weapon_targeting101(o)),int(g.order_weapon168(o)),int(g.order_tech168(o)),int(o->target_order));
    }
    for(int i=0;i<44;++i)printf("e %d %d\n",i,g.get_tech_type(TechTypes(i))->energy_cost);
    for(int i:{1,2,3,138,139,140,156,157,158}) printf("a %d %s\n",i,g.sound_filenames.at(i).c_str());
    int scenario=0;unit_t* second=nullptr;
    for(int i=0;i<44;++i){g.st.tech_researched[0][TechTypes(i)]=true;g.st.game->tech_available[0][TechTypes(i)]=true;}
    g.st.alliances[0][1]=0;g.st.alliances[1][0]=0;
    std::vector<unit_t*> actors,targets;
    for(int i:{0,1,2,5,7,9,11,12,34,41,45,46,63,64,67,71,60,69,106,125,42,107,65,8,47,62,50,72,83,73,39,38,37,43,44,3,103,32,70,66,58,25,30})actors.push_back(make(U(i),0,{480,460}));
    unit_t* cc=nullptr;
    for(auto* a:actors){
        if(g.unit_is(a,U::Terran_Command_Center))cc=a;
        if(g.unit_is(a,U::Terran_Comsat_Station))cc->building.addon=a;
        if(g.unit_is(a,U::Zerg_Lurker))g.u_set_status_flag(a,unit_t::status_flag_burrowed);
    }
    g.st.upgrade_levels[0][UpgradeTypes::Ventral_Sacs]=1;
    for(int i:{0,1,2,5,7,8,9,12,13,15,16,20,24,32,34,35,36,37,38,39,41,42,43,45,47,48,50,51,53,55,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,79,83,84,85,86,88,89,97,98,99,100,103,104,106,107,109,110,111,113,125,130,131,149,154,156,157,176,188}){
        auto* u=make(U(i),i>=176?11:1,{1230,1110});u->sprite->visibility_flags=255;
        targets.push_back(u);
    }
    auto test=[&](unit_t* a,unit_t* target,int mode,Orders o,bool needsUnit,int energy){
        if(scenario==5)energy=0;if (second)choose({a,second});else choose({a}); if (scenario==6)a->lockdown_timer=60; if(scenario==12)a->stasis_timer=60; g.error_text.clear();a->energy=fp8::integer(energy);
        g.pending_spell_unit=needsUnit;g.pending_spell_order=o;
        g.start_target(play_ui::targ_t(mode));if(target)g.screen_pos=target->position-xy(320,240);
        g.issue_target(target?target->position:xy(200,200),!target);auto pkt=last_packet();
        int actual=pkt.empty()?-1:pkt[0]==204?pkt[11]:pkt[0]==21?pkt[9]:pkt[0]+300;
        int err=g.error_text.empty()?-1:0;if(!g.error_text.empty())for(int i=840;i<1500;++i)if(g.error_text==g.stat_name(i)){err=i+1;break;}
        if(err==876 && (int(o)==145||int(o)==120)){
            int e=g.cursor_error226(a,scenario==7?target->position:xy(200,200),scenario==7?nullptr:target,scenario==7?target->unit_type->id:U::None);
            if(e>0 && g.error_text==g.stat_name(e-1))err=e;
        }
        if (err==864 && g.error_text==g.stat_name(863+g.advisor_race(a->unit_type)))err+=g.advisor_race(a->unit_type);
        printf("p %d %d %d %d %d %d %d\n",a->sprite->position.x,a->sprite->position.y,target?target->sprite->position.x:200,target?target->sprite->position.y:200,second?int(second->unit_type->id):228,second?second->sprite->position.x:0,second?second->sprite->position.y:0);
        printf("t %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",scenario,int(a->unit_type->id),int(o),mode,target?int(target->unit_type->id):228,target?target->owner:0,target?int(target->status_flags):0,target?int(target->hp.raw_value):0,energy,actual,err,int(pkt.size()),int(a->status_flags),target?target->stasis_timer:0);a->lockdown_timer=0;a->stasis_timer=0;
    };
    auto round=[&](unit_t* t){
        if(t&&g.select_get_unit_at(t->position)!=t)return;
        for(auto* a:actors){
            int actor=int(a->unit_type->id);
            if(actor==7||actor==41||actor==64)test(a,t,g.T_GATHER,Orders::Harvest1,false,0);
            if(actor==7)test(a,t,g.T_REPAIR,Orders::Repair,true,0);
            if(actor==125)test(a,t,g.T_LOAD,Orders::PickupBunker,true,0);
            if(actor==11||actor==69||actor==42){
                test(a,t,g.T_LOAD,Orders::PickupTransport,true,0);
                test(a,t,g.T_UNLOAD,Orders::MoveUnload,false,0);
            }
            if(actor==0||actor==5||actor==12||actor==2||actor==65||actor==8||actor==47||actor==62||actor==50||actor==72||actor==83||actor==39||actor==38||actor==37||actor==43||actor==44||actor==3||actor==103||actor==32||actor==70||actor==66||actor==58||actor==25||actor==30)test(a,t,g.T_ATTACK,Orders::AttackDefault,true,0);
            for(int i=0;i<44;++i)if(auto* s=g.find_spell(TechTypes(i)))if(s->caster==a->unit_type->id)
                test(a,t,g.T_SPELL,s->order,s->targ_unit,200);
        }
    };
    for(auto* t:targets){scenario=0;
        round(t);t->hp=t->hp/2;round(t);
        if(int(t->unit_type->id)<176) {
            int prev=t->owner;
            if (!g.ut_building(t)) {
                g.u_set_status_flag(t,unit_t::status_flag_hallucination);scenario=15;round(t);g.u_unset_status_flag(t,unit_t::status_flag_hallucination);
            }
            auto detect=t->detected_flags;t->owner=0;t->detected_flags|=1;scenario=0;round(t);
            auto oldhp=t->hp;
            scenario=11;t->hp=t->unit_type->hitpoints;round(t);t->hp=oldhp;
            auto flags=t->status_flags;
            if (g.unit_is(t,U::Zerg_Zergling)){scenario=16;g.u_set_status_flag(t,unit_t::status_flag_burrowed);round(t);t->status_flags=flags;}
            if(g.ut_building(t)){scenario=1;t->status_flags &= ~1;round(t);t->status_flags=flags;}
            t->owner=prev;t->detected_flags=detect;
            scenario=2;t->status_flags|=0x4000000;round(t);
            scenario=3;t->stasis_timer=60;round(t);t->stasis_timer=0;t->status_flags=flags;
            scenario=4;t->hp=t->hp/2;round(t);
            scenario=5;round(t);
            if(g.unit_is(t,U::Terran_Command_Center)){for(int hp:{749,750,751}){scenario=17;t->hp=fp8::integer(hp);round(t);}}
            if(g.unit_is(t,U::Terran_Marine)||g.unit_is(t,U::Terran_Vulture)){
                scenario=6;round(t);scenario=12;round(t);
            }
        }
    }
    scenario=0;round(nullptr);
    scenario=5;round(nullptr);
    auto* marine=make(U::Terran_Marine,1,{1600,1400});marine->sprite->visibility_flags=255;
    for(auto* actor:actors)if(int(actor->unit_type->id)==25||int(actor->unit_type->id)==30||int(actor->unit_type->id)==103){
        for(int d:{600,150,48}){
            scenario=d==600?19:d==150?20:21;
            g.move_unit(actor,marine->position-xy(d,0));
            test(actor,marine,g.T_ATTACK,Orders::AttackDefault,true,0);
            g.move_unit(actor,xy(480,460));
        }
    }
    // Ordered pairs. A stationary member may be out of range when a mobile member is valid.
    auto* air=make(U::Terran_Wraith,1,{1450,1150});air->sprite->visibility_flags=255;
    for(auto* a:actors)for(auto* b:actors){
        auto attack=[](int n){return n==0||n==2||n==5||n==25||n==30||n==103||n==47||n==8||n==72||n==83||n==39||n==62||n==65;};
        if(a==b||!attack(int(a->unit_type->id))||!attack(int(b->unit_type->id)))continue;
        scenario=22;second=b;
        for(auto* tgt:{marine,air,(unit_t*)nullptr})test(a,tgt,g.T_ATTACK,Orders::AttackDefault,true,0);
        second=nullptr;
    }
    for(auto* actor:actors)if(g.unit_is(actor,U::Terran_SCV)){actor->hp=fp8::integer(20);actor->sprite->visibility_flags=1;scenario=18;test(actor,actor,g.T_REPAIR,Orders::Repair,true,0);}
    for(auto* actor:actors)if(g.unit_is(actor,U::Terran_Bunker)||g.unit_is(actor,U::Zerg_Overlord)){
        auto* tile=make(U::Terran_Command_Center,1,{1700,1730});g.fog_player=0;
        for(auto& t:g.st.tiles){t.explored&=~1;t.visible|=1;}
        tile->sprite->visibility_flags=1;g.snapshot_fog_sprite(tile->sprite,tile);tile->sprite->visibility_flags=0;
        scenario=7;test(actor,tile,g.T_LOAD,g.unit_is(actor,U::Terran_Bunker)?Orders::PickupBunker:Orders::PickupTransport,true,0);
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
