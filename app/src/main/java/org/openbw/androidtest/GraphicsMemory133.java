package org.openbw.androidtest;

import android.app.ActivityManager;
import android.content.Context;

/** On-demand presentation budgets; these are not a limit on the app's total RAM. */
final class GraphicsMemory133 {
  static final int CLASSIC = 0, BASE = 1, EXPANDED = 2;
  private static final long MIB = 1L << 20, GIB = 1L << 30;
  private static volatile int profile = CLASSIC;
  private static volatile String selection = "Not selected yet";
  private static volatile String lastEvent = "No cache release requested";
  private static long trims, profileChanges;
  private static volatile long eventAt;

  static String profileName(int value) {
    return value == EXPANDED ? "Expanded" : value == BASE ? "Standard" : "Classic";
  }

  static String selectionReason(boolean lowRam, boolean lowMemory,
      long total, long available, long heap) {
    if (lowRam) return "Android reports a low-RAM device";
    if (lowMemory) return "Android reports low available memory";
    if (total < 6 * GIB) return "Total RAM below 6 GiB";
    if (available < 2 * GIB) return "Available RAM below 2 GiB";
    if (heap < 256 * MIB) return "Java heap limit below 256 MiB";
    return "Expanded memory requirements met";
  }

  static String policyDiagnostics() {
    String event = lastEvent;
    long at = eventAt;
    return "Last automatic choice: " + selection + "\nCache release: " + event
        + (at == 0 ? "" : " (" + Math.max(0, (System.nanoTime() - at) / 1000000000L) + " s ago)");
  }

  static int select(Context context, boolean remastered) {
    if (!remastered) { selection = "Classic selected; HD cache limits are zero"; return CLASSIC; }
    try {
      ActivityManager manager = (ActivityManager)context.getSystemService(Context.ACTIVITY_SERVICE);
      if (manager == null) { selection = "Standard: Android memory information unavailable"; return BASE; }
      ActivityManager.MemoryInfo memory = new ActivityManager.MemoryInfo();
      manager.getMemoryInfo(memory);
      long heap = Runtime.getRuntime().maxMemory();
      boolean lowRam = manager.isLowRamDevice();
      int chosen = select(true, lowRam, memory.lowMemory, memory.totalMem, memory.availMem, heap);
      selection = profileName(chosen) + ": " + selectionReason(lowRam, memory.lowMemory,
          memory.totalMem, memory.availMem, heap)
          + "\nAt selection: total " + memory.totalMem / MIB + " MiB; available "
          + memory.availMem / MIB + " MiB; Java heap limit " + heap / MIB + " MiB"
          + "; low RAM=" + lowRam + "; low memory=" + memory.lowMemory;
      return chosen;
    } catch (RuntimeException unavailable) {
      selection = "Standard: Android memory information unavailable";
      return BASE;
    }
  }

  // Kept separate so both sides of each device threshold can be checked without
  // claiming that host adapters represent an Android device's memory behavior.
  static int select(boolean remastered, boolean lowRam, boolean lowMemory,
      long total, long available, long heap) {
    if (!remastered) return CLASSIC;
    return !lowRam && !lowMemory && total >= 6 * GIB && available >= 2 * GIB
        && heap >= 256 * MIB ? EXPANDED : BASE;
  }

  static void apply(int requested) {
    int next = requested == EXPANDED ? EXPANDED : requested == BASE ? BASE : CLASSIC;
    RemasteredArt.setMemoryLimit(next == CLASSIC ? 0 : next == EXPANDED ? 96 * MIB : 48 * MIB);
    Hd2Movie.setMemoryLimits(next == CLASSIC ? 0 : next == EXPANDED ? 48 * MIB : 32 * MIB,
        next == CLASSIC ? 0 : next == EXPANDED ? 96 * MIB : 64 * MIB);
    if (next == CLASSIC) RemasteredFont.clearMemory();
    if (profile != next) {
      ++profileChanges;
      lastEvent = "Profile changed to " + profileName(next) + " (change " + profileChanges + ")";
      eventAt = System.nanoTime();
    }
    profile = next;
  }

  /** Pressure/background release leaves the selected graphics style unchanged. */
  static void trim() {
    RemasteredArt.trimMemory();
    RemasteredFont.clearMemory();
    Hd2Movie.discardResources();
    lastEvent = "Memory/background trim " + (++trims) + "; active profile " + profileName(profile);
    eventAt = System.nanoTime();
  }

  static int currentProfile() { return profile; }
}
