package org.openbw.androidtest;

import java.util.Locale;

/** Render-worker counter of successfully presented frames, not simulation ticks. */
final class FrameRateCounter161 {
  static final long SAMPLE_NS = 500_000_000L;
  private boolean active, started;
  private long windowStart, previous, intervals;
  private double rate = Double.NaN;
  private String label = "-- FPS";

  void reset() {
    active = started = false;
    intervals = 0;
    rate = Double.NaN;
    label = "-- FPS";
  }

  void setActive(boolean value) {
    if (value == active) return;
    reset();
    active = value;
  }

  void presented(long now) {
    if (!active) return;
    if (!started || now < previous) {
      started = true;
      windowStart = previous = now;
      intervals = 0;
      rate = Double.NaN;
      label = "-- FPS";
      return;
    }
    if (now == previous) return;
    previous = now;
    intervals++;
    long elapsed = now - windowStart;
    if (elapsed < SAMPLE_NS) return;
    rate = intervals * 1_000_000_000.0 / elapsed;
    label = String.format(Locale.ROOT, "%.1f FPS", rate);
    windowStart = now;
    intervals = 0;
  }

  String label() { return label; }
  double rate() { return rate; }
}
