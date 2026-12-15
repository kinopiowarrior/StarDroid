// Deliberately frozen schema9 projection shared by independent96 exporter and97 reader.
// Canonical world plus native campaign simulation; excludes transient render/recorder buffers.
static uint64_t legacy_digest97() {
    std::vector<uint8_t> bytes;native_save::Codec c(false,bytes,g_ui->st);c.version=9;c.world();
    // Schema10 deliberately separates composition from permanent town floors.
    // Reconstruct only the old diagnostic projection on copies, never live state.
    auto towns=g_campaign->towns;auto extras=g_campaign->extra_towns;
    for(unsigned owner=0;owner<8;++owner) {
        const auto targets=g_campaign->ai_defence_targets96(int(owner));
        auto project=[&](auto& town){for(unsigned type=0;type<228;++type)town.defence[type]=std::max(town.defence_floor96[type],targets[type]);};
        project(towns[owner]);for(auto& town:extras[owner])project(town);
    }
    c.fields(g_campaign->units_paused,g_campaign->countdown_ms,g_campaign->timer_paused,
        g_campaign->deaths,g_campaign->scores,g_campaign->counted_deaths,g_campaign->switches,
        g_campaign->kills,towns,extras,g_campaign->threads,g_campaign->spawned,
        g_campaign->ai_actions,g_campaign->ai_error,g_campaign->ai_clock,g_campaign->ai_random,
        g_campaign->defence_alerts,g_campaign->wide_placement,g_campaign->transports_off95,g_campaign->defence_lists96);
    return native_save::hash(bytes);
}
