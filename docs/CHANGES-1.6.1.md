# StarDroid 1.6.1

This update expands Remastered presentation and adds graphics switching during a mission. Install over the previous app to keep your imported data, settings and saves.

## Graphics controls

- App Options now offers **Classic** and **Remastered** radio buttons.
- **Game Options → Video Options → Show SD/HD switch** adds a small on-screen switch. Tap it, or slide left for Classic and right for Remastered.
- Switching preserves the mission, camera, selection, unit orders and portrait state. The prepared graphics pack stays available for switching back without reading the entire pack again.
- Graphics remain a local display choice during multiplayer and replays. EUD maps continue using classic graphics.

## Menus and campaigns

- Main-menu, campaign-selection and briefing animations use imported Remastered layout data, correcting artwork that was stretched into classic dimensions.
- Splash artwork keeps its aspect ratio. Presentation text can use imported outline fonts, with classic and system-font fallbacks where needed.
- Illustrated campaign interludes use the installed story scripts, including animated transitions, reader-controlled pages and the campaign epilogs.
- Story captions use a safe area suited to the phone layout. Missing optional scripts or illustrations retain the complete classic opening.

## Lighting and environment

- Sprite materials use the imported brightness, normal, specular, ambient-occlusion, depth and emissive layers where available.
- Visible animated light sources illuminate nearby artwork. Hidden and remembered units do not reveal their live state through new lights.
- Water uses smoother normal-map animation and corrected motion. Ashworld heat uses the imported noise and lava masks.
- Additional foliage uses imported decoration and terrain metadata, with bounded placement and animation. Terrain effects follow simulation time so pauses and replay seeks stay consistent.
- These are StarDroid's software rendering adaptations. Light calibration, foliage placement and environmental effects can differ from Blizzard's renderer.
- **Video Options → Enhanced lighting & effects** can turn the extra rendering off while keeping HD artwork. It is on by default.

## Import once more

Re-import the same **StarCraft** folder containing **Data** and **.build.info** to add the newly supported campaign pages, fonts, layout files and foliage metadata. Existing 1.6.0 imports remain usable. A complete tested import contains about 1.5 GB of graphics and supporting data.

All previous gameplay fixes are retained. The engine/replay, local multiplayer and save formats remain unchanged. Original MPQ game data is still required; no StarCraft artwork is included in the APK or source package.

Host tests cover real imported assets, story scripts, rendering, input, saves, replay progression and multiplayer state. They do not establish physical Android performance. See the matching validation reports and [research notes](REMASTERED-RESEARCH.md).
