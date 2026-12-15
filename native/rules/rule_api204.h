// Version 1 of the trusted, source-level StarDroid extension API.
// Included inside namespace bwgame after game_state is defined.
#pragma once
struct state_functions;
namespace rule_hooks {
inline constexpr unsigned api_version = 1;

struct RuleVersion {
    unsigned id;
    unsigned revision;
};
struct UnitCommand {
    unsigned opcode;
    UnitTypes type;
};
enum class Decision { defer, deny, allow };

struct Definition {
    RuleVersion version;
    unsigned api;
    bool (*enabled)(const game_state&);
    void (*install_content)(game_state&);
    bool (*owns_unit)(UnitTypes);
    bool (*allow_training)(const state_functions&, const unit_t*, const unit_type_t*);
    UnitCommand (*compile_command)(unsigned command, UnitTypes);
};

template<size_t N>
constexpr bool valid_registry(const std::array<Definition,N>& rules) {
    for (size_t i=0; i<N; ++i) {
        const auto& rule=rules[i];
        if (!rule.version.id || !rule.version.revision || rule.api!=api_version
            || !rule.enabled || !rule.install_content || !rule.owns_unit
            || !rule.allow_training || !rule.compile_command) return false;
        for (size_t j=0; j<i; ++j)
            if (rules[j].version.id==rule.version.id) return false;
    }
    return true;
}

template<size_t N>
const Definition& require(const std::array<Definition,N>& rules, unsigned api, RuleVersion wanted) {
    if (api!=api_version) throw std::runtime_error("Unsupported custom-rule hook API");
    for (const Definition& rule : rules) {
        if (rule.version.id!=wanted.id) continue;
        if (rule.version.revision!=wanted.revision) throw std::runtime_error("Unsupported custom-rule revision");
        return rule;
    }
    throw std::runtime_error("Unknown custom rule");
}
}
