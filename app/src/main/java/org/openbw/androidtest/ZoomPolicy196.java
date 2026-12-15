package org.openbw.androidtest;

import java.util.Map;

/** One persisted zoom range shared by every camera input and saved-game restore. */
final class ZoomPolicy196 {
  static final String MIN_KEY = "zoom-min-percent", MAX_KEY = "zoom-max-percent";
  static final int MIN_PERCENT = 50, MAX_PERCENT = 300;
  final int minimumPercent, maximumPercent;

  ZoomPolicy196(int minimum, int maximum) {
    minimumPercent = bounded(minimum);
    maximumPercent = Math.max(minimumPercent, bounded(maximum));
  }

  static ZoomPolicy196 fromPreferences(Map<String, ?> preferences) {
    if (preferences.containsKey(MIN_KEY) || preferences.containsKey(MAX_KEY)) {
      return new ZoomPolicy196(percent(preferences.get(MIN_KEY), MIN_PERCENT),
          percent(preferences.get(MAX_KEY), MAX_PERCENT));
    }
    Object legacy = preferences.containsKey("allow-zoom")
        ? preferences.get("allow-zoom") : preferences.get("zoom-out");
    return Boolean.FALSE.equals(legacy) ? new ZoomPolicy196(100, 100)
        : new ZoomPolicy196(MIN_PERCENT, MAX_PERCENT);
  }

  private static int bounded(int percent) {
    return Math.max(MIN_PERCENT, Math.min(MAX_PERCENT, percent));
  }

  private static int percent(Object value, int fallback) {
    if (!(value instanceof Number)) return fallback;
    double number = ((Number) value).doubleValue();
    if (Double.isNaN(number) || Double.isInfinite(number)) return fallback;
    return (int) Math.round(Math.max(MIN_PERCENT, Math.min(MAX_PERCENT, number)));
  }

  float limit(float requested) {
    if (Float.isNaN(requested) || Float.isInfinite(requested)) requested = 1;
    return Math.max(minimumPercent / 100f, Math.min(maximumPercent / 100f, requested));
  }

  boolean canZoom() { return minimumPercent < maximumPercent; }

  ZoomPolicy196 nextMinimum() {
    int next = minimumPercent >= maximumPercent ? MIN_PERCENT
        : Math.min(maximumPercent, (minimumPercent / 25 + 1) * 25);
    return new ZoomPolicy196(next, maximumPercent);
  }

  ZoomPolicy196 nextMaximum() {
    int next = maximumPercent >= MAX_PERCENT ? minimumPercent
        : Math.min(MAX_PERCENT, (maximumPercent / 25 + 1) * 25);
    return new ZoomPolicy196(minimumPercent, next);
  }
}
