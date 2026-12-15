package org.openbw.androidtest;

/** Session-only, opt-in frame history. All timestamps use the monotonic clock. */
final class Diagnostics159 {
  private Diagnostics159() {}
  private static final int CAPACITY = 64;
  private static final long EVENT_INTERVAL_NS = 1000000000L;
  private static final Event[] events = new Event[CAPACITY];
  private static volatile boolean enabled;
  private static long originNs, lastEventNs, samples, maxTotalNs, maxDrawNs, suppressed, overwritten;
  private static int next, size;
  private static String nativeSnapshot = "Native diagnostic history has not been sampled.";
  private static final class Event {
    final long ms, frame, totalUs, drawUs;
    Event(long ms, long frame, long totalUs, long drawUs) {
      this.ms = ms; this.frame = frame; this.totalUs = totalUs; this.drawUs = drawUs;
    }
  }

  static boolean enabled() { return enabled; }
  static synchronized void setEnabled(boolean on) {
    if (enabled == on) return;
    enabled = false;
    if (on) {
      java.util.Arrays.fill(events, null);
      next = size = 0; samples = maxTotalNs = maxDrawNs = suppressed = overwritten = lastEventNs = 0;
      originNs = System.nanoTime();
      nativeSnapshot = "Native diagnostic history is starting.";
    }
    // Off freezes the last recording; a new recording starts a fresh bounded set.
    enabled = on;
  }
  static void frame(long simulationFrame, long totalNs, long drawNs, boolean gameplay) {
    if (!enabled || !gameplay) return;
    frameAt(simulationFrame, totalNs, drawNs, System.nanoTime());
  }
  // Explicit clock input allows deterministic tests without sleeping.
  static synchronized void frameAt(long simulationFrame, long totalNs, long drawNs, long now) {
    if (!enabled || simulationFrame < 0 || totalNs < 0 || drawNs < 0 || drawNs > totalNs) return;
    if (samples < Long.MAX_VALUE) ++samples;
    maxTotalNs = Math.max(maxTotalNs, totalNs); maxDrawNs = Math.max(maxDrawNs, drawNs);
    if (totalNs < 50000000L && drawNs < 33000000L) return;
    if (lastEventNs != 0 && now >= lastEventNs && now - lastEventNs < EVENT_INTERVAL_NS) { ++suppressed; return; }
    lastEventNs = now;
    events[next] = new Event(Math.max(0, (now - originNs) / 1000000L), simulationFrame, totalNs / 1000L, drawNs / 1000L);
    next = (next + 1) % CAPACITY;
    if (size < CAPACITY) ++size; else ++overwritten;
  }
  static synchronized void nativeReport(String text) {
    if (text == null) return;
    // The native sink has a stricter fixed-record bound. Also bound the bridge
    // defensively before retaining text supplied by a future native build.
    nativeSnapshot = text.length() <= 48000 ? text : text.substring(0, 48000) + "\n[history truncated]\n";
  }
  static synchronized String report() {
    StringBuilder b = new StringBuilder(1500);
    b.append("Detailed diagnostic recording: ").append(enabled ? "ON" : "OFF")
        .append(" (local, session only)\n")
        .append("Frames sampled: ").append(samples).append("; maximum work/draw: ")
        .append(maxTotalNs / 1000).append('/').append(maxDrawNs / 1000).append(" us\n")
        .append("Retained frame hitches: ").append(size).append("/64; rate-limited: ")
        .append(suppressed).append("; overwritten: ").append(overwritten).append('\n');
    for (int n = 0; n < size; ++n) {
      Event e = events[(next + CAPACITY - size + n) % CAPACITY];
      b.append("{\"schema\":159,\"ms\":").append(e.ms).append(",\"frame\":").append(e.frame)
          .append(",\"event\":\"frame_hitch\",\"total_us\":").append(e.totalUs)
          .append(",\"draw_us\":").append(e.drawUs).append("}\n");
    }
    b.append(nativeSnapshot);
    return b.toString();
  }
}
