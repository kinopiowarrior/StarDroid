#include <map>
// Stale cast, assignment and local response tests. Stock data supplied separately.
#define main other_trigger_fixture_main
#include "native_ums_triggers89.cpp"
#undef main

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
    int rejected=0,accepted=0;
    for(int i:{1,9,12,34,45,46,63,67})actors[i]=make(U(i),0,{550,480});
    for(int i:{0,1,8,106}){targets[i]=make(U(i),1,{1410,1490});targets[i]->sprite->visibility_flags=255;}
    for(auto pair:std::map<int,int>{{115,1},{113,12},{120,45},{121,45},{143,9},{145,46},{180,34},{185,34},{141,9},{148,67},{182,63},{184,63}}) {
        int order=pair.first;int caster=pair.second;
        for(int kind:{228,0,1,8,106}) {
            if(kind==228&&(order==182||order==184))continue;
            if(order==184&&kind!=1)continue;
            for(int state=0;state<3;state++) {
                if(kind==228&&state)continue;
                auto* a=actors[caster];auto* target=targets[kind];
                silence();g.error_text.clear();
                if(target) {
                    if(state)g.u_set_status_flag(target,unit_t::status_flag_invincible);
                    else g.u_unset_status_flag(target,unit_t::status_flag_invincible);
                    target->stasis_timer=state==2?20:0;
                }
                a->energy=fp8::integer(200);
                // Test already-active orders. Clear the Dark Archon's initial
                // merge animation lock before installing the test order.
                g.u_unset_status_flag(a,unit_t::status_flag_order_not_interruptible);
                g.u_unset_status_flag(a,unit_t::status_flag_iscript_nobrk);
                g.set_unit_order(a,g.get_order_type(Orders(order)),target);
                check(a->order_type->id==Orders(order) && a->order_target.unit==target,"set active order");
                int expect=(state || kind==228 || !g.spell_order_valid(a))?876:-1;
                if(kind==228 && order==141)expect=880;
                if(kind==228 && order==148)expect=899;
                if(kind==106 && !state && (order==141 || order==148 || order==182))expect=877;
                switch(order){
                    case 141:g.order_CastDefensiveMatrix(a);break;
                    case 148:g.order_CastHallucination(a);break;
                    case 182:g.order_CastMindControl(a);break;
                    case 184:g.order_Feedback(a);break;
                    default:g.order_Spell(a);break;
                }
                if(expect>0) {
                    ++rejected;
                    check(g.error_text==g.stat_name(expect-1),"wrong late error text");
                    int id=caster==45||caster==46 ? 1 : caster==63||caster==67 ? 3 : 2;
                    check(active_sound()==id,"wrong late error audio");
                } else {
                    ++accepted;
                    check(g.error_text.empty(),"unexpected error for valid spell");
                }
                int err=expect;
                printf("late %d %d %d %s %d %d\n",order,caster,kind,state==0?"validity":state==1?"invincible":"stasis",err,active_sound());
            }
        }
    }
    check(rejected==116 && accepted==29,"late target totals");
    silence();g.error_text.clear();
    auto* z=targets.at(0);
    g.on_invalid_cast227(z,876);check(g.error_text.empty()&&active_sound()==-1,"foreign caster error");
    g.spectator=true;g.on_invalid_cast227(actors.at(1),876);g.spectator=false;
    check(g.error_text.empty()&&active_sound()==-1,"observer error");
    g.playback100.active=true;g.on_invalid_cast227(actors.at(1),876);g.playback100.active=false;
    check(g.error_text.empty()&&active_sound()==-1,"replay error");
    auto& rules=const_cast<game_state&>(g.game_st);
    rules.retail_parity227=false;
    g.set_unit_order(actors.at(9),g.get_order_type(Orders::CastDefensiveMatrix),(unit_t*)nullptr);
    g.order_CastDefensiveMatrix(actors.at(9));
    check(g.error_text.empty()&&active_sound()==-1,"pre-227 special movement");
    rules.retail_parity227=true;
    g.st.players[2].controller=player_t::controller_computer_game;
    g.st.alliances[2][1]=g.st.alliances[1][2]=0;
    auto* vessel=make(U(9),2,{810,960});
    vessel->military_home_region223=1;vessel->energy=fp8::integer(200);
    auto* enemy=make(U(67),1,{1000,960});
    enemy->sprite->visibility_flags=255;
    check(g.has_order_ai223(vessel),"missing AI controller");
    for(int i=0;i<44;++i){g.st.tech_researched[2][TechTypes(i)]=true;g.st.game->tech_available[2][TechTypes(i)]=true;}
    auto valid=[&](Orders order,unit_t* target){
        auto* old=vessel->order_type;auto orig=vessel->order_target;
        vessel->order_type=g.get_order_type(order);vessel->order_target.unit=target;
        bool pass=g.spell_order_valid(vessel);vessel->order_type=old;vessel->order_target=orig;
        return pass;
    };
    auto emp=Orders::CastEMPShockwave;
    check(valid(emp,nullptr)&&valid(Orders::CastEnsnare,nullptr)&&
        !valid(Orders::CastStasisField,nullptr)&&!valid(Orders::CastPlague,nullptr),"lost target rules");
    enemy->energy=enemy->shield_points=fp8::integer(100)-1_fp8;
    check(!valid(emp,enemy),"fractional EMP cutoff");
    ++enemy->energy.raw_value;
    check(valid(emp,enemy),"100 energy");
    g.u_set_status_flag(enemy,unit_t::status_flag_hallucination);
    check(!valid(emp,enemy),"hallucination energy");
    ++enemy->shield_points.raw_value;check(valid(emp,enemy),"100 shields");
    g.u_unset_status_flag(enemy,unit_t::status_flag_hallucination);
    enemy->plague_timer=enemy->ensnare_timer=enemy->irradiate_timer=enemy->parasite_flags=enemy->lockdown_timer=1;
    for(auto order:{Orders::CastPlague,Orders::CastEnsnare,Orders::CastIrradiate,Orders::CastParasite,Orders::CastStasisField})
        check(!valid(order,enemy),"AI already affected target");
    rules.retail_parity227=false;
    check(valid(Orders::CastPlague,enemy),"pre-227 AI behavior");
    rules.retail_parity227=true;
    auto* craft=targets.at(8);
    g.u_unset_status_flag(craft,unit_t::status_flag_invincible);
    craft->stasis_timer=0;craft->lockdown_timer=1;
    check(!valid(Orders::CastLockdown,craft),"repeat lockdown");
    craft->lockdown_timer=0;check(valid(Orders::CastLockdown,craft),"renewed lockdown");
    enemy->plague_timer=enemy->ensnare_timer=enemy->irradiate_timer=enemy->parasite_flags=enemy->lockdown_timer=0;
    check(g.ai_area_spell(vessel,emp),"valid AI EMP should be scheduled");
    check(vessel->order_type->id==emp && vessel->order_target.unit==enemy && g.spell_order_valid(vessel),"AI EMP target lock");
    enemy->energy=enemy->shield_points=0_fp8;
    check(!g.spell_order_valid(vessel),"AI EMP should cancel after depletion");
    g.order_Spell(vessel);
    check(vessel->energy==fp8::integer(200)&&vessel->order_type->id!=emp,"energy on cancelled order");
    std::cout<<"PASS "<<checks<<" cast checks across 145 late orders, local errors, AI and prior rules\n";
    return 0;
}catch(std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
