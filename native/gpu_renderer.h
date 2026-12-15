#ifndef STARDROID_GPU_RENDERER_H
#define STARDROID_GPU_RENDERER_H
#include "remastered/gpu_scene.h"
#include <stdexcept>
namespace stardroid {
namespace gpu {
struct Error : std::runtime_error {
  using std::runtime_error::runtime_error;
};
struct ContextLost : Error {
  using Error::Error;
};
remastered::live::SceneSink &scene();
unsigned world_texture();
int world_width();
int world_height();
int world_full_height();
int visible_height();
bool valid();
// Render-thread only. release needs the old context current; abandon is for a
// context already lost and must not delete names belonging to a new context.
void release();
void abandon();
// Clear Remastered resources without closing EGL or the Classic presenter.
// Call between frames with this renderer's GL context current.
void trim_hd_resources();
// Requires the render thread and its current GLES context.
class DiagnosticFrame198 {
public:
  DiagnosticFrame198();
  ~DiagnosticFrame198();
  DiagnosticFrame198(const DiagnosticFrame198&) = delete;
  DiagnosticFrame198& operator=(const DiagnosticFrame198&) = delete;
};
// Production render-thread policy, applied before every GPU frame. Adaptive
// world sampling and bounded batching/caches are automatic; the shared light
// field is used only while Enhanced lighting & effects is enabled. Unsupported
// optional programs/targets retain the ordinary GPU path.
void use_automatic_optimizations166(float zoom, bool enhancedEffects);
// Internal comparison hooks retained for regression fixtures. Android exposes
// no preference or JNI setter for these switches. Neither affects simulation.
void set_bloom204(bool enabled);
void resolve_bloom204();
void set_optimization_test(bool enabled, float zoom);
void set_lighting_test163(bool enabled);
struct Statistics {
  uint64_t classic_draws=0,classic_pixels=0,classic_texture_uploads=0,classic_readbacks=0,classic_batches=0;
  size_t classic_texture_bytes=0;
  uint64_t scheduled_sprite_uploads198=0, deferred_sprites198=0, sprite_upload_ns198=0;
  uint64_t draws = 0, uploads = 0, uploaded_bytes = 0, readback_pixels = 0;
  size_t texture_bytes = 0;
  size_t hd_asset_bytes = 0, hd_cached_poses = 0, hd_transient_bytes = 0;
  size_t hd_staging_bytes = 0, hd_asset_limit = 0,
         configured_hd_asset_limit = 0;
  uint64_t bloom_frames204 = 0;
  size_t bloom_bytes204 = 0, bloom_low_pixels204 = 0;
  size_t world_target_bytes = 0, hd_resource_bytes = 0;
  int world_density = 0;
  uint64_t copied_pixels=0, copies=0, star_batches=0, batched_stars=0;
  uint64_t compact_patches=0;
  uint64_t water_draws=0,water_fragment_samples=0,water_image_uploads=0,water_image_uploaded_bytes=0;
  bool water_fallback=false;
  uint64_t heat_draws=0,heat_fragment_samples=0;
  uint64_t foliage_draws=0,foliage_fragment_samples=0,foliage_atlas_uploads=0,foliage_atlas_uploaded_bytes=0;
  uint64_t foliage_mapping_entries=0,foliage_mapping_bytes=0;
  bool heat_fallback=false,foliage_fallback=false;
  uint64_t fog_grid_upload_bytes=0,fog_grid_passes=0,fog_cpu_sample_calls=0;
  bool fog_grid_fallback=false;
  bool optimization_test=false;
  bool lighting_test=false,lighting_fallback=false;
  bool star_fallback166=false,water_field_fallback166=false;
  bool heat_field_fallback166=false,foliage_field_fallback166=false;
  int light_field_spacing=8;
  size_t light_field_bytes=0,light_field_budget=0;
  uint64_t light_field_passes=0,light_field_samples=0,light_field_light_evaluations=0,light_field_reused_frames=0;
  uint64_t lighting_fragment_samples=0,lighting_fragment_light_evaluations=0;
};
Statistics statistics();
} // namespace gpu
} // namespace stardroid
#endif
