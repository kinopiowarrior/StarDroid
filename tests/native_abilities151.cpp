// Data-free behavioral regression: real engine units, tech gates and cloak actions.
// The runner includes the exact production command preflight and stock spell table.
#include "actions.h"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace bwgame;
static void need151(bool ok, const char* why) { if (!ok) throw std::runtime_error(why); }
struct harness151 : action_functions {
    using action_functions::action_functions;
    int my_player = 0;
    std::vector<unit_t*> current_selection;
    unit_t* get_unit(unit_t* u) { return u; }
    enum cmd_act { C_RECHARGE, C_SPELL, C_CLOAK };
    struct cmd_t { cmd_act act; TechTypes tech; };
#include "production151.inc"
};
struct fixture151 {
    std::unique_ptr<global_state> global{new global_state{}};
    std::unique_ptr<game_state> game{new game_state{}};
    std::unique_ptr<state> world{new state{}};
    action_state actions;
    std::unique_ptr<harness151> ui;
    fixture151() {
        world->global = global.get(); world->game = game.get();
        global->order_types.vec.resize(189);
        for (size_t i=0; i<189; ++i) global->order_types.vec[i].id = Orders(i);
        game->unit_types.vec.resize(228); game->tech_types.vec.resize(44);
        for (size_t i=0; i<228; ++i) game->unit_types.vec[i].id = UnitTypes(i);
        for (size_t i=0; i<44; ++i) {
            auto id=TechTypes(i); game->tech_types.vec[i].id=id;
            game->tech_types.vec[i].energy_cost=25;
            game->tech_available[0][id]=1; world->tech_researched[0][id]=1;
        }
        ui.reset(new harness151(*world,actions));
    }
    std::vector<std::unique_ptr<unit_t>> units;
    unit_t& unit(UnitTypes id, bool hero=false) {
        void* storage=::operator new(sizeof(unit_t));std::memset(storage,0,sizeof(unit_t));
        units.emplace_back(new(storage) unit_t);auto& u=*units.back();u.owner=0;u.unit_type=&game->unit_types.vec[size_t(id)];
        if(hero)game->unit_types.vec[size_t(id)].flags=unit_type_t::flag_hero;
        u.status_flags=unit_t::status_flag_completed;
        u.order_type=&global->order_types.vec[size_t(Orders::Guard)];
        u.secondary_order_type=&global->order_types.vec[size_t(Orders::Nothing)];
        u.energy=fp8::integer(250); u.vulture.spider_mine_count=3;
        return u;
    }
    void select(std::initializer_list<unit_t*> units) {
        ui->current_selection.assign(units);
        actions.selection[0].clear();for(auto* u:units)actions.selection[0].push_back(u);
    }
};
static void cloak151() {
    using U=UnitTypes;using T=TechTypes;using O=Orders;
    for(auto type:{U::Terran_Ghost,U::Hero_Sarah_Kerrigan,U::Hero_Samir_Duran,
                  U::Hero_Alexei_Stukov,U::Hero_Infested_Duran,U::Hero_Infested_Kerrigan,
                  U::Terran_Wraith,U::Hero_Tom_Kazansky}) {
        fixture151 f;auto& ui=*f.ui;
        bool hero=type!=U::Terran_Ghost&&type!=U::Terran_Wraith;
        auto& unit=f.unit(type,hero);f.select({&unit});
        T tech=ui.unit_is_wraith(&unit)?T::Cloaking_Field:T::Personnel_Cloaking;
        if(hero)f.world->tech_researched[0][tech]=0;
        harness151::cmd_t cmd{harness151::C_CLOAK,tech};bool shortage=false;
        need151(ui.selected_command_has_energy125(cmd,&shortage),"Cloak rejected ready unit or innate hero");
        need151(ui.action_cloak(0),"Cloak action did not report success");
        need151(ui.unit_cloak_active151(&unit)&&unit.energy==fp8::integer(225),"Cloak state/cost incorrect");
        for(int i=0;i<20;++i) {
            need151(ui.selected_command_has_energy125(cmd,&shortage)&&!shortage,"Fade-in falsely reported energy");
            need151(!ui.action_cloak(0),"Duplicate cloak applied twice");
        }
        need151(unit.energy==fp8::integer(225),"Duplicate cloak charged energy repeatedly");
        ui.u_set_status_flag(&unit,unit_t::status_flag_requires_detector);
        unit.energy=0_fp8;
        need151(ui.selected_command_has_energy125(cmd,&shortage)&&!shortage,"Active cloak with zero energy reported shortage");
        need151(ui.action_decloak(0)&&!ui.unit_cloak_active151(&unit),"Free decloak failed");
        need151(ui.selected_command_has_energy125(cmd,&shortage)&&!shortage,"Pending decloak mislabeled as low energy");
        // Simulate completed secondary-order/visibility update, retaining the fade-out bit.
        ui.set_secondary_order(&unit,ui.get_order_type(O::Nothing));
        ui.u_unset_status_flag(&unit,unit_t::status_flag_requires_detector);
        ui.u_set_status_flag(&unit,unit_t::status_flag_cloaked);
        need151(!ui.unit_cloak_active151(&unit),"Fade-out kept Decloak command active");
        need151(!ui.selected_command_has_energy125(cmd,&shortage)&&shortage,"True empty energy did not reject recast");
        unit.energy=fp8::integer(25);
        need151(ui.selected_command_has_energy125(cmd,&shortage)&&ui.action_cloak(0),"Valid recast blocked during fade-out");
        need151(unit.energy==0_fp8,"Exact-energy recast charged incorrectly");
        std::cout<<"PASS cloak/decloak/recast and duplicate suppression unit "<<int(type)<<'\n';
    }
    fixture151 f;auto& ghost=f.unit(U::Terran_Ghost);auto& wraith=f.unit(U::Terran_Wraith);
    ghost.energy=0_fp8;wraith.energy=fp8::integer(25);f.select({&ghost,&wraith});
    need151(f.ui->selected_command_has_energy125({harness151::C_CLOAK,T::Personnel_Cloaking}),"Mixed group cloak blocked");
    need151(f.ui->action_cloak(0)&&!f.ui->unit_cloak_active151(&ghost)&&f.ui->unit_cloak_active151(&wraith),"Mixed group cloak used wrong tech/unit");
    std::cout<<"PASS mixed Ghost/Wraith group\n";
}
static void all_spells151() {
    fixture151 f;auto& ui=*f.ui;size_t n;const auto* spells=ui.spells(n);unsigned tested=0;
    for(size_t i=0;i<n;++i) {
        auto spell=spells[i];if(spell.tech==TechTypes::None)continue;
        auto& empty=f.unit(spell.caster);auto& ready=f.unit(spell.caster);
        empty.energy=0_fp8;ready.energy=fp8::integer(25);f.select({&empty,&ready});
        harness151::cmd_t cmd{harness151::C_SPELL,spell.tech};bool shortage=false;
        if(!ui.selected_command_has_energy125(cmd,&shortage)) throw std::runtime_error(std::string("Ready mixed group blocked: ")+spell.label);
        ready.energy=fp8::integer(25)-fp8::from_raw(1);
        need151(!ui.selected_command_has_energy125(cmd,&shortage)&&shortage,"Fractional insufficient energy accepted");
        ready.energy=fp8::integer(25);empty.lockdown_timer=ready.lockdown_timer=1;
        need151(!ui.selected_command_has_energy125(cmd,&shortage)&&!shortage,"Disabled spell reported false energy shortage");
        empty.lockdown_timer=ready.lockdown_timer=0;
        f.game->tech_available[0][spell.tech]=0;
        need151(!ui.selected_command_has_energy125(cmd,&shortage)&&!shortage,"Unavailable spell reported false energy shortage");
        f.game->tech_available[0][spell.tech]=1;
        std::cout<<"PASS spell "<<spell.label<<" group, exact/fractional energy and disabled gates\n";++tested;
    }
    need151(tested==25,"Stock spell table coverage changed");
    // Hero-specific spells use the same real availability gate without research.
    for(auto pair:{std::pair<UnitTypes,TechTypes>{UnitTypes::Hero_Infested_Kerrigan,TechTypes::Psionic_Storm},
                   {UnitTypes::Hero_Infested_Kerrigan,TechTypes::Ensnare},
                   {UnitTypes::Hero_Infested_Kerrigan,TechTypes::Consume},
                   {UnitTypes::Hero_Infested_Duran,TechTypes::Consume},
                   {UnitTypes::Hero_Magellan,TechTypes::Irradiate},
                   {UnitTypes::Hero_Tassadar,TechTypes::Hallucination},
                   {UnitTypes::Hero_Hyperion,TechTypes::Yamato_Gun}}) {
        auto& hero=f.unit(pair.first,true);f.select({&hero});f.world->tech_researched[0][pair.second]=0;
        need151(ui.selected_command_has_energy125({harness151::C_SPELL,pair.second}),"Innate hero spell blocked");
    }
    std::cout<<"PASS hero innate spell availability\n";
    auto& battery=f.unit(UnitTypes::Protoss_Shield_Battery);f.select({&battery});
    bool shortage=false;
    need151(ui.selected_command_has_energy125({harness151::C_RECHARGE,TechTypes::None},&shortage),"Ready battery blocked");
    battery.energy=0_fp8;
    need151(!ui.selected_command_has_energy125({harness151::C_RECHARGE,TechTypes::None},&shortage)&&shortage,"Empty battery accepted");
    battery.lockdown_timer=1;
    need151(!ui.selected_command_has_energy125({harness151::C_RECHARGE,TechTypes::None},&shortage)&&!shortage,"Disabled battery reported energy");
    std::cout<<"PASS shield battery availability and energy\n";
}
int main() { try { cloak151();all_spells151();return 0; } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;} }
