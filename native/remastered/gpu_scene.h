#ifndef STARDROID_GPU_SCENE_H
#define STARDROID_GPU_SCENE_H

#include "runtime.h"
#include "fog_grid165.h"
#include "../classic_gpu169.h"

namespace stardroid { namespace remastered { namespace live {

enum class SpriteEffect { Normal, Additive, Blue, Cloak, Warp, Solid, Brighten };
struct DrawOptions {
    SpriteEffect effect = SpriteEffect::Normal;
    unsigned opacity = 255;
    unsigned phase = 0;
    unsigned cloak_threshold = 9; // 0..8 fade, 9 fully refractive
    // Borrowed through this immediate draw. Warp uses this animation RGB and
    // the building pose alpha; it never uses an invented screen-space pattern.
    const Pose* warp_texture179 = nullptr;
    // Some effect sprites are already illuminated in their diffuse artwork.
    // Keep that contract even if a shared cache entry contains material layers.
    bool unlit180 = false;
    bool flat_terrain_lighting = false;
    bool opaque_terrain = false;
    std::array<uint8_t,3> solid{{255,255,255}};
};

// Borrowed decoded water inputs, consumed by draw_water164 before this call
// returns. Identities change whenever a decoded image changes or is reloaded.
struct WaterSurface164 {
    const Image* mask=nullptr;
    const Image* normals[2][2]{};
    uint64_t mask_identity=0,normal_identity[2][2]{};
    int world_x=0,world_y=0;
    uint32_t frame=0;
    float camera_ratio=.5f;
    // Ashworld uses the same immutable mask/diffuse contract with heat noise.
    bool heat165=false;
    const Image* noise165=nullptr;
    uint64_t noise_identity165=0;
};

// An immutable decoration atlas plus the original CPU placement/animation
// parameters. Destination includes two transparent padding pixels on each
// side. Tiny 1-D coordinate maps retain exact CPU rounding while the GPU scales
// and sways atlas pixels without constructing or uploading a temporary image.
struct FoliageSurface165 {
    Pose atlas;
    int crop_x=0,crop_y=0,crop_width=0,crop_height=0;
    int width=0,height=0;
    float scale=1.f,sway=0.f;
};

// HD pixel coordinates. The atlas and vector are borrowed for this call only.
// Their ordering is the authored star ordering, including overlaps.
struct StarQuad162 {
    int left=0, top=0, tx=0, ty=0, width=0, height=0;
    uint64_t gpu_identity=0;
};

// Immediate render-thread contract. No argument pointer may be retained beyond
// its call except the indexed plane and palette passed to begin(), which remain
// valid until the frame ends. A draw consumes the decoded pose before its cache
// lease expires. CPU rendering does not instantiate or depend on a GL context.
class SceneSink {
public:
    virtual ~SceneSink() = default;
    // The renderer owns cached immutable GRP/terrain textures and an exact
    // indexed target. A cache miss consumes no draw and requests decoded bytes.
    virtual bool classic_enable169(uint64_t,bool) { return false; }
    virtual bool classic_active169() const { return false; }
    virtual void classic_clear169() {}
    virtual bool classic_position169(const uint8_t*,size_t,int&,int&) const { return false; }
    virtual bool classic_has169(uint64_t,int,int) const { return false; }
    virtual bool classic_draw169(const ClassicBitmap169&,const ClassicDraw169&) { return false; }
    // Exact Classic shadows over an HD destination. These keep their original
    // mask/remap; no unseen HD observation is synthesized and no readback is needed.
    // Caller resolves deferred indexed ROI first, excludes mutable GRPs, and
    // admits only tilesets whose fully unseen fog row maps to one exact index.
    virtual bool classic_shadow_ready184(uint64_t) { return false; }
    virtual bool classic_shadow_has184(uint64_t,int,int) const { return false; }
    virtual bool classic_shadow_draw184(const ClassicBitmap169&,const ClassicDraw169&) { return false; }
    virtual bool begin(uint8_t* indexed, size_t pitch, int width, int height,
                       int visible_height, const uint8_t* wpe, bool hd_enabled) = 0;
    // retire() is called BEFORE an indexed write. Snapshot/submit pending spans
    // at the next draw, fog or flush barrier, after those writes have completed.
    virtual void retire(size_t offset, size_t count) = 0;
    // Classic terrain is a base layer, not a foreground write: existing HD
    // starfield samples survive where the terrain overlay is transparent.
    virtual void underlay(size_t offset, size_t count) = 0;
    virtual bool admit_sprite_upload198(const Pose&, const Pose*) { return true; }
    virtual bool draw(const Pose&, int cx, int cy, bool flip, const uint8_t* tint,
                      bool shadow, const DrawOptions&, const LightingFrame*) = 0;
    // false consumes no pixels: terrain evaluates its original CPU effect.
    virtual bool draw_water164(const Pose&,int,int,const WaterSurface164&,
                               const DrawOptions&,const LightingFrame*) { return false; }
    virtual bool draw_foliage165(const FoliageSurface165&,int left,int top,
                                const DrawOptions&,const LightingFrame*) { return false; }
    virtual bool optimization_test162() const { return false; }
    // false means no pixels were consumed; caller retains the normal crop path.
    virtual bool draw_stars162(const Pose&, const std::vector<StarQuad162>&) { return false; }
    virtual void begin_fog() = 0;
    // Exact visual interpolation of the existing compact blurred tile grid.
    // Called after begin_fog(); rejection leaves its CPU path untouched.
    virtual bool fog_grid165(const FogGrid165&) { return false; }
    virtual void fog(int x, int y, unsigned light) = 0;
    virtual void end_fog(const uint8_t* dark) = 0;
    virtual void flush() = 0;
    // Rare missing-art Classic destination readers need the HD result reduced
    // back to palette indices before their original lookup/remap code executes.
    // This does not retire HD coverage until the Classic writes actually occur.
    virtual bool sync_indexed(int left, int top, int right, int bottom,
                              const Palette&) = 0;
    // Native selection outline is authored after the indexed surface resolves.
    virtual void rgba_rect(int left, int top, int right, int bottom,
                           uint32_t color) = 0;
};

inline thread_local SceneSink* current_scene = nullptr;
struct SceneScope {
    SceneSink* previous;
    explicit SceneScope(SceneSink* scene) : previous(current_scene) { current_scene=scene; }
    ~SceneScope() { current_scene=previous; }
    SceneScope(const SceneScope&) = delete;
    SceneScope& operator=(const SceneScope&) = delete;
};

}}}
#endif
