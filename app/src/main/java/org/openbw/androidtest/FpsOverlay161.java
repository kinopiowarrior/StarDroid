package org.openbw.androidtest;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;

/** A small, input-transparent display-rate readout shared by every graphics mode. */
final class FpsOverlay161 {
  static final String KEY = "fps-overlay161";
  static final float WIDTH = 80, HEIGHT = 18;
  final FrameRateCounter161 counter = new FrameRateCounter161();
  private final Paint background = new Paint();
  private final Paint text = new Paint(Paint.ANTI_ALIAS_FLAG);

  FpsOverlay161() {
    background.setColor(0x98000000);
    text.setColor(0xffecf3e9);
    text.setTextSize(11);
    text.setTypeface(Typeface.MONOSPACE);
  }

  static float left(float width) {
    return (width - WIDTH) / 2f;
  }

  void drawAtTopCenter(Canvas canvas, int logicalWidth) {
    float scale = Math.min(canvas.getWidth() / (float)Math.max(1, logicalWidth),
        canvas.getHeight() / 480f);
    if (scale <= 0) return;
    // This is called after restoring the gameplay viewport. Letterboxing must
    // not move a screen overlay down into the battlefield or off its center.
    int saved = canvas.save();
    canvas.translate(left(canvas.getWidth() / scale) * scale, 8 * scale);
    canvas.scale(scale, scale);
    draw(canvas, 0, 0);
    canvas.restoreToCount(saved);
  }

  void draw(Canvas canvas, float left, float top) {
    canvas.drawRect(left, top, left + WIDTH, top + HEIGHT, background);
    canvas.drawText(counter.label(), left + 5, top + 13, text);
  }
}
