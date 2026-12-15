# Remastered terrain

The private import generation keeps the installation files under lowercase paths:

| Files | Use |
| --- | --- |
| `hd2/tileset/<tileset>.dds.vr4` | Complete 64×64 terrain megatiles for all eight tilesets |
| `hd2/tileset/<tileset>.dds.grp` | Cropped creep edges |
| `hd2/tileset/<tileset>.tmsk`, `<tileset>_mask.dds.grp` | Authored liquid regions |
| `hd2/effect/water_normal_1.dds.grp`, `water_normal_2.dds.grp` | Animated water normals |
| `hd2/effect/noise.dds` | Ashworld heat distortion |
| `hd2/parallax/star.spk`, `star.dds.grp` | Five space platform star layers |
| `hd2/tileset/foliage.anim`, `tileset/foliage.bin`, `tileset/<tileset>.fol` | Authored scenery atlas, animation catalog and terrain eligibility |

The existing CV5 megatile index selects the HD2 frame directly. Simulation,
collision, pathing, creep growth, saves and replay data stay unchanged. Terrain,
scenery and stars draw before units. The existing fog pass darkens or clears
every affected HD sample; classic foreground drawing retires exact coverage.
EUD maps keep their original graphics path. Decoration placement never queries
units. Its creep exclusions use visible observations or the viewer's last known
creep state, so unseen growth cannot remove nearby scenery. Lighting uses the
visible-image prepass described in the lighting
implementation. Unseen units cannot create scenery or light sources.

Only the active tileset is opened. Terrain and creep share a 24 MiB LRU;
liquid masks add at most 4 MiB. Four adjacent normal frames support interpolation.
Foliage atlases have a separate 12 MiB limit and a small reusable crop buffer.
The remembered-creep grid is capped at 1 MiB. A frame draws at most 256 decorations and processes at most 1,048,576 decoration
texels. Missing or malformed optional files disable that effect. Missing terrain
frames retain classic terrain. No game artwork or retail shader source ships in
the APK or source archive.

The **Enhanced lighting & effects** video option disables water, heat and foliage
motion/drawing while retaining HD terrain, creep and the starfield. Changing it
clears previous effect pixels on the next frame; the saved game is unchanged.

## 1.6.1 changes

Water now interpolates texture samples and adjacent animation frames, uses both
normal fields' authored scrolling directions, and blends highlights through both
source and displaced masks. Its highlight shifts with the camera's map position.
Ashworld uses the installation noise field for small heat distortion, limited to
mapped tiles and the red-channel threshold in the installed heat shader. Desert
tar remains still. The five authored star layers retain their parallax behavior.

Scenery uses the 79-entry catalog and each megatile's allowed-kind mask. Rocks,
cracks, plants, debris and animated accents stay anchored to world coordinates.
A deterministic local hash chooses eligible entries, scale and position without
consuming simulation randomness. Footprint checks keep them off incompatible
terrain and creep edges. Verified grass/plant entries have a subtle base-anchored
sway; animated entries select their imported frames. Simulation time controls all
motion, so pause and replay rewind reproduce the same image.

These are CPU equivalents. Water and heat sample a bounded tile crop rather than
Blizzard's complete framebuffer, so they do not refract units or adjoining tiles.
Scenery spacing, wind and the five parallax speed bands are conservative local
policies, not a claim that the original placement or camera algorithms have been
recovered. Baked terrain colors are preserved; visible local lights add radiance
without applying the sprite directional-light model twice.

## Validation and format evidence

`tests/run_hd2_terrain.py --pack <private-generation>` decodes all 50,865 original
terrain/creep frames and checks base colors, malformed input, cache bounds, fog,
foreground coverage, water masks and stars. `tests/run_terrain_ambient127.py`
checks all eight scenery sets, pause/rewind, camera anchoring, work/memory limits,
creep exclusion, partial imports, liquid masks and cold Ashworld pixels, including
AddressSanitizer and UndefinedBehaviorSanitizer. `run_hd2_terrain_live.py` exercises
eight authored campaign tilesets and checks immutable simulation and exact
unexplored-fog output. Captures stay outside the source tree. These are host
checks; phone performance is not measured by them.

The supplied installation is the primary format evidence: DDS-GRP/VR4, TMSK,
three-entry HD2 ANIM v1, the 60-byte foliage catalog records, and `.fol` records
containing a density float and ten candidate-mask bytes. Unused padding bits in
`.fol` are ignored. The installed water and heat shaders informed the locally
written sampling equations; their source is not redistributed. Supporting
primary implementation references are the original readers at
https://github.com/saintofidiocy/SCR-Graphics and the terrain renderer explanation
at https://docs.scmjs.dev/game-data/how-terrain-is-drawn/.
