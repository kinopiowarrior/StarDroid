package org.openbw.androidtest;

import android.content.SharedPreferences;

/** Device renderer choice shared by App Options and the live game's Video Options. */
final class RendererSettings {
  static final int CPU = 0;
  static final int GPU = 1;
  static final String KEY = "renderer-mode";

  private RendererSettings() {}

  static int read(SharedPreferences prefs) {
    try {
      return normalize(prefs.getInt(KEY, CPU));
    } catch (ClassCastException ignored) {
      return CPU;
    }
  }

  static int normalize(int mode) {
    return mode == GPU ? GPU : CPU;
  }

  static void write(SharedPreferences prefs, int mode) {
    prefs.edit().putInt(KEY, normalize(mode)).apply();
  }
}
