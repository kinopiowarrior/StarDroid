# Remastered presentation in 1.6.1

The presentation uses files from the player's installation. No Blizzard artwork, fonts, movies, or campaign text is included in the APK or source archive.

## Evidence and changes

Blizzard's [Story Interludes announcement](https://news.blizzard.com/en-gb/article/20944297/story-interludes-a-new-look-at-the-first-war) describes illustrated sequences replacing selected original text crawls while retaining the story. The local retail scripts provide the actual mapping, rather than a guessed list of mission numbers.

| Retail source | Finding | Implementation |
| --- | --- | --- |
| `locales/<locale>/assets/rez/*_hd.txt` | 16 installed English scripts contain 75 pages and reference 61 distinct movies, including all six campaign introductions and both epilogs. | Read the matching opening script. Preserve its text, page order, timing, static establishing shots, and automatic transition pages. Missions without an HD script retain their original opening. |
| `interstitials/*.webm` | The animations contain the illustrated scene and race-specific transitions. | Play their actual frames. A zero display time waits for a tap; `VIDEOAUTOPROCEED` advances after playback. Only the current page owns a decoder. |
| `rez/flc.json` and `sd/rez/*.ui.json` | HD menu movies have different dimensions and offsets from their classic counterparts. Campaign pedestals have separate race paths. | Apply the authored HD rectangles and variants, retaining classic coordinates when a classic fallback is drawn. HD movies can load even when the old SMK is absent. |
| HD2 briefing/campaign DDS panels and `RC_ANCHOR_TOPRIGHT` | HD panels extend beyond their classic rectangles. The retail left briefing panel is 464 logical pixels wide; older BIN files use 496. | Use the retail anchor width and natural half-resolution dimensions. Keep original interactive controls and localized labels. |
| `hd2/glue/title/title.dds` | The full composition is 1706×960. | Fit the complete title to the viewport without narrowing the characters or cropping the logo. |
| Retail `webui/dist/{OptionsPanel,CreditsPanel,ProfilePanel}/*.js` styles | The extracted CSS uses Eurostile for body text, Eurostile Extended for headings/buttons, and BlizzardGlobal fallback, with a black shadow. | Rasterize the locally imported outline fonts at three times logical resolution for menus, briefings, and story text. Preserve original fonts when unavailable and keep game/map typography unchanged. |

The illustrated-story caption band is a phone layout adaptation: it keeps the full 16:9 illustration visible above readable text in the existing 640×480 menu coordinate system. The scripts do not expose the native client's exact caption rectangle. The native client's executable font-role mapping was also unavailable; the outline pairing above comes from its shipped web UI, not an assertion of pixel-identical native menus.

The 29 accompanying interstitial WAV files have no explicit mapping in the page scripts and the movies have no audio track. This change does not invent cue assignments. Existing briefing and campaign music remain in use.

## Checks

- All 16 scripts parse: 75 pages, 61 video references, 16 automatic transitions. Tests cover loading, manual holds, timed pages, malformed scripts, missing locale/media fallback, decoder failure, cleanup, and both epilogs.
- Every new interstitial passes the native decoder against FFmpeg at first/middle/final/reverse-seek samples: 244 comparisons, at most one RGB level of difference and exact alpha.
- Production Java drawing is captured with actual imported menu video frames and DDS files: main menu, both campaign selectors, all three briefing rooms, title, six campaign introductions, epilogs, and a transition. The host renderer also checks retained console masks and wireframes.
- Font tests exercise imported files across Latin, Cyrillic, Korean, Chinese, and Japanese samples, with classic/HD switching and bounded caches.
- The retained cinematic bridge tests preserve exact original timing, soundtrack routing, full-frame aspect, non-square Blizzard logo pixels, and classic fallback. Additional checks cover HD-only menu decoding and HD/classic coordinate selection.

These are host and native-code checks. They do not claim physical Android rendering, audio timing, or performance testing.
