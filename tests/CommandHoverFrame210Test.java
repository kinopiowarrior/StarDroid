package org.openbw.androidtest;

import android.graphics.RectF;
import java.util.Collections;
import java.util.List;

public final class CommandHoverFrame210Test {
  public static void main(String[] args) {
    CommandHover hover = new CommandHover();
    NativeHud.Hit marine = new NativeHud.Hit();
    marine.selectUnit = 510;
    marine.rect = new RectF(0, 0, 72, 72);
    List<NativeHud.Hit> hits = Collections.singletonList(marine);
    int checks = 0;
    for (boolean lateFrame : new boolean[] {false, true}) {
      for (long duration : new long[] {5, 50, 140, 219, 220, 221, 500}) {
        hover.begin(marine, 32, 32, 1000);
        if (lateFrame && hover.tooltip(hits, 1400) != marine)
          throw new AssertionError("Late frame failed to draw tooltip");
        boolean activated = hover.release(hits, 32, 32, 1000 + duration) == marine;
        if (activated != (duration < hover.holdMs))
          throw new AssertionError("Tap classification for " + duration + " ms, late frame " + lateFrame);
        ++checks;
      }
    }
    System.out.println("Tap and hold timing checks passed: " + checks);
  }
}
