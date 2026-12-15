package org.openbw.androidtest;

import java.io.FileInputStream;
import java.util.HashMap;
import java.util.Map;

/** Host tests execute the production zoom policy and translation loader. */
public final class ZoomPolicy196Test {
  static int checks;
  static void check(boolean condition, String message) {
    checks++;
    if (!condition) throw new AssertionError(message);
  }
  static void close(float actual, float expected, String message) {
    check(Math.abs(actual - expected) < .0001f, message + ": " + actual);
  }
  static Map<String,Object> prefs(Object... entries) {
    Map<String,Object> result = new HashMap<>();
    for (int i = 0; i < entries.length; i += 2) result.put((String)entries[i], entries[i + 1]);
    return result;
  }
  static void bounds(ZoomPolicy196 p, int min, int max, String label) {
    check(p.minimumPercent == min && p.maximumPercent == max, label);
  }
  public static void main(String[] args) throws Exception {
    bounds(ZoomPolicy196.fromPreferences(prefs()), 50, 300, "Fresh install range");
    bounds(ZoomPolicy196.fromPreferences(prefs("allow-zoom", true)), 50, 300, "Enabled legacy range");
    bounds(ZoomPolicy196.fromPreferences(prefs("allow-zoom", false)), 100, 100, "Disabled legacy range");
    bounds(ZoomPolicy196.fromPreferences(prefs("zoom-out", false)), 100, 100, "Older disabled legacy range");
    bounds(ZoomPolicy196.fromPreferences(prefs("zoom-out", false, "allow-zoom", true)), 50, 300,
        "Newer legacy gate takes precedence");
    bounds(ZoomPolicy196.fromPreferences(prefs("zoom-out", true, "allow-zoom", false)), 100, 100,
        "Disabled newer legacy gate takes precedence");
    bounds(ZoomPolicy196.fromPreferences(prefs("allow-zoom", false, ZoomPolicy196.MIN_KEY, 75,
        ZoomPolicy196.MAX_KEY, 200)), 75, 200, "Explicit range supersedes retired toggle");
    bounds(ZoomPolicy196.fromPreferences(prefs(ZoomPolicy196.MIN_KEY, "invalid",
        ZoomPolicy196.MAX_KEY, Float.NaN)), 50, 300, "Malformed range safely defaults");
    bounds(ZoomPolicy196.fromPreferences(prefs(ZoomPolicy196.MIN_KEY, Integer.MIN_VALUE,
        ZoomPolicy196.MAX_KEY, Integer.MAX_VALUE)), 50, 300, "Out of range settings normalize");
    for (int min = 50; min <= 300; min += 25) for (int max = min; max <= 300; max += 25) {
      ZoomPolicy196 p = new ZoomPolicy196(min, max);
      bounds(p, min, max, "Valid pair retained");
      check(p.canZoom() == (min != max), "Fixed range reports no camera zoom");
      close(p.limit(-Float.MAX_VALUE), min / 100f, "Zoom lower clamp");
      close(p.limit(Float.MAX_VALUE), max / 100f, "Zoom upper clamp");
      float safeOne = Math.max(min / 100f, Math.min(max / 100f, 1f));
      for (float invalid : new float[]{Float.NaN, Float.POSITIVE_INFINITY, Float.NEGATIVE_INFINITY})
        close(p.limit(invalid), safeOne, "Invalid zoom cannot create invalid world dimensions");
      for (float requested : new float[]{.01f, .5f, .67f, .75f, 1f, 1.33f, 1.75f, 2f, 3f, 8f}) {
        float expected = Math.max(min / 100f, Math.min(max / 100f, requested));
        close(p.limit(requested), expected, "Requested camera zoom");
        for (int width : new int[]{640, 853, 1067, 1600}) {
          int w = Math.max(160, Math.round(width / p.limit(requested)));
          int h = Math.max(160, Math.round(480 / p.limit(requested)));
          check(w >= 160 && w <= 3200 && h >= 160 && h <= 960,
              "Bounds preserve existing native viewport envelope");
        }
      }
      ZoomPolicy196 lower = p.nextMinimum(), upper = p.nextMaximum();
      check(lower.maximumPercent == max && lower.minimumPercent >= 50 && lower.minimumPercent <= max,
          "Changing minimum preserves valid maximum");
      check(upper.minimumPercent == min && upper.maximumPercent >= min && upper.maximumPercent <= 300,
          "Changing maximum preserves valid minimum");
      bounds(p, min, max, "Policy remains immutable");
      ZoomPolicy196 roundtrip = ZoomPolicy196.fromPreferences(prefs(ZoomPolicy196.MIN_KEY, min,
          ZoomPolicy196.MAX_KEY, max));
      bounds(roundtrip, min, max, "Saved range round trip");
    }
    for (int invalidMin : new int[]{Integer.MIN_VALUE, -1, 49, 301, Integer.MAX_VALUE})
      for (int invalidMax : new int[]{Integer.MIN_VALUE, -1, 49, 301, Integer.MAX_VALUE}) {
        ZoomPolicy196 p = new ZoomPolicy196(invalidMin, invalidMax);
        check(p.minimumPercent >= 50 && p.maximumPercent <= 300 && p.minimumPercent <= p.maximumPercent,
            "Malformed pair always has ordered safe bounds");
      }
    ZoomPolicy196 fixed = new ZoomPolicy196(150, 150);
    close(fixed.limit(.5f), 1.5f, "Equal bounds lock lower requests");
    close(fixed.limit(3f), 1.5f, "Equal bounds lock upper requests");
    ZoomPolicy196 lowerCycle = new ZoomPolicy196(50, 300), upperCycle = new ZoomPolicy196(50, 50);
    for (int i = 0; i < 11; i++) {
      bounds(lowerCycle, 50 + i * 25, 300, "Every minimum percentage reachable");
      bounds(upperCycle, 50, 50 + i * 25, "Every maximum percentage reachable");
      lowerCycle = lowerCycle.nextMinimum(); upperCycle = upperCycle.nextMaximum();
    }
    bounds(lowerCycle, 50, 300, "Minimum wraps at maximum");
    bounds(upperCycle, 50, 50, "Maximum wraps at ceiling");
    PortText.load(new FileInputStream(args[0]));
    int languages = 0;
    for (String language : new String[]{"en", "ru", "de", "es", "fr", "zh", "zh-TW", "ko", "ja"}) {
      PortText.select(language);
      for (String label : new String[]{"Minimum zoom", "Maximum zoom"}) {
        String translated = PortText.text(label);
        check(translated != null && !translated.isEmpty(), "Missing translated zoom caption");
        if (!language.equals("en")) check(!translated.equals(label), "Zoom caption falls back to English");
      }
      languages++;
    }
    System.out.println("RESULT {\"passed\":true,\"checks\":" + checks
        + ",\"validRangePairs\":66,\"languages\":" + languages + "}");
  }
}
