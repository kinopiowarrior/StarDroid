# StarDroid 1.7.4

Android version code 136. Install over the previous release; imported data,
settings and saves remain compatible.

## Diagnostics

Open Graphics diagnostics in App Options or in-game Video Options. The view
refreshes once per second and Copy captures the displayed snapshot.

- Active graphics, CPU/GPU renderer and Classic/Standard/Expanded cache profile.
- Actual use and limits for sprites, GPU textures, terrain, foliage, interface
  artwork and animation data/buffers.
- Selection reason and device memory at selection, hits/misses/evictions,
  decode/allocation failures and cache trim history.
- Selected-versus-applied budget checks and tracked HD cleanup in Classic.

An unavailable snapshot during import is not a failed cache check. Active movie
resources may drain briefly after a trim. Cache budgets remain automatic and
fill on demand; counters are not total app RAM or proof of visual correctness.

## Menus and controls

- Remastered in-game menu text and map thumbnails use smooth presentation.
- Green Remastered menu text sits slightly lower. Brood War campaign labels
  have corrected alignment.
- Custom and multiplayer on/off options use checkboxes.
- Command hotkeys, game speed and map text language use radio choices.
- Controls guides contains Touch, Mouse/keyboard and Gamepad submenus.
- The extra selection-button cursor is centered; Classic keeps pixel edges.

## HUD and placement

- Placement survives interrupted touch/focus without accidentally confirming.
- Gas-building and compatible Terran add-on targets have placement guides.
- Build/Cancel controls no longer show an unrelated middle graphic.
- Remastered Terran widescreen decoration is shown with compact group icons.
- Neutral targets use yellow circles. Terran units display their original unit-type ranks. Kills do not promote
  ranks in the original game; authored hero captions and map rank changes are respected.
- Green Parasite Detected replaces the rank while the unit is parasitized.

## Validation

See VALIDATION.md and NATIVE-BUILD.json for the completed checks and their scope.
Host tests do not establish physical Android frame rate, driver behavior or RAM
use. The diagnostic is intended to help verify the behavior on the device.
