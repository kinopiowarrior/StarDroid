#ifndef STARDROID_GRAPHICS_DIAGNOSTICS136_H
#define STARDROID_GRAPHICS_DIAGNOSTICS136_H
// Called only between frames on the engine/render worker. These are component
// ownership counters, not process RSS, driver allocation or resident file pages.
static uint64_t graphics_trims136 = 0, graphics_profile_changes136 = 0;
static std::array<uint64_t, 32> graphics_memory_stats136() {
    namespace hd = stardroid::remastered::live;
    std::array<uint64_t, 32> out{};
    out[1] = hd::memory_profile133();
    out[2] = std::atomic_load(&hd::active_pack) ? 1 : 0;
    const auto limits = hd::memory_limits133(int(out[1]));
    out[4] = limits.sprite_bytes;
    out[13] = limits.terrain_bytes;
    out[16] = limits.foliage_bytes;
    out[19] = limits.gpu_bytes;
    {
        // Match loader -> pack lock ordering used by trim/activation. Import
        // validation can replace the inactive prepared generation concurrently.
        std::unique_lock<std::mutex> load(hd::loader_mutex, std::try_to_lock);
        if (!load.owns_lock()) return out; // Import validation must not stall a frame.
        auto pack = hd::prepared_pack;
        if (pack) {
            std::unique_lock<std::mutex> guard(pack->mutex, std::try_to_lock);
            if (!guard.owns_lock()) return out;
            out[3] = pack->bytes; out[5] = pack->cache.size();
            for (size_t i = 0; i < hd::body_count; ++i) if (pack->animations[i]) {
                out[6] += pack->animation_bytes[i]; ++out[28];
            }
            out[7] = pack->hits; out[8] = pack->misses; out[9] = pack->evictions;
            out[10] = pack->decode_failures; out[11] = pack->allocation_failures;
        }
    }
    if (g_ui) {
        auto terrain = g_ui->hd2_terrain.memory_stats133();
        out[12] = terrain.tile_bytes;
        out[14] = terrain.water_bytes + terrain.stars_bytes;
        out[15] = terrain.foliage_bytes;
        out[17] = g_ui->hd2_details.memory_stats133().total_bytes;
        out[27] = g_ui->hd2_lighting.resident_bytes133();
    }
#if defined(__ANDROID__) || defined(STARDROID_GPU_DIAGNOSTICS136)
    // statistics() reads renderer-owned counters only; never calls a GL API.
    const auto gpu = stardroid::gpu::statistics();
    out[18] = gpu.hd_asset_bytes; out[20] = gpu.hd_cached_poses;
    out[21] = gpu.hd_transient_bytes; out[22] = gpu.hd_staging_bytes;
    out[23] = gpu.world_target_bytes; out[24] = gpu.uploads;
    out[25] = gpu.uploaded_bytes; out[26] = gpu.hd_resource_bytes;
    out[31] = gpu.hd_asset_bytes - gpu.hd_transient_bytes;
#endif
    out[29] = graphics_trims136; out[30] = graphics_profile_changes136;
    out[0] = 136;
    return out;
}
#endif
