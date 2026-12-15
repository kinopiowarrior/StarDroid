package org.openbw.androidtest;

import android.graphics.RectF;
import java.util.List;

/** Lower cursor stays on its selected edge, exactly one button below normal. */
final class SelectionButtonLayout149 {
  static RectF bounds(int width, float size, int side, boolean lower, List<RectF> console) {
    float edge = side == 1 ? 8 : width - size - 8;
    float top = 218 + (lower ? size : 0);
    return new RectF(edge, top, edge + size, top + size);
  }
}
