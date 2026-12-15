package org.openbw.androidtest;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import java.util.Arrays;
import java.util.List;

/** Selection feedback and a radial view of the live HUD command card. */
final class GamepadOverlay {
  private final Paint edge = new Paint(Paint.ANTI_ALIAS_FLAG);
  private final Paint backing = new Paint(Paint.ANTI_ALIAS_FLAG);
  private final NativeHud.Hit[] slots = new NativeHud.Hit[9];
  private final NativeHud.Hit[] nextSlots = new NativeHud.Hit[9];
  private final int[] memberIds = new int[12];
  private final RectF[] memberBounds = new RectF[12];
  final RectF box = new RectF();
  boolean growing, centered, wheel;
  private int member = -1, dpadX, dpadY;
  private int wheelUnit, wheelCount, highlightedSlot = -1;
  private boolean waitForNeutral;
  private static final float RADIUS = 66f;
  private static final double CIRCLE = 2 * Math.PI;

  GamepadOverlay() {
    edge.setStyle(Paint.Style.STROKE);
    edge.setStrokeWidth(2);
    edge.setColor(0xff43ff5d);
    backing.setColor(0xe8141a20);
  }

  void reset() {
    growing = false;
    clearFocus();
    closeWheel();
    dpadX = dpadY = 0;
  }

  void clearFocus() { member = -1; }

  void selectionBounds(float x, float y, long heldMs, float zoom, int width, int bottom) {
    // Measure growth in map pixels, so the same hold selects a similar group at every zoom.
    float radius = Math.min(100, Math.max(0, heldMs - 200) * .16f) * zoom;
    box.set(Math.max(0, x - radius), Math.max(0, y - radius),
        Math.min(width - 1, x + radius), Math.min(bottom - 1, y + radius));
  }

  boolean boxReady(float zoom) { return box.width() > 5 * zoom && box.height() > 5 * zoom; }

  void drawBox(Canvas canvas, float zoom) {
    if (growing && boxReady(zoom)) canvas.drawRect(box, edge);
  }

  private int members(NativeHud hud) {
    // A recall and a D-pad press can arrive before the next HUD draw.
    String wires = NativeBridge.text(3);
    int count = 0, start = 0;
    while (start < wires.length() && count < memberIds.length) {
      int tab = wires.indexOf('\t', start);
      if (tab <= start) break;
      try { memberIds[count] = Integer.parseInt(wires.substring(start, tab)); }
      catch (NumberFormatException invalid) { break; }
      memberBounds[count] = null;
      for (NativeHud.Hit hit : hud.hits) if (hit.selectUnit == memberIds[count]) {
        memberBounds[count] = hit.rect;
        break;
      }
      count++;
      int end = wires.indexOf('\n', tab);
      if (end < 0) break;
      start = end + 1;
    }
    return count;
  }

  private int indexOfMember(int count) {
    for (int i = 0; i < count; ++i) if (memberIds[i] == member) return i;
    return -1;
  }

  int focusedUnit() { return member; }

  void drawFocus(Canvas canvas, NativeHud hud) {
    if (member < 0) return;
    int count = 0;
    RectF focus = null;
    for (NativeHud.Hit hit : hud.hits) if (hit.selectUnit >= 0) {
      count++;
      if (hit.selectUnit == member) focus = hit.rect;
    }
    if (count > 1 && focus != null) canvas.drawRect(focus, edge);
  }

  /** Consume the D-pad only when it is being used to browse a group. */
  boolean navigate(NativeHud hud, float horizontal, float vertical) {
    int x = Math.abs(horizontal) < .5f ? 0 : horizontal < 0 ? -1 : 1;
    int y = Math.abs(vertical) < .5f ? 0 : vertical < 0 ? -1 : 1;
    if (x == 0 && y == 0) {
      dpadX = dpadY = 0;
      return false;
    }
    if (x == dpadX && y == dpadY) return true;
    int count = members(hud);
    if (count < 2) { clearFocus(); return false; }
    dpadX = x;
    dpadY = y;
    int index = indexOfMember(count);
    if (index >= 0) {
      // Horizontal travel follows reading order, including the single-row HUD option.
      // Vertical travel chooses the nearest aligned icon above/below the current row.
      if (x == 0) {
        RectF current = memberBounds[index];
        int closest = -1;
        float distance = Float.MAX_VALUE;
        for (int i = 0; i < count; ++i) {
          RectF next = memberBounds[i];
          if (current == null || next == null) continue;
          float dy = (next.centerY() - current.centerY()) * y;
          float dx = Math.abs(next.centerX() - current.centerX());
          if (dy > 1 && dx < distance) { closest = i; distance = dx; }
        }
        index = closest >= 0 ? closest : (index + y + count) % count;
      } else index = (index + x + count) % count;
    } else index = 0;
    member = memberIds[index];
    return true;
  }

