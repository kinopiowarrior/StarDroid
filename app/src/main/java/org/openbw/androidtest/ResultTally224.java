package org.openbw.androidtest;

import java.util.List;

/** Retail score timer. Columns count independently, including the tab's total. */
final class ResultTally224 {
  private final long[][] current, target;
  private final int[][] scale;
  private double pendingMs;
  boolean running = true;
  final boolean hasColumnScore;

  ResultTally224(List<int[]> rows, int tab) {
    current = new long[rows.size()][4];
    target = new long[rows.size()][4];
    scale = new int[rows.size()][4];
    boolean positive = false;
    for (int i = 0; i < rows.size(); i++) {
      long[] values = values(rows.get(i), tab);
      for (int j = 0; j < values.length; j++) {
        long value = Math.max(0, values[j]);
        long ratio = value == 0 ? 0 : 256 / value;
        int multiplier = ratio > 8 ? 16 : ratio > 1 ? 8 : 1;
        scale[i][j] = multiplier;
        target[i][j] = value * multiplier;
        if (j < 3 && value > 0) positive = true;
      }
    }
    hasColumnScore = positive;
  }

  static String clock225(int seconds) {
    int s = Math.max(0, seconds);
    return (s >= 3600 ? s / 3600 + ":" : "") +
        String.format(java.util.Locale.ROOT, "%02d:%02d", (s / 60) % 60, s % 60);
  }

  static int compare225(int[] a, int[] b, int tab) {
    boolean wonA = a[17] == 3 || a[17] == 4, wonB = b[17] == 3 || b[17] == 4;
    if (wonA != wonB) return wonA ? -1 : 1;
    int byScore = Long.compare(values(b,tab)[3], values(a,tab)[3]);
    return byScore == 0 ? Integer.compare(a[16],b[16]) : byScore;
  }

  // The PC sorts the eight slots by swapping the highest remaining entry.
  // A displaced player receives the positional tie break of its new slot.
  // Keep the wrapping arithmetic local to ranking. Display totals stay long.
  private static int weight226(int[] row, int position, int tab) {
    if (row == null) return Integer.MIN_VALUE + 1;
    int score = (int)values(row, tab)[3] * 8 + 8 - position;
    if (row[18] != 1 && row[18] != 11) {
      if (row[17] == 3 || row[17] == 4) score += 0x3fffffff;
      if (row[17] == 2) score -= 0x3fffffff;
    }
    return score;
  }

  static void rank226(List<int[]> rows, List<String> names, List<Integer> difficulties, int tab) {
    int[] indices = new int[8];
    java.util.Arrays.fill(indices, -1);
    for (int i = 0; i < rows.size(); i++) {
      int slot = rows.get(i)[16];
      if (slot < 0 || slot >= 8 || indices[slot] >= 0) {
        for (slot = 0; slot < 8 && indices[slot] >= 0; slot++) {}
        if (slot == 8) return;
      }
      indices[slot] = i;
    }
    for (int first = 0; first < rows.size(); first++) {
      int best = first, high = Integer.MIN_VALUE;
      for (int j = first; j < 8; j++) {
        int idx = indices[j];
        int w = weight226(idx < 0 ? null : rows.get(idx), j, tab);
        if (w > high) { high = w; best = j; }
      }
      int displaced = indices[first];
      indices[first] = indices[best];
      indices[best] = displaced;
    }
    // Never drop a row when a pathological score ranks below an empty slot.
    List<int[]> original = new java.util.ArrayList<>(rows);
    List<String> labels = new java.util.ArrayList<>(names);
    List<Integer> levels = new java.util.ArrayList<>(difficulties);
    int out = 0;
    for (int idx : indices) if (idx >= 0) {
      rows.set(out, original.get(idx));
      names.set(out, labels.get(idx));
      difficulties.set(out++, levels.get(idx));
    }
  }

  static long[] values(int[] r, int tab) {
    long resources = (long)r[5] + r[6];
    switch (tab) {
      case 1: return new long[] {r[3], r[8], r[9], r[12]};
      case 2: return new long[] {r[4], r[10], r[11], r[13]};
      case 3: return new long[] {r[5], r[6], Math.max(0L, (long)r[14] + r[15]), resources};
      default: return new long[] {r[12], r[13], resources, (long)r[12] + r[13] + resources};
    }
  }

  long shown(int row, int column) { return current[row][column] / scale[row][column]; }

  // A final timer tick observes all counters at their targets before the ending cue.
  boolean advance(double elapsedMs) {
    if (!running) return false;
    pendingMs += Math.max(0, elapsedMs);
    while (pendingMs >= 20) {
      pendingMs -= 20;
      boolean changed = false;
      for (int i = 0; i < target.length; i++) {
        for (int j = 0; j < target[i].length; j++) {
          long left = target[i][j] - current[i][j];
          if (left == 0) continue;
          current[i][j] += Math.min(left, Math.max(4L, left / 8));
          changed = true;
        }
      }
      if (!changed) { running = false; return true; }
    }
    return false;
  }
}
