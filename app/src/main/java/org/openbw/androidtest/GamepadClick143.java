package org.openbw.androidtest;

/** Counts completed controller clicks without treating a drag or hold as a tap. */
final class GamepadClick143 {
  private static final long WINDOW_MS = 300;
  private static final float DISTANCE = 6;
  private long pressedAt, releasedAt;
  private float pressedX, pressedY, releasedX, releasedY;
  private boolean pressed, candidate, armed;
  private int clicks = 1;

  int press(long now, float x, float y, boolean selection) {
    clicks = selection && armed && now >= releasedAt && now - releasedAt <= WINDOW_MS
        && near(x, y, releasedX, releasedY) ? 2 : 1;
    armed = false;
    pressed = true;
    candidate = selection;
    pressedAt = now;
    pressedX = x;
    pressedY = y;
    return clicks;
  }

  void move(float x, float y) {
    if (pressed && !near(x, y, pressedX, pressedY)) candidate = false;
    if (armed && !near(x, y, releasedX, releasedY)) armed = false;
  }

  int release(long now, float x, float y) {
    move(x, y);
    boolean tapped = pressed && candidate && now >= pressedAt && now - pressedAt <= WINDOW_MS;
    if (!tapped) clicks = 1;
    armed = tapped && clicks == 1;
    if (armed) {
      releasedAt = now;
      releasedX = x;
      releasedY = y;
    }
    pressed = candidate = false;
    return clicks;
  }

  void reset() {
    pressed = candidate = armed = false;
    clicks = 1;
  }

  private static boolean near(float x, float y, float originX, float originY) {
    float dx = x - originX, dy = y - originY;
    return dx * dx + dy * dy <= DISTANCE * DISTANCE;
  }
}
