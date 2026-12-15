# EUD options and map text — test107

The former thumbnail profile switch opens an EUD options popup. It contains the
existing Classic 1.16.1/Modern choice and the custom-map text language setting.
The language control is removed from App Options; its existing preference key
and selected value are preserved.

The button is shown for detected or uncertain EUD maps in Use Map Settings.
Confidently ordinary maps omit it. Their thumbnail's Map Information popup
provides Text language instead. This route also remains available when an EUD
map is deliberately played in a non-UMS mode. Closing this smaller chooser
returns to Map Information.

Language changes immediately re-decode cached map title, description and team
names without resetting the player roster or reopening the map archive. A
prepared lobby presenter is rebuilt with the local choice, including while
peers are still transferring map/save data. Language is local to each device;
only the host can change the shared profile, and a resumed profile is locked.
An old saved profile0 is explicitly labeled Legacy StarDroid.

`tests/run_eud_options_ui107.py` extracts the production popup, menu drawing and
callback methods. It runs them with production metadata, string, campaign,
settings, font and hotkey classes on the retained AWT Canvas adapter. The final
receipt is `validation/eud-options107.json`:

- 902 executed checks and 16 captures using caller-owned original menu art/fonts.
- Eight host/guest × ready/transferring × fresh/resuming presenter cases.
- Actual Korean Zombie metadata before/after the language change; ordinary
  Korean and valid UTF-8 fixtures; roster/thumbnail preservation and decode-error
  rollback.
- Five interface languages; 640/960 logical widths and landscape/portrait
  output; bounded, nonoverlapping controls and unique popup shortcuts.
- Ordinary-map and EUD-in-Melee language access, stale lobby setup rejection,
  countdown/closed/playing guards, and disabled guest profile controls.
- Source checks for Back/Escape/Enter routing, background input shielding,
  App Options removal and retention of the saved language preference.

All 520 bound source files and caller inputs remained unchanged during the
run. Native delivery, room callbacks and preferences use host doubles. The
actual Android keyboard/touch dispatcher and multi-phone radio are not run by
this test; source-routing checks and host callbacks are not physical-device
validation. Original assets and captures remain private build inputs/outputs.
