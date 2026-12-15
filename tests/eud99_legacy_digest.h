// Frozen schema11 projection shared by unchanged98 exporter and99 reader.
// New99 timing/profile fields are intentionally absent from the old wire layout.
static uint64_t legacy_digest99() {
    std::vector<uint8_t> bytes;native_save::Codec codec(false,bytes,g_ui->st);codec.version=11;
    codec.world();
    const bool recording=g_ui->rep_on;g_ui->rep_on=false;
    codec.presentation(*g_ui,g_campaign);g_ui->rep_on=recording;
    return native_save::hash(bytes);
}
// Cross-version replay projection excludes local UI/recorder state and cursor,
// but includes every native world byte and deterministic campaign managers.
// Deferred events are disposable UI notices cleared by normal replay seeking.
static uint64_t legacy_replay_digest99() {
    std::vector<uint8_t> bytes;native_save::Codec c(false,bytes,g_ui->st);c.version=11;c.world();
    c.fields(g_ui->current_action_state.selection,g_ui->current_action_state.control_groups);
    if(g_campaign){auto& a=*g_campaign;
        c.fields(a.units_paused,a.objectives,a.countdown_ms,a.timer_paused,a.deaths,a.scores,a.counted_deaths,a.switches,
          a.kills,a.towns,a.threads,a.spawned,a.ai_actions,a.ai_error,a.ai_trace,a.ai_clock,a.ai_random,a.defence_alerts,
          a.extra_towns,a.wide_placement,a.defence_lists96,a.defence_scripted97,a.defence_regions97,a.panic_blocks97,a.resource_guards97);
    }
    return native_save::hash(bytes);
}
