package org.openbw.androidtest;

import java.util.function.IntUnaryOperator;

/** Local camera adapter for the authored seven-level, seven-step classic table. */
final class EudScroll102 {
  private static final double STEP_MS = 42;
  private static final int[] LAST_STEP = {16, 24, 24, 32, 40, 48, 64};
  private final IntUnaryOperator table;
  private double heldMs;
  private int row = -1, signX, signY;
  double dx, dy;

  EudScroll102(IntUnaryOperator table) { this.table = table; }

  void reset() { heldMs = dx = dy = 0; row = -1; signX = signY = 0; }

  // Existing Android speed percentages map monotonically to the seven classic
  // rows. Keep ordinary scrolling unchanged unless a map edits this table.
  static int row(double speed) {
    if (!Double.isFinite(speed)) return 0;
    return Math.max(0, Math.min(6, (int) Math.round((speed - .25) * 6 / 2.25)));
  }

  boolean pan(boolean enabled, double ms, double x, double y, double zoom, double speed) {
    dx = dy = 0;
    if (!enabled) { reset(); return false; }
    if (!Double.isFinite(ms) || ms <= 0 || !Double.isFinite(zoom) || zoom <= 0
        || !Double.isFinite(speed) || speed <= 0 || !Double.isFinite(x) || !Double.isFinite(y)) {
      reset(); return true;
    }
    x = Math.max(-1, Math.min(1, x)); y = Math.max(-1, Math.min(1, y));
    if (x == 0 && y == 0) { reset(); return true; }
    int nextRow = row(speed), sx = (int) Math.signum(x), sy = (int) Math.signum(y);
    if (nextRow != row || sx * signX < 0 || sy * signY < 0) heldMs = 0;
    row = nextRow; signX = sx; signY = sy;
    double remaining = Math.min(50, ms), distance = 0;
    // Integrate across step boundaries so 60/120Hz presentation gives the same
    // camera displacement. Delayed/resumed frames never accrue a large jump.
    while (remaining > 0) {
      int step = Math.min(6, 1 + (int) Math.floor(heldMs / STEP_MS));
      double span = step == 6 ? remaining : Math.min(remaining, step * STEP_MS - heldMs);
      if (span <= 0) { heldMs = step * STEP_MS; continue; }
      int pixels = Math.max(0, Math.min(255, table.applyAsInt(row * 7 + step)));
      distance += span * .001 * 480 * speed * pixels / LAST_STEP[row] / zoom;
      heldMs = Math.min(6 * STEP_MS, heldMs + span); remaining -= span;
    }
    dx = distance * x; dy = distance * y;
    return true;
  }

  static double edgeDirection(double position, double end, double near, double far) {
    if (position < near) return -Math.min(1, (near - position) / near);
    if (position > end - far) return Math.min(1, (position - end + far) / far);
    return 0;
  }
}
