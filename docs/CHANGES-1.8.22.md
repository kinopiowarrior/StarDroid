# StarDroid 1.8.22

- With GPU rendering enabled, Enhanced Lighting now renders water and reflections on the GPU, preserving animated water. The existing CPU path remains as a fallback.
- Fixed lowercase imported Game Speed labels.
- Added a small gap between the Remastered elapsed-time area and Save Replay button.
- Fixed the replay thumbnail panel disappearing during the menu slide animation.

Simulation, AI, saves, replays and multiplayer compatibility are unchanged.
Host tests verify rendering and workload reduction; no phone FPS gain is claimed.
See [WATER164.md](WATER164.md) and the build164 validation reports for measurements and limits.
