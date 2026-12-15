package org.openbw.androidtest;

/** Presentation bounds around the unchanged, centered 640 x 480 menu controls. */
final class FrontendViewport131 {
  private FrontendViewport131() {}

  // Retail HD room backdrops are 1706 x 960. Keep sliding panels inside that
  // authored composition on wider phones instead of drawing into the black bars.
  static final float REMASTERED_WIDTH = 853;

  static float width(int surfaceWidth, int surfaceHeight, boolean remastered) {
    if (!remastered || surfaceWidth <= 0 || surfaceHeight <= 0) return 640;
    return Math.max(640, Math.min(REMASTERED_WIDTH, surfaceWidth * 480f / surfaceHeight));
  }

  static float left(float width) { return (640 - Math.max(640, width)) / 2; }

  // Story art fits within the available display; only interactive menu rooms
  // keep the authored width cap above. The whole illustration remains visible.
  static float storyWidth(float width) { return Math.max(640, width); }
}
