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
    for(int i:{124,144,146,162}){
        auto* u=make(U(i),0,{1120,976});g.u_unset_status_flag(u,unit_t::status_flag_disabled);actors.push_back(u);
    }
    for(int i:{0,1,2,3,5,7,8,9,11,12,13,15,16,17,23,24,25,27,28,29,30,32,34,35,36,37,38,39,40,41,42,43,44,45,46,47,50,53,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,79,83,84,85,86,88,89,97,98,99,100,103,104,106,107,109,110,111,113,125,130,131,149,154,156,157,176,188}){
        auto* u=make(U(i),i>=176?11:1,{1160,1240});u->sprite->visibility_flags=255;
        targets.push_back(u);
    }
    auto test=[&](unit_t* a,unit_t* target,int mode,Orders o,bool needsUnit,int energy){
        if(scenario==5)energy=0;if (second)choose({a,second});else choose({a}); if (scenario==6)a->lockdown_timer=60; if(scenario==12)a->stasis_timer=60; g.error_text.clear();a->energy=fp8::integer(energy);
        g.pending_spell_unit=needsUnit;g.pending_spell_order=o;
        g.start_target(play_ui::targ_t(mode));g.pending_tower_attack97=int(o)==19;if(target)g.screen_pos=target->position-xy(320,240);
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

    for(auto* a:actors){
        auto ask=[&](int sc,unit_t* t){scenario=sc;test(a,t,g.T_ATTACK,Orders::TowerAttack,true,0);};
        ask(0,nullptr);
        for(auto* t:targets){
            if(g.select_get_unit_at(t->position)!=t)continue;
            auto flags=t->status_flags;
            ask(0,t);ask(6,t);
            g.u_set_status_flag(t,unit_t::status_flag_invincible);
            ask(3,t);t->stasis_timer=40;ask(4,t);t->stasis_timer=0;t->status_flags=flags;
            auto prev=t->owner;t->owner=0;ask(1,t);t->owner=prev;
        }
    }
    for(auto* a:actors)for(auto* t:targets){
        if(!g.ut_building(t)||g.select_get_unit_at(t->position)!=t)continue;
        g.fog_player=0;
        for(auto& tile:g.st.tiles){tile.explored&=~1;tile.visible|=1;}
        t->sprite->visibility_flags=1;g.snapshot_fog_sprite(t->sprite,t);t->sprite->visibility_flags=0;
        scenario=7;test(a,t,g.T_ATTACK,Orders::TowerAttack,true,0);
        g.fog_player=-1;t->sprite->visibility_flags=255;
    }
    for(int op:{41,85})for(int first:{125,11,42,69})for(int second:{125,11,69}){
        if(op==41 && (first!=125||second!=125))continue;
        setup();auto& sim=*g_campaign;
        sim.st.players[2].controller=player_t::controller_computer_game;
        sim.st.upgrade_levels[2][UpgradeTypes::Ventral_Sacs]=1;
        auto* mar=make(U(0),2,{1024,1024});
        auto* near=make(U(first),2,{832,1024});
        auto* far=make(U(second),2,{1216,1024});
        // Put the collision intervals into the same order on both engines.
        sim.move_unit(mar,{1024,1024});
        // Restrict both spatial indices to the same three objects. Irrelevant
        // map units can change which edge is visited first on an exact tie.
        std::vector<unit_t*> remove;
        for(auto* q:ptr(sim.st.visible_units))if(q!=mar&&q!=near&&q!=far)remove.push_back(q);
        for(auto* q:remove)sim.unit_finder_remove(q);
        auto reset=near->status_flags;
        for(int variant=0;variant<6;variant++){
            near->status_flags=reset;near->lockdown_timer=variant==2?5:0;
            if(variant==1)sim.u_set_status_flag(near,unit_t::status_flag_disabled);
            if(variant==3)sim.u_set_status_flag(near,unit_t::status_flag_hallucination);
            if(variant==4)sim.u_unset_status_flag(near,unit_t::status_flag_completed);
            if(variant==5)sim.u_set_status_flag(mar,unit_t::status_flag_burrowed);
            for(int x:{-160,-150,-140,-120,-100,100,120,140,150,160})
            for(int y:{0,84,106,125})for(int j:{-1,0,1}){
                sim.move_unit(near,mar->position+xy(x,y));
                sim.move_unit(far,mar->position+xy(x<0?150+j:-150-j,0));
                sim.set_unit_order(mar,sim.get_order_type(Orders::Stop));
                auto& rules=const_cast<game_state&>(sim.game_st);
                rules.retail_parity228=false;
                sim.script_board226(2,sim.square_at(mar->position,22),0,op==41);
                auto* prev=mar->order_target.unit;
                int old=mar->order_type->id==Orders::EnterTransport?(prev==near?1:prev==far?2:-1):0;
                rules.retail_parity228=true;
                sim.set_unit_order(mar,sim.get_order_type(Orders::Stop));
                sim.script_board226(2,sim.square_at(mar->position,22),0,op==41);
                printf("l %d\n",old);
                auto* picked=mar->order_target.unit;
                int actual=mar->order_type->id==Orders::EnterTransport?(picked==near?1:picked==far?2:-1):0;
                printf("r %d %d %d",op,variant,actual);
                for(auto* u:{near,far,mar}) {
                    auto bb=u->unit_finder_bounding_box;
                    printf(" %d %u %d %d %d %d %d %d",int(u->unit_type->id),unsigned(u->status_flags),u->position.x,u->position.y,bb.from.x,bb.to.x,bb.from.y,bb.to.y);
                }
                auto edges=[&](auto& axis){
                    check(axis.size()==6,"unexpected indexed object");
                    for(auto& e:axis)printf(" %d",e.u==near?1:e.u==far?2:3);
                };
                edges(sim.st.unit_finder_x);edges(sim.st.unit_finder_y);
                printf("\n");
            }
        }
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
