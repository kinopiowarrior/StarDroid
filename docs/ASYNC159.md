# Background HD sprite loading

Android now queues missing HD sprite crops on one worker per pack generation. Mapping,
animation parsing and DDS/material decoding happen outside the cache lock.
The renderer continues using warm frames while the worker runs. Offline
validation/import callers keep the existing synchronous `Pack::get()` API;
Android enables the new path in `set_hd2_sprites()`.

The visible-sprite pass requests current frames before drawing terrain, then
predicts the next animation row and adjacent facing where applicable. It warms
the initial viewport as well as later camera moves. These requests only read
presentation metadata; they do not execute iscript or change simulation state.
Selection circles and placement previews use the same nonblocking lookup.

On a genuinely cold miss, the existing Classic renderer draws the exact current
frame. A unit never disappears merely because HD decoding is pending. The loader
does not hold an unrelated previous animation or facing. A brief SD-to-HD change
is still possible after a first appearance, script jump, graphics switch or
memory trim. Existing baked HD artwork remains visible while optional material
layers load; publication replaces the immutable frame and gives it a fresh GPU
identity. Authored bright, normal, specular, ambient/depth, emissive and team-color
layers retain the existing decoder and lighting behavior.
Animations without a bright layer keep their baked art without repeatedly
requesting a material upgrade that cannot exist.

The request queue is limited to 128 metadata entries and one active crop. Alias
requests share the same key. Current-frame requests take priority over predictive
requests, including promotion of an already queued prediction. Before decoding,
the worker reserves room within the configured sprite budget, respecting borrowed
frames. Accepted crop limits also bound the one active decode. The reservation
is reported separately from retained cache bytes. An in-flight read-only file
mapping can remain alive until that decode ends; trimming does not forcibly
invalidate borrowed mappings or pixels.

A trim, Classic switch or replacement generation clears queued requests and
advances an epoch. A worker from an older epoch cannot repopulate the cache.
Destruction joins the worker before destroying its directory descriptor or
metadata. A borrowed older generation may finish its one in-flight crop while
the replacement generation starts; its canceled crop is not published.
Format failures have a bounded negative cache; transient pressure can
retry after a borrowed frame is released. Optional material pressure falls back
to usable diffuse artwork.

`tests/run_async159.py` creates synthetic animation files and checks actual
worker/cache behavior, not an imitation. Its gated decoder verifies that warm
and cold render lookups return while decoding is deliberately suspended. Tests
cover queue saturation, alias deduplication, material upgrades, borrowed leases,
pressure recovery, trim epochs, generation replacement, Classic/HD transitions,
malformed art, destructor joining and concurrent lookups. Real Mesa GLES tests
compare ready async frames against the synchronous decoder on both CPU and GPU,
including actual EGL destruction/recreation. ASan/UBSan runs cover both paths.
The lifecycle review also checks that the CPU compositor and GLES upload consume
each pose before its shared frame lease ends; no queued GPU command retains a
pointer into evictable CPU sprite memory. Native timing storage has process
lifetime so a worker finishing during global teardown cannot touch a destroyed
diagnostics mutex.

These checks establish bounded work and output/lifetime correctness. They do not
measure phone FPS, promise that all loading hitches disappear, or change the
separate per-tile/per-star workload on space maps.
GPU texture upload and composition still happen on the render thread. The
retained space-map regression is run separately through
`tests/run_stars_retained159.py`; it preserves the historical suite and report
while compiling the candidate engine.

```sh
python3 tests/run_async159.py --include build-native/lighting151/include
```
