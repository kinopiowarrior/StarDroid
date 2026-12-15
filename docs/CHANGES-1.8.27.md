# StarDroid 1.8.27

- Classic battlefield drawing now uses the GPU when GPU rendering is selected:
  terrain, sprites, stars, creep, palette effects, shadows, cloak, fog and
  placement tint. Exact palette tables and ordered batching preserve the
  original appearance. CPU rendering remains available.
- Fixes false import conflicts when an installation contains both shared and
  localized SD Classic resources. Truly conflicting content remains rejected.
- Displays ordinary on-screen “Name was eliminated.” notices in skirmishes.
- A defeated network player keeps watching the remaining opponents until one
  winning side remains. Surviving players and computers continue normally.
  Campaign and UMS rules remain unchanged.
- Adds bounded EUD per-unit button-set overrides and the original CUnit
  scratch byte used during Poker Defense cleanup. State is saved and included
  in synchronization; old continuations keep their previous behavior.

## Poker Defense 7.1.4

The previous build fixed several early EUD data accesses but still stopped on
a per-unit command-card change after the first hand. This update supports that
change and a later scratch-byte write used when the map ends a run.

Start a **new Use Map Settings game**, then choose these **EUD options**:

- **Modern timing**
- **64-bit wireframes**
- **Continue after EUD errors: off**

The wireframe setting is independent of Classic/Remastered graphics. Old saved
attempts retain their old EUD capability. The original map is not modified.

The tested route reaches four rounds and a normal defeat without recovering
or ignoring EUD errors. Card commands, save/load continuation and replay are
also exercised. Later rounds, victory and a full human playthrough remain
unverified. This is bounded native data compatibility; no Windows executable
or DLL code is run.

## Compatibility and limits

Same application ID and signing certificate: install over the current app.
No game-data re-import is required. Multiplayer peers must all use build169.
Save schema27 reads schemas1–26. App replay engines160,161 and168 remain
admitted with their original EUD behavior.

Two unusual Classic image effects retain exact CPU fallbacks: in-place
byte-offset distortion and textured warp. Simulation, AI, asset preparation
and UI work still use the CPU. Host rendering tests do not establish phone
FPS, battery savings or two-phone radio reliability. See `CLASSIC-GPU169.md`
and the current validation reports for measured scope.
