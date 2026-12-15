# Zoomed-out rendering and Turnip

This release adds an optional in-game FPS overlay. It counts successful display
submissions, not simulation ticks or the selected frame-rate limit. The label
updates every half second, resets across foreground/surface/menu transitions,
and works with both presentation paths. It is off by default and available in
App Options and in-game Video Options. It does not measure physical panel scanout.

No new renderer optimization or driver is shipped in this release. The renderer
and cache budget remain unchanged from 1.8.18. The measurements below are retained
investigation results, not fresh phone benchmarks or an advertised speed gain.

## Where the work goes

At half zoom, the current fixed HD density covers about four times the world
area. That means more terrain, sprites and stars, a larger intermediate render
target, and more blending/copy work. Enhanced effects can add work, but the
space-map submission problem also occurs with those effects disabled.

The prior warm-cache probe used less than 10 MB of GPU asset memory in its
mission-based HD views. Increasing the configured cache from 96 to 256 MiB did
not reduce the synthetic warm-scene draw/upload/copy counts. A larger cache can
help actual eviction or decode churn; it cannot remove repeated draws of assets
which are already cached. See PERFORMANCE-1.8.18.md for the full scope and limits.

The useful next candidates are:

1. Skip wholly transparent terrain before it causes an upload, draw or underlay
   flush. Preserve fog, shadows and missing-art fallback.
2. Batch adjacent star draws while preserving their original blending order;
   skip stars only when their whole footprint is provably hidden by opaque
   terrain or black fog. A center-point visibility test is insufficient.
3. Use a stricter cost rule for dirty-region uploads. A smaller byte count can
   still be slower if it creates many extra draw or copy calls.
4. Offer a lower world-render resolution while zoomed out, keeping the HUD and
   menus sharp. This would be an explicit quality/performance tradeoff, not a
   silent reduction in graphics quality.

The previous private prototype reduced work in empty-space scenes but increased
some calls in platform-heavy views. It was not shipped. Original HD texture
pixels and physical-device profiles are still required before choosing a final
optimization. The new FPS display makes user comparisons easier, but FPS alone
does not identify whether CPU, GPU, memory traffic or thermal limits dominate.

## Would Turnip help?

StarDroid currently creates an OpenGL ES 3 context through EGL and uses GLES
draws. It has no Vulkan renderer or custom-driver loader. Turnip is Mesa's
Vulkan driver for supported Qualcomm Adreno hardware; it is not a drop-in GLES
upgrade for this app. Mesa's Zink can translate OpenGL/GLES to Vulkan, but using
that route still requires integration, supported hardware and device testing.

A Vulkan backend or an integrated Zink/Turnip path could be evaluated later.
It could improve some driver-bound workloads, make others slower, or introduce
compatibility issues. It cannot remove CPU-side simulation work or unnecessary
render submissions by itself. No improvement on the reported phone is proven.

Primary references checked for this investigation:

- https://docs.mesa3d.org/drivers/freedreno.html
- https://docs.mesa3d.org/drivers/zink.html
- https://github.com/bylaws/libadrenotools

Production entry points: native/gpu_presenter132.cpp (EGL/GLES context),
native/gpu_renderer.cpp (draws, background copies and fixed HD density).
The FPS implementation and its 198 host checks are bound in validation/fps161.json.
