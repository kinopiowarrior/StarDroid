# StarDroid 1.8.16

- Correct Original skirmish AI stalls that prevent continued production,
  attacks and expansions. Detailed native-match checks are in `VALIDATION.md`.
- Make red/green placement cells half as strong, retaining the solid touching
  cells and existing gas/add-on guide outlines.
- Remove placement jumps to geysers and detached add-ons. The preview and
  submitted build/landing order use the same manually chosen tile position;
  normal placement validity still applies.
- When passengers are shown, keep the transport name, wireframe, health/shields
  and cargo icons. Hide rank and secondary text behind the icons in every mode.
- Import the actual Classic star artwork from Remastered installations instead
  of treating HD atlas metadata as indexed star pixels.

If your Classic game data came from a Remastered installation, import that
installation once more under **Graphics > Import StarCraft installation**.
Older versions discarded the required Classic artwork, so updating the APK
alone cannot recover it. The corrected import preserves existing core game
data, profiles and saves. Legacy MPQ star artwork continues to work.

Space-level optimization was investigated separately. Private pixel-matched
prototypes show fewer GPU submissions when wholly transparent tiles are
skipped, but mixed terrain still needs bounded dirty regions before shipping.
No production performance change or cache increase is included. See
`PERFORMANCE-1.8.16.md` for measurements and limits.

Everyone in multiplayer must update to this build. Simulation and wireless
compatibility advance to 158 because AI behavior changed. Older StarDroid
engine replays are incompatible; new saves use schema 23 and older saves remain readable. Both Android
ABIs are rebuilt and the existing signing identity is retained.
