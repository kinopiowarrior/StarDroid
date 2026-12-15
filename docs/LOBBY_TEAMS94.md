# Build 94 lobby team names

Both solo custom setup and the multiplayer lobby now show the map's authored FORC names. Missing names and unchanged StarEdit `Force 1`–`Force 4` defaults are displayed as `Team 1`–`Team 4`. Adjustable teams in non-UMS games now say `Team 1`–`Team 8` instead of `T1`–`T8`.

The UMS team column is 100 logical pixels in multiplayer and 103 in solo setup. Player and race controls are slightly narrower. Names use the original smaller font when needed, wrap to two lines when the row permits it, and use an ellipsis for longer titles. Full authored names are available in the existing scrollable map-information popup opened from the thumbnail. The map description and compatibility notices remain there too.

Authored labels are drawn literally, so a team named `Random` does not become a translated game setting. Default team labels and help text have the existing five UI translations. Line breaks/tabs are flattened in the compact row, and decoded classic text controls cannot disrupt the layout. Metadata still preserves bounded authored names for the full popup.

This is presentation only: player slot numbers, FORC group assignment, alliance flags, UMS rules, map bytes, and lobby serialization are unchanged. UMS authors can define alliances independently of the displayed group name. Peers resolve the same names from the transferred scenario, so no separate name packet or protocol change is needed. Non-UMS color selection remains unchanged and UMS colors remain map controlled.

## Verification

Run:

```sh
python3 tests/run_lobby_ui94.py --data /path/to/game-data --warning-map '/path/to/Lurker Defense SOLO 1.37.scx' --java-home /path/to/jdk
```

The runner extracts the production drawing methods and uses the original caller-owned menu art/fonts on a desktop AWT Canvas adapter. It checks classic STR and STRx force names, empty defaults, the original StarEdit default, eight occupied slots, unchanged force assignments/alliance flags, control characters, long names, literal naming with another UI language, full names in the popup, row pixel bounds, button overlap, and non-UMS team/color controls. Existing map-dialog/import/reveal/punctuation checks also run. Reports are written under `validation/*94.json`; earlier reports are not overwritten.

Captures cover 640×480, wide and portrait display fitting, solo setup, multiplayer lobby, and the full-name popup. Host fallback fonts may lack some Unicode glyphs that are present in Android's installed fonts; no physical Android typography or input claim is made. The host tests verify bounds and retained metadata, not the availability of every language font on every device.

The final build-94 UI run also passes each original extended-owner corpus map through `--owner-map /path/to/map.scx` (repeatable): Random Zone Control, New Guardians 4.0, and the still-rejected EUD map. It checks the selection screen and popup warning text, top/bottom scrolling, Close visibility, and wide/portrait fitting. The final report records each original archive and extracted CHK hash alongside the frozen production preview and metadata hashes.