  private int wheelSlots(List<NativeHud.Hit> hits) {
    Arrays.fill(nextSlots, null);
    int count = 0;
    for (NativeHud.Hit hit : hits) {
      if (hit.slot >= 0 && hit.slot < slots.length && (hit.more || hit.fields != null)) {
        nextSlots[hit.slot] = hit;
        count++;
      }
    }
    if (wheel) {
      for (int i = 0; i < slots.length; i++) {
        NativeHud.Hit old = slots[i], next = nextSlots[i];
        if (old == next) continue;
        if (!sameCommand(old, next) || (old.fields != null && !old.fields[2].equals(next.fields[2]))) {
          nextPage();
          break;
        }
      }
    }
    System.arraycopy(nextSlots, 0, slots, 0, slots.length);
    wheelCount = count;
    return count;
  }

  void openWheel(List<NativeHud.Hit> hits, int unit, float stickX, float stickY) {
    if (wheelSlots(hits) == 0) return;
    wheel = true;
    wheelUnit = unit;
    clearFocus();
    nextPage();
    waitForNeutral = Math.hypot(stickX, stickY) >= .12;
  }

  void closeWheel() {
    wheel = false;
    wheelCount = 0;
    highlightedSlot = -1;
    Arrays.fill(slots, null);
  }

  void nextPage() {
    highlightedSlot = -1;
    waitForNeutral = true;
  }

  boolean sameSelection(int unit) {
    if (wheel && wheelUnit != unit) closeWheel();
    return wheel;
  }

  NativeHud.Hit highlighted() { return highlightedSlot < 0 ? null : slots[highlightedSlot]; }

  static boolean sameCommand(NativeHud.Hit shown, NativeHud.Hit fresh) {
    if (shown == null || fresh == null || shown.slot != fresh.slot) return false;
    if (shown.more || fresh.more) return shown.more && fresh.more;
    if (shown.localCancel191 || fresh.localCancel191) return shown.localCancel191 && fresh.localCancel191;
    String[] a = shown.fields, b = fresh.fields;
    // The native row and token identify the exact command, including authored EUD buttons.
    return a != null && b != null && a.length >= 18 && b.length >= 18
        && a[16].equals(b[16]) && a[17].equals(b[17]);
  }

  void aimWheel(float stickX, float stickY) {
    if (wheelCount == 0) return;
    if (Math.hypot(stickX, stickY) < .12) waitForNeutral = false;
    else if (!waitForNeutral) {
      double angle = Math.atan2(stickX, -stickY);
      int sector = Math.floorMod((int)Math.round(angle * wheelCount / CIRCLE), wheelCount);
      for (NativeHud.Hit hit : slots) if (hit != null && sector-- == 0) {
        highlightedSlot = hit.slot;
        break;
      }
    }
  }

  void drawWheel(Canvas canvas, NativeHud hud, float x, float y, int width, int height,
      float stickX, float stickY) {
    int count = wheelSlots(hud.hits);
    if (count == 0) { closeWheel(); return; }
    aimWheel(stickX, stickY);
    float inset = RADIUS + 26;
    float cx = Math.max(inset, Math.min(width - inset, x));
    float cy = Math.max(inset, Math.min(height - inset, y));
    canvas.drawCircle(cx, cy, inset, backing);
    int index = 0;
    for (NativeHud.Hit hit : slots) if (hit != null) {
      double angle = index++ * CIRCLE / count;
      float left = cx + RADIUS * (float)Math.sin(angle) - 18;
      float top = cy - RADIUS * (float)Math.cos(angle) - 17;
      hud.drawCommandFace(canvas, hit, left, top);
      if (hit.slot == highlightedSlot) canvas.drawRect(left, top, left+36, top+34, edge);
    }
  }
}
