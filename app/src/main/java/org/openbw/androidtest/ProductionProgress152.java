package org.openbw.androidtest;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Rect;
import android.graphics.RectF;

/** Progress fills the frame interior without painting its rim or texture padding. */
final class ProductionProgress152 {
  private final RectF bounds = new RectF();
  private final RectF fillBounds = new RectF();
  private Bitmap measuredFull;
  private Bitmap measuredEmpty;
  private Rect classicFill;

  /** Find the authored green rows once, without stretching stripe widths. */
  private Rect classicFill(Bitmap empty, Bitmap full) {
    if (measuredFull == full && measuredEmpty == empty) return classicFill;
    measuredFull = full;
    measuredEmpty = empty;
    classicFill = null;
    int width = full.getWidth(), height = full.getHeight();
    int top = height, bottom = -1;
    // Ignore decorative side caps. All three Classic consoles use green
    // progress stripes, even though their surrounding frames have other colors.
    for (int y = 0; y < height; y++) {
      for (int x = width / 8; x < width - width / 8; x++) {
        int pixel = full.getPixel(x, y);
        int red = (pixel >> 16) & 255, green = (pixel >> 8) & 255, blue = pixel & 255;
        int background = empty.getPixel(x * empty.getWidth() / width,
            y * empty.getHeight() / height);
        if ((pixel >>> 24) >= 128 && green > red + 8 && green > blue + 8
            && (pixel & 0xffffff) != (background & 0xffffff)) {
          top = Math.min(top, y);
          bottom = y;
          break;
        }
      }
    }
    if (bottom >= top) classicFill = new Rect(0, top, width, bottom + 1);
    return classicFill;
  }

  void draw(Canvas canvas, Bitmap empty, Bitmap full, float x, float y, int percent,
      Paint paint) {
    if (empty == null) return;
    float width = empty.getWidth(), height = empty.getHeight();
    if (height > 4 && RemasteredArt.replacement(empty) == null) height -= 1;
    bounds.set(x, y, x + width, y + height);
    RemasteredArt.draw(canvas, empty, null, bounds, paint);
    int amount = Math.max(0, Math.min(100, percent));
    if (full == null || amount == 0 || width <= 4 || height <= 4) return;
    // Original full PCXs include the rim; imported counterparts can contain
    // only the fill and opaque padding. Never paint that padding over pbrempt.
    // Both source textures map to the frame size, even if their sizes differ.
    float left = x + 2, top = y + 2;
    int saved = canvas.save();
    try {
      canvas.clipRect(left, top, left + (width - 4) * amount / 100f, y + height - 2);
      Rect strip = RemasteredArt.replacement(full) == null ? classicFill(empty, full) : null;
      if (strip != null) {
        // Keep the authored stripes and stretch only across the interior.
        fillBounds.set(x, top, x + width, y + height - 2);
        RemasteredArt.draw(canvas, full, strip, fillBounds, paint);
      } else RemasteredArt.draw(canvas, full, null, bounds, paint);
    } finally { canvas.restoreToCount(saved); }
  }
}
