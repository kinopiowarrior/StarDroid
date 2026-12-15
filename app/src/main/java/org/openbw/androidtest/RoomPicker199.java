package org.openbw.androidtest;

/** Scroll and hit-test the glujoin list in the existing 640x480 menu coordinates. */
final class RoomPicker199 {
  static final int LEFT=64, TOP=92, RIGHT=348, ROW=25, BOTTOM=TOP+8*ROW;

  static float clampOffset(float offset, int rooms) {
    return Math.max(0,Math.min(offset,Math.max(0,rooms*ROW-(BOTTOM-TOP))));
  }

  static boolean contains(float x,float y) { return x>=LEFT && x<RIGHT && y>=TOP && y<BOTTOM; }
}
