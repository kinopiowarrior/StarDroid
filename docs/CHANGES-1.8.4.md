# StarDroid 1.8.4

Fix campaign startup, music and the Classic main-menu layout after importing only Remastered data.

- The native MPQ reader now supports the single-unit compressed entries written by the Remastered-to-Classic converter. Previously, it treated these entries as sector tables, causing campaign loading errors and failed music reads even though the import had completed.
- The fix reads existing converted campaign and music archives directly. It does not require a new import or a change to the converter's stored data.
- Classic mode recognizes the converted main menu's misplaced App Options control and restores the original Classic position and hit area. Original Classic layouts remain intact; Remastered and Carbot keep their existing menu placement.

Install over your existing app. Do not clear data or reimport it for these fixes. The 1.8.3 archive-import and 12-unit selection fixes, and the 1.8.2 Brood War portraits and cinematics, remain included.

Save, replay and multiplayer formats are unchanged. Validation records separate native host integration tests from physical-device testing; this build was not tested on a physical Android device.
