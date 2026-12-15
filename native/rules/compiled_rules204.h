// Included inside namespace bwgame after game_state is defined.
#pragma once
#include "rule_api204.h"

// Optional skirmish rules. Campaign DAT values are left untouched.
struct hero_entry { int id, base, race, minerals, gas, supply2, tech1, tech2; };
inline const std::array<hero_entry,18>& hero_roster() {
    static const std::array<hero_entry,18> rows{{
        {20,0,1,100,0,2,111,-1},{19,2,1,100,0,4,113,-1},
        {16,1,1,50,150,2,112,117},{28,12,1,465,350,12,115,118},
        {23,5,1,225,150,4,113,120},{99,1,1,40,125,2,112,117},
        {104,1,0,40,125,2,132,135},{51,1,0,100,300,2,133,138},
        {53,38,0,100,35,2,135,-1},{48,39,0,335,335,8,140,-1},
        {54,37,0,50,0,1,142,-1},{55,43,0,135,135,4,141,-1},
        {77,65,2,165,0,4,160,-1},{78,66,2,250,100,4,160,164},
        {75,61,2,290,235,4,160,165},{79,67,2,65,200,4,160,165},
        {82,72,2,465,335,12,167,169},{88,70,2,415,190,6,167,-1}
    }};return rows;
}
inline const hero_entry* hero_definition(UnitTypes type) {
    int id=int(type);if(id==25)id=23;
    for(const auto& h:hero_roster())if(h.id==id)return &h;
    return nullptr;
}
inline UnitTypes hero_producer(int race) { return UnitTypes(race==0?139:race==1?122:166); }

namespace hero_rules204 {
inline constexpr rule_hooks::RuleVersion version{1,1};
inline constexpr unsigned recruit=1;
inline bool enabled(const game_state& game) { return game.hero_mode; }
inline bool owns_unit(UnitTypes type) { return hero_definition(type)!=nullptr; }
inline bool allow_training(const state_functions&, const unit_t*, const unit_type_t*);
inline void install_content(game_state& game) {
 for(const auto& h:hero_roster()) {
  auto& type=game.unit_types.vec[int(UnitTypes(h.id))];
  const auto& base=game.unit_types.vec[int(UnitTypes(h.base))];
  type.mineral_cost=h.minerals;type.gas_cost=h.gas;
  type.supply_required.raw_value=h.supply2;
  type.build_time=base.build_time;
  for(int p=0;p<12;p++)game.unit_type_allowed[p][type.id]=true;
 }
 auto& tank=game.unit_types.vec[int(UnitTypes::Hero_Edmund_Duke_Tank_Mode)];
 auto& siege=game.unit_types.vec[int(UnitTypes::Hero_Edmund_Duke_Siege_Mode)];
 siege.mineral_cost=tank.mineral_cost;siege.gas_cost=tank.gas_cost;
 siege.supply_required=tank.supply_required;siege.build_time=tank.build_time;
 auto& archon=game.unit_types.vec[int(UnitTypes::Hero_Tassadar_Zeratul_Archon)];
 archon.supply_required=fp1::integer(4);
 archon.build_time=game.unit_types.vec[int(UnitTypes::Protoss_Archon)].build_time;
}

inline rule_hooks::UnitCommand compile_command(unsigned command, UnitTypes type) {
    if (command!=recruit) throw std::runtime_error("Unsupported Hero Mode command");
    const auto* hero=hero_definition(type);
    if (!hero || int(type)!=hero->id) throw std::runtime_error("Unsupported Hero Mode recruit");
    return {31,type}; // The original two-byte Train operand remains portable.
}
}

namespace rule_hooks {
inline constexpr std::array<Definition,1> registered{{
    {hero_rules204::version,api_version,hero_rules204::enabled,hero_rules204::install_content,
     hero_rules204::owns_unit,hero_rules204::allow_training,hero_rules204::compile_command}
}};
static_assert(valid_registry(registered),"Duplicate custom rule, incompatible API, or missing hook");

inline void install(game_state& game) {
    for (const auto& rule:registered)
        if (rule.enabled(game)) rule.install_content(game);
}

inline const Definition* owner(const game_state& game, UnitTypes type) {
    const Definition* found=nullptr;
    for (const auto& rule:registered) {
        if (!rule.enabled(game) || !rule.owns_unit(type)) continue;
        if (found) throw std::runtime_error("Conflicting custom-rule unit declarations");
        found=&rule;
    }
    return found;
}

inline Decision training(const game_state& game, const state_functions& state,
                         const unit_t* producer, const unit_type_t* product) {
    const Definition* rule=owner(game,product->id);
    if (!rule) return Decision::defer;
    return rule->allow_training(state,producer,product) ? Decision::allow : Decision::deny;
}

inline UnitCommand compile(const game_state& game, unsigned api, RuleVersion version,
                           unsigned command, UnitTypes type) {
    const Definition& rule=require(registered,api,version);
    if (!rule.enabled(game)) throw std::runtime_error("Custom rule is disabled for this game");
    if (owner(game,type)!=&rule) throw std::runtime_error("Unit is not declared by this custom rule");
    return rule.compile_command(command,type);
}
}
