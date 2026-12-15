# Map menus — test114

- Renamed the map-list management entry and popup to **List options**.
- List, Match, EUD, map-language, and map-information popups share the same translucent black panel and backdrop.
- Removed letter mnemonics from these launch buttons, their settings, and close buttons. Enter/Escape continue to close a popup; deletion still requires explicit confirmation.
- Match Options is shown only for ordinary custom/multiplayer matches. UMS and EUD matches cannot open it. EUD maps retain their EUD Options button in the usual position above the thumbnail.
- Removed the EUD Korean/English note and the UMS Hero Mode unavailability note.
- Expanded larvae selection now has an explanation and two vertically stacked choices: up to three larvae from the selected Hatchery, or up to twelve across all owned Hatcheries. SC2-style morphing remains independent.
- Kept the existing one-confirmation selected-map deletion and two-confirmation all-map deletion.

Validation uses actual production Java methods and original game fonts on a host Canvas adapter. It checks popup callbacks, host/read-only guards, all five interface languages, portrait/wide layouts, no allocated mnemonic keys, and pixel equality with the thumbnail popup's backdrop. These are not physical Android or full-map gameplay tests.
