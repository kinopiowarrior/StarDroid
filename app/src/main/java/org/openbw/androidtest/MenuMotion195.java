package org.openbw.androidtest;

/** Motion of the existing BIN menu panels and the alpha of their attached movies. */
final class MenuMotion195 {
  static final int ENTER_MS = 670, EXIT_MS = 365;

  static float offset(float distance, double elapsedMs, boolean leaving) {
    double progress = Math.min(1, Math.max(0, elapsedMs / (leaving ? EXIT_MS : ENTER_MS)));
    double remaining = Math.pow(1 - progress, 3);
    return (float)(distance * (leaving ? 1 - remaining : remaining));
  }

  static int fade(int level, int flags, boolean hovered, int ticks) {
    if ((flags & 1) == 0) return (flags & 2) != 0 && !hovered ? 30 : 100;
    int target = (flags & 2) == 0 || hovered ? 100 : 30;
    int step = Math.min(7, ticks) * 15;
    return level < target ? Math.min(target, level + step) : Math.max(target, level - step);
  }
}
