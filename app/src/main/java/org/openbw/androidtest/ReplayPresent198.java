package org.openbw.androidtest;

/** Controls presentation only. Replay time and command processing use the existing game clock. */
final class ReplayPresent198 {
  private double last = Double.NEGATIVE_INFINITY;
  boolean due(boolean catchingUp, boolean interaction, double now) {
    if (!catchingUp || interaction || now < last || now-last >= 1000.0/30-.5) {
      last = now;
      return true;
    }
    return false;
  }
}
