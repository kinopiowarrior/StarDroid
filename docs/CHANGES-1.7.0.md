# StarDroid 1.7.0

Adds an optional GPU renderer for Classic and Remastered. Choose **CPU** or **GPU** in either **App Options → Graphics → Renderer** or **Game Options → Video Options → Renderer**. Both controls share one saved choice. CPU remains the default.

- **Remastered:** OpenGL ES 3 draws terrain and sprites, blends effects and applies lighting on the GPU.
- **Classic:** the original indexed drawing remains on the CPU; palette conversion, scaling and presentation use the GPU. Original palette effects stay intact.
- **Live switching:** change renderer during a mission without changing the simulation, camera, orders or selection. Classic/Remastered remains a separate setting.
- **Recovery:** ordinary backgrounding and surface recreation keep the GPU choice. Unsupported GPU features or a renderer failure return to CPU with a notice; select GPU again to retry.

Install over the previous release. Existing imported graphics, saves and settings remain compatible. No graphics re-import is required.

Android version code is **132**, for ARM64 and x86-64. Engine/replay 123, Nearby 123, Room 86 and save schema 22 remain unchanged.

## Validation scope

The final source-bound checks are listed in [VALIDATION.md](archive/VALIDATION.md) and `NATIVE-BUILD.json`. Headless GLES tests use Mesa software rendering. These checks do not measure phone frame rates or establish Android driver compatibility. A physical Android device has not been tested.

Earlier complete import and graphics-corpus results retain their original scope. Explicit continuity checks identify unchanged components; they are not fresh complete corpus reruns. Game assets and private signing keys are excluded.
