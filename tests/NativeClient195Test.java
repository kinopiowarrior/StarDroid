package org.openbw.androidtest;

import android.content.SharedPreferences;
import java.lang.reflect.Proxy;
import java.util.HashMap;
import java.util.Map;

final class NativeClient195Test {
  static int checks;
  static void check(boolean ok, String message) {
    if (!ok) throw new AssertionError(message);
    ++checks;
  }

  public static void main(String[] argv) {
    Map<String, Object> values = new HashMap<>();
    SharedPreferences raw = (SharedPreferences) Proxy.newProxyInstance(
        NativeClient195Test.class.getClassLoader(), new Class[]{SharedPreferences.class},
        (proxy, method, args) -> values.getOrDefault(args[0], args[1]));
    NativePreferences prefs = new NativePreferences(raw);
    for (Object invalid : new Object[]{"120", 0, -5, 240}) {
      values.put("fps", invalid);
      check(prefs.getInt("fps", 60) == 60, "bad stored FPS");
    }
    for (int valid : new int[]{30, 60, 90, 120}) {
      values.put("fps", valid);
      check(prefs.getInt("fps", 60) == valid, "valid FPS");
    }
    for (Object invalid : new Object[]{"42", -4f, 0f, Float.NaN, Float.POSITIVE_INFINITY}) {
      values.put("frame-ms", invalid);
      check(prefs.getFloat("frame-ms", 42) == 42, "bad saved speed");
    }
    for (float valid : new float[]{2.625f, 42f, 167f}) {
      values.put("frame-ms", valid);
      check(prefs.getFloat("frame-ms", 42) == valid, "valid speed");
    }
    values.put("wide", "false");
    check(!prefs.getBoolean("wide", false), "wrong boolean preference type");
    for (float distance : new float[]{-2048, -200, -2, 2, 200, 2048}) {
      check(MenuMotion195.offset(distance, 335, false) == distance / 8, "panel entry midpoint");
      check(MenuMotion195.offset(distance, 182.5, true) == distance * 7 / 8, "panel exit midpoint");
      check(MenuMotion195.offset(distance, 670, false) == 0, "panel entry settled");
      check(MenuMotion195.offset(distance, 365, true) == distance, "panel exit settled");
    }
    int level = 0;
    for (int t = 1; t <= 7; t++) {
      level = MenuMotion195.fade(level, 1, false, 1);
      check(level == Math.min(100, 15*t), "regular movie fade");
    }
    check(MenuMotion195.fade(0, 3, false, 7) == 30, "idle dimmed movie");
    check(MenuMotion195.fade(30, 7, true, 2) == 60, "hover brightens");
    check(MenuMotion195.fade(100, 7, false, 2) == 70, "hover exit dims");
    check(CampaignTitles192.historyRow(301) == 57 && CampaignTitles192.historyRow(510) == 84, "history indices");
    check(CampaignTitles192.historyRow(415) == 70 && CampaignTitles192.historyRow(599) == 0, "branch history");
    System.out.println("PASS " + checks + " settings, history indices, and menu timing checks");
  }
}
