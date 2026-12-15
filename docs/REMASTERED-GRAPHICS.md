# Remastered graphics

StarDroid imports graphics and game content directly from your installed copy of StarCraft: Remastered. No separate extraction program is needed for a normal installation folder.

## Import from your computer

1. Open your StarCraft installation folder on the computer.
2. Copy **Data** and **.build.info** into one folder named **StarCraft**, keeping all folders inside Data unchanged.
3. Transfer that StarCraft folder to your Android device.
4. In StarDroid, open **App Options → Import game files → Installation folder**.
5. Select the **StarCraft** folder, one level above Data, and wait for the import to finish.

Remastered graphics are selected automatically after a successful import. Choose **Classic** or **Remastered** in **App Options → Graphics** to switch back. Existing game files, saves and settings stay in place.

## Import a ZIP or RAR

Choose **Files or archives** in the same import menu. The archive should contain `Data` and `.build.info`, either at its top level or inside one StarCraft folder. If `.build.info` is outside the archive, select it together with the archive.

For a split RAR, select **every part together**, including the first part. Both `Data.part01.rar`, `Data.part02.rar`… and older `Data.rar`, `Data.r00`… sets work. Keep the original names and use parts from the same archive. Regular and solid RAR4/RAR5 are accepted; password-protected archives are not.

Extracted graphics ZIPs and RARs containing `HD2/anim` are also accepted for compatibility with earlier previews. See [archive imports](IMPORTING-ARCHIVES.md).

## Updating an existing import

If upgrading from a build before 1.6.1, import the same StarCraft folder again to add illustrated campaign pages, fonts, menu layouts and foliage data. Existing imports continue working; missing optional artwork uses the classic presentation.

Version 1.8.7 preserves additional downloaded languages that older importers could omit. If a language is missing, reimport the complete installation once, then select it in **App Options → Languages**. The source installation must already contain that language's downloaded files.

Version 1.8.8 checks the imported content before applying a language choice and explains missing game text, campaign text, campaign voices or unit voices. Built-in app translations are separate from game language packs. Partial packs may use fallback files after confirmation. Imported cinematic subtitles use the campaign-language choice too.

## Switching during a mission

Open **Game Menu → Game Options → Video Options** and enable **Show SD/HD switch**. Tap the small SD/HD switch, or slide it left for Classic and right for Remastered. The mission, camera, selected units and orders stay in place. This also works during normal replays and supported multiplayer matches.

The switch appears after a Remastered import and stays hidden on EUD maps, which require classic graphics. It is off by default.

**Enhanced lighting & effects** is also in Video Options. Turn it off if your phone needs better performance; Remastered units, terrain, menus and portraits remain available.

## CPU or GPU rendering

Choose **CPU** or **GPU** under **App Options → Graphics → Renderer**, or **Game Options → Video Options → Renderer** during play. The two controls share the same saved setting, separately from Classic/Remastered. CPU is the default.

GPU uses OpenGL ES 3 for Remastered terrain, sprites, lighting and effects. Classic keeps its original indexed drawing on the CPU and uses the GPU for palette conversion, scaling and presentation. Unsupported GPU features or a renderer failure return to CPU with a notice. Ordinary backgrounding keeps your choice.

No additional files or graphics re-import are needed. Phone performance and driver compatibility need testing on the target device.

## Memory use

Remastered cache ceilings grow automatically when Android reports enough total and available memory. Classic keeps its normal profile. Selecting Classic clears decoded HD artwork, movie caches and mapped animation data while retaining imported files and lightweight catalog information. Switching back reloads those assets; no re-import is needed.

Cache limits are ceilings, not preallocated RAM or a whole-app memory cap. See the [1.7.1 cache limits](CHANGES-1.7.1.md). Actual phone memory usage and performance still need device testing.

## Storage and interruptions

Import temporarily copies the selected files into app storage, then keeps supported game content, artwork and installed languages. Size varies with the included artwork, movies and language packs. Leave enough free space for the copied installation plus extracted content; importing a ZIP or RAR also needs temporary space for the compressed archive. Split RAR parts are staged once, without converting the archive to ZIP.

Keep the app open during import. Progress and a Cancel button are shown. A cancelled or failed import leaves the previously selected graphics available. Once import succeeds, the transferred copy on your phone is no longer needed by StarDroid.

## Compatibility

- A complete Remastered installation can supply Classic gameplay, campaigns, music and movies too; separate original MPQs are not required for a fresh complete import.
- The import runs offline and checks the local installation data. Missing or damaged files produce an error; it does not download replacement game files.
- Older partial HD2 sprite packs remain usable. Re-import the complete installation for the full set.
- EUD maps retain classic graphics for map-defined graphics compatibility.
- StarDroid uses the imported artwork with its own renderer. Lighting and some visual effects can differ from Blizzard's renderer.
- Battlefield artwork uses the HD2 resolution tier to limit memory and storage use. This is not the separate full-resolution 4K asset tier.
- Physical Android performance and compatibility should be checked on the target device. Host rendering and data-validation tests do not measure phone frame rate.

The APK and source package contain no StarCraft graphics.

The imported count describes **sprite animation types**. **999** is the full supported sprite-type catalog. Animation frames are counted separately; it does not mean only 999 units or frames are available. Existing artwork remains usable after an app update.
