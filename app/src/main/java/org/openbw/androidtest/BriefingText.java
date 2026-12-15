package org.openbw.androidtest;

import java.util.*;

/** Continuous scrolling follows speech, with the first viewport held until needed. */
final class BriefingText {
  static int activeLine(List<String> lines, double position, double spokenDuration) {
    if (lines.isEmpty()) return -1;
    if (spokenDuration <= 0) return lines.size() - 1;
    double total = 0;
    for (String line : lines) total += weight(line);
    double progress = Math.max(0, Math.min(1, position / spokenDuration)) * total;
    for (int i = 0; i < lines.size() - 1; i++) {
      progress -= weight(lines.get(i));
      if (progress < 0) return i;
    }
    return lines.size() - 1;
  }
  private static double weight(String line) {
    double result = 1;
    for (char c : NativeArt.clean(line).toCharArray())
      result += Character.isLetterOrDigit(c) ? 1 : ".!?;:".indexOf(c) >= 0 ? 5 : c == ',' ? 2 : .4;
    return result;
  }
  static float scrollFor(int line, int height) {
    return Math.max(0, (line + 1) * 19 - height);
  }

  static float scroll(List<String> lines, double position, double duration, int height) {
    // 1.16.1 46CDD0: a four-second lead-in for longer clips, then a
    // one-pixel timer. The last line can travel to the middle of the box.
    int content = lines.size() * 19;
    if (height <= 0 || content < height || duration <= 0 || position <= 0) return 0;
    int half = height / 2;
    int distance = Math.max(1, Math.max(half, content - half));
    int hold = duration > 4000 ? 4000 : 0;
    long interval = Math.max(1, ((long)duration - hold) / distance);
    return Math.min(distance, Math.max(0, (long)position - hold) / interval);
  }
}
