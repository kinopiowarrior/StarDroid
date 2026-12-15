#pragma once
// Melee, Android rooms and native replay playback all install the same content at frame zero.
static void configure_hero_mode(bool enabled) {
    bwgame::game_load_functions rules(g_ui->st);
    rules.game_st.hero_mode=enabled;
    bwgame::rule_hooks::install(rules.game_st);
}
