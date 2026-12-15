# Menu repairs in 1.7.5

The Replay button's original PCX is drawn as one sliding assembly in every briefing room. The earlier Terran/Zerg split left its lower support fixed in place. The button movie and caption still use the same panel transform.

Start's idle, hover and glow layers use the briefing's continuous animation clock in Classic and Remastered. Entering or leaving hover no longer resets the hover playhead. Remastered retains the visible appearance while an inactive companion decodes a frame near the current phase; an old prewarmed frame zero is not accepted as a current hover image. This uses the existing bounded decoder and frame ownership. Zerg's transparent steam stays above its continuously animated crystal.

The original BIN campaign layouts omit two decorative rectangles present in the imported retail JSON. Both Remastered campaign selectors now draw `hd2/glue/palcs/backgndl.dds` and `backgndr.dds`, with the corners attached to the presentation viewport edges. The existing full-width backdrop supplies the connecting top and bottom rails. The bottom buttons, captions and hit areas retain their coordinates. No new artwork import is required when these files are already installed.

Validation uses the production Java menu classes with actual imported PCX, DDS, fonts and separately decoded movie frames. `run_menu_visual137.py` verifies shared clocks, full Replay bitmap drawing/translation, and both campaign borders at 4:3 and widescreen sizes. The asynchronous decoder handoff, hidden stale frames, loop seam, memory trimming and close races are exercised separately by `run_menu_handoff137.py` with controlled JNI boundaries. These are host tests, not physical Android playback or device FPS measurements. No game artwork is included in the source package.
