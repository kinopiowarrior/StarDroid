# Remastered presentation research

This implementation was checked against Blizzard's descriptions and the user's installed StarCraft build **1.23.10.13515**. The installed files are authoritative for asset names, animation frames, layouts and story-page commands. They are imported at runtime and are not distributed with this project.

## Coverage

| Area | Evidence | StarDroid implementation |
| --- | --- | --- |
| Units, buildings and effects | `HD2/anim/main_*.anim`, `images.rel`, classic image geometry | Complete image catalog, team colors and animation alignment; bounded lazy frame decoding. |
| Material lighting | ANIM material channels and `anim/main.lit` | Directional material shading and bounded visible point lights. Light-coordinate calibration is inferred. |
| Terrain and creep | Eight HD2 tilesets and creep frames | Imported high-resolution tiles with existing fog rules. |
| Water, heat and space | Water normals, terrain masks, noise and parallax atlases | Software animation, shoreline blending, lava distortion and star parallax. These are adaptations, not an exact GPU-renderer reproduction. |
| Foliage | `tileset/foliage.bin`, per-tileset `.fol` tables and foliage animation atlas | Metadata-constrained decoration and animation. Exact retail placement and wind algorithms are not supplied by those files. |
| Main menu and campaigns | `rez/flc.json`, `SD/rez/*.ui.json`, imported menu WebMs and panel textures | Corrected menu animation sizes, anchors and HD variants. |
| Briefings and portraits | Imported race panels, layout records and portrait videos | Remastered artwork and portraits with existing mission text, speech and controls. |
| Splash text and fonts | Installed font families and layout references | Imported outline fonts where applicable, aspect-correct artwork and readable fallback text. |
| Illustrated story pages | Sixteen localized `*_hd.txt` scripts, 61 interstitial videos | Script-driven pages, authored automatic transitions and epilogs; captions adapted to the phone display. |
| Cinematics | Imported HD movie variants and original campaign audio | Existing HD decoding and aspect handling retained. |
| Live graphics switching | Blizzard support documents the original feature; renderer state is independently tested | Local SD/HD switch with unchanged simulation, saves, replay and multiplayer formats. |

## Sources

- Blizzard, [Story Interludes: A New Look at the First War](https://news.blizzard.com/en-gb/article/20944297/story-interludes-a-new-look-at-the-first-war): illustrated sequences enhance story presentation during and between campaign missions.
- Blizzard, [Remastering StarCraft's Art](https://news.blizzard.com/en-us/article/20695698/remastering-starcraft-s-art): updated artwork preserves unit identity and gameplay mechanics.
- Blizzard Support, [SCR is the same as original?](https://us.forums.blizzard.com/en/starcraft/t/scr-is-the-same-as-original/87): staff describe switching HD graphics with F5 or Video Options. StarDroid provides its own touch control.
- User-owned installation: actual asset tables, localized scripts, layout records, fonts and shader behavior were inspected privately. The renderer implements compatible operations independently; retail shader source is not included in the source package.

## Practical limits

The public descriptions do not specify an exact rendering algorithm. Matching asset data does not prove pixel equality with Blizzard's client. This build preserves classic fallbacks for incomplete optional imports and EUD maps. No Battle.net services, alternate cartoon art pack or replacement campaign voice recordings are implied by the graphics update. Phone frame rate and device-specific compatibility still require testing on Android hardware.
