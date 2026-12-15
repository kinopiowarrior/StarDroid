# StarDroid 1.9.78 — Less debris on tarmac

Remastered maps now show fewer scraps of paper on Badlands tarmac and Space Platform floors. The piles stay farther apart and remain in place as you scroll or rewind a replay. Thanks to aandrasescu for the comparison screenshots in [#29](https://github.com/kinopiowarrior/StarDroid/issues/29).

This update only changes how the scenery is drawn. Campaign AI, skirmish AI, saves, replays and multiplayer rules are unchanged from 1.9.77.

## Updating

Install [StarDroid-1.9.78.apk](https://github.com/kinopiowarrior/StarDroid/releases/download/v1.9.78/StarDroid-1.9.78.apk) over the existing app. No re-import is needed. This is Android build 259. The simulation, replay format and multiplayer protocols remain at version 258. The save format remains at 67.

## Verification

The renderer now applies a single spacing check to the three paper variants after choosing the decoration. Other decorations keep their original selection and spacing. The check uses map coordinates and never consumes game randomness.

A desktop test reconstructed three sets of paper locations from the Android screenshots. It used generated artwork and the same locations in both versions.

| Test area | Piles in 1.9.77 | Piles in 1.9.78 |
| --- | ---: | ---: |
| Badlands base | 22 | 0 |
| Badlands road | 17 | 1 |
| Space Platform | 12 | 3 |

CPU and OpenGL ES output matched in each test. These are placement tests with synthetic terrain data. Exact PC positions and performance on the reported handheld remain unverified.

[Changes in 1.9.77](CHANGES-1.9.77.md) · [All downloads](https://github.com/kinopiowarrior/StarDroid/releases/tag/v1.9.78)
