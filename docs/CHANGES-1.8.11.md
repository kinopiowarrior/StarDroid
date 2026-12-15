# StarDroid 1.8.11

- Classic production and research bars fill the interior height while keeping the original stripes and frame.
- Classic main-menu animations stay within their control bounds. Hover entrances wait for their first decoded frame, avoiding a flash from a previous animation position.
- Locked or missing campaign missions and unavailable cinematics are hidden from mission lists.
- The unfinished-campaign notice stays over its character. Selecting a later campaign shows a themed OK/Cancel recommendation; OK still allows its first mission.
- The diplomacy button uses the original handshake graphic, including its pressed state, in Classic, Remastered and Carbot.

All earlier fixes, profile import/export, per-profile mission unlocking and save
ownership are retained. Unlocking all missions does not mark campaigns complete.

Android build 153; fresh Java compilation and APK packaging. Native sources and
all six native libraries match 1.8.10 byte-for-byte. Simulation/replay and wireless
protocols remain 151, and save schema remains 22. The release uses the same signing
certificate, so it can update the existing app.

Validation uses original demo artwork, controlled decoder tests and synthetic
replacement textures. Full imported Remastered/Carbot artwork and physical phone
behavior have not been tested. See VALIDATION.md for the exact test scope.
