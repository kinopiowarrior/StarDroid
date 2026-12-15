# StarDroid 1.7.1

Remastered can retain more decoded graphics on devices with enough available memory. Switching to Classic now clears HD caches immediately, including mapped animation data; switching back reloads assets from the existing import. A decode already running finishes before its working buffers are freed. No re-import is needed.

The mini SD/HD switch is hidden during multiplayer, and Classic/Remastered changes are blocked until you leave the match. The saved switch preference returns afterward. CPU/GPU renderer selection remains separate.

## Remastered cache ceilings

| HD cache | Baseline | Expanded |
| --- | ---: | ---: |
| Decoded sprites | 128 MiB | 256 MiB |
| GPU sprite textures | 96 MiB | 256 MiB |
| Terrain tiles | 24 MiB | 48 MiB |
| Reusable interface artwork | 48 MiB | 96 MiB |
| Compressed movie data | 64 MiB | 96 MiB |
| Decoded movie frames | 32 MiB | 48 MiB |

Expanded limits require Android to report at least **6 GiB total RAM**, **2 GiB available RAM** and a **maximum Java heap of at least 256 MiB**, with neither low-RAM nor low-memory status. Other devices use the baseline profile. Classic uses no HD cache budget; imported files and lightweight catalog information remain available.

These are cache ceilings, not reserved memory or a whole-app RAM cap. Framebuffers, decoding scratch and other app memory are separate. The 12 MiB foliage and 72 MiB CPU HD composition bounds remain unchanged.

Install over the previous release. Existing saves, settings and imports stay compatible. Android version code is **133**, for ARM64 and x86-64. Engine/replay 123, Nearby 123, Room 86 and save schema 22 remain unchanged.

## Validation scope

Current checks are listed in [VALIDATION.md](archive/VALIDATION.md) and `NATIVE-BUILD.json`. Host tests cover profile selection, cache limits and release, graphics switching and preserved simulation state. GLES checks use Mesa software rendering; Java Android/lifecycle adapters are identified separately. Physical Android memory usage and performance remain untested.

Historical complete corpus reports retain their original scope. Game assets and private signing keys are excluded.
