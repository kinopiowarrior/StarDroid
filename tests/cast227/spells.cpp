// Command packets, indexed artwork and the replay viewer using supplied stock game data.
#define main other_trigger_fixture_main
#include "native_ums_triggers89.cpp"
#undef main

int main(int argc,char** argv)try{
    std::string p=argv[1];
    open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    setup(); auto& g=*g_campaign;
    for(int i=0;i<228;++i) {
        auto* t=g.get_unit_type(U(i));printf("u %d %u %u %d %d %d %d %d %d %d %d\n",i,unsigned(t->flags),unsigned(t->group_flags),int(t->hitpoints.raw_value),int(t->space_required),int(t->space_provided),int(t->right_click_action),int(WeaponTypes(t->ground_weapon)),int(WeaponTypes(t->air_weapon)),t->target_acquisition_range,t->armor);
    }
    for(int i=0;i<130;++i){
        auto* w=g.get_weapon_type(WeaponTypes(i));printf("w %d %d %d %d %d\n",i,w->target_flags,w->target_error_message,w->min_range,w->max_range);
    }
    for(int i=0;i<189;++i){
        auto* o=g.get_order_type(Orders(i));printf("o %d %d %d %d %d\n",i,int(g.order_uses_weapon_targeting101(o)),int(g.order_weapon168(o)),int(g.order_tech168(o)),int(o->target_order));
    }
    for(int i=0;i<44;++i)printf("e %d %d\n",i,g.get_tech_type(TechTypes(i))->energy_cost);
    for(int i:{1,2,3,138,139,140,156,157,158}) printf("a %d %s\n",i,g.sound_filenames.at(i).c_str());

    g.st.players[2].controller=player_t::controller_computer_game;
    g.st.alliances[2][1]=g.st.alliances[1][2]=0;
    for(int i=0;i<228;i++)printf("s %d %d\n",i,int(g.get_unit_type(U(i))->has_shield));
    auto* base=make(U(0),1,{1060,1040});
    auto* original_type=base->unit_type;
    for(int player:{0,2}) {
        std::map<int,unit_t*> actors;
        for(int i:{1,9,12,34,45,46,60,63,67,71}) {
            auto* u=make(U(i),player,{530,720});
            actors[i]=u;
            if(player==2)u->military_home_region223=1;
        }
        for(int ord:{113,115,119,120,121,122,143,144,145,146,147,180,181,185,186,142}) {
            auto* order=g.get_order_type(Orders(ord));
            auto* spell=g.find_spell(g.order_tech168(order));
            check(spell && actors.count(int(spell->caster)),"no stock caster");
            auto* actor=actors.at(int(spell->caster));
            auto old=actor->order_type;auto ot=actor->order_target;
            actor->order_type=order;
            for(int k=0;k<=228;k++) {
                auto* t=k<228?base:nullptr;
                if(t){
                    t->unit_type=g.get_unit_type(U(k));
                    t->hp=t->unit_type->hitpoints;
                }
                for(int scenario=0;scenario<16;scenario++) {
                    if(scenario>0 && !t)continue;
                    if(t){
                        t->status_flags=1|(g.ut_building(t)?2:0)|((t->unit_type->flags&4)?4:0)|
                            (g.ut_invincible(t)?0x4000000:0);
                        t->owner=scenario==1?player:1;
                        t->irradiate_timer=scenario==3?20:0;
                        t->ensnare_timer=scenario==4?20:0;
                        t->parasite_flags=scenario==5?1:0;
                        t->plague_timer=scenario==6?40:0;
                        t->lockdown_timer=scenario==7?10:0;
                        t->maelstrom_timer=scenario==8?10:0;
                        if(scenario==2)g.u_set_status_flag(t,unit_t::status_flag_invincible);
                        if(scenario==9)g.u_set_status_flag(t,unit_t::status_flag_hallucination);
                        if(scenario==10)g.u_set_status_flag(t,unit_t::status_flag_disabled);
                        t->energy=fp8::integer(scenario==11?99:scenario==12?100:0);
                        t->shield_points=fp8::integer(scenario==13?99:scenario==14?100:0);
                        if(scenario==15)t->parasite_flags=1<<player;
                    }
                    actor->order_target.unit=t;
                    actor->order_target.pos=base->position;
                    bool valid=g.spell_order_valid(actor);
                    printf("v %d %d %d %d %d %d %d %d %d %d %d\n",player,int(actor->unit_type->id),ord,k,scenario,
                        int(g.has_order_ai223(actor)),t?int(t->status_flags):0,t?t->owner:1,t?int(t->energy.raw_value):0,
                        t?int(t->shield_points.raw_value):0,int(valid));
                }
            }
            actor->order_type=old;actor->order_target=ot;base->unit_type=original_type;
        }
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
