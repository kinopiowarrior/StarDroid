package org.openbw.androidtest;

import android.content.Context;
import android.content.SharedPreferences;
import java.util.Map;
import java.util.Set;

/** Keep saved settings readable after migration or a partially restored backup. */
final class NativePreferences implements SharedPreferences {
  private final SharedPreferences stored;

  static NativePreferences open(Context context) {
    return new NativePreferences(context.getSharedPreferences("native-settings", 0));
  }

  NativePreferences(SharedPreferences stored) { this.stored = stored; }

  @Override public int getInt(String key, int fallback) {
    int value;
    try { value = stored.getInt(key, fallback); }
    catch (ClassCastException invalid) { return fallback; }
    if (key.equals("fps") && value != 30 && value != 60 && value != 90 && value != 120) return fallback;
    if (key.equals("speed") && (value < 3 || value > 167)) return fallback;
    return value;
  }

  @Override public float getFloat(String key, float fallback) {
    float value;
    try { value = stored.getFloat(key, fallback); }
    catch (ClassCastException invalid) { return fallback; }
    if (Float.isNaN(value) || Float.isInfinite(value)) return fallback;
    if (key.equals("frame-ms") && (value < 2.625f || value > 167f)) return fallback;
    return value;
  }

  @Override public boolean getBoolean(String key, boolean fallback) {
    try { return stored.getBoolean(key, fallback); }
    catch (ClassCastException invalid) { return fallback; }
  }

  @Override public String getString(String key, String fallback) {
    try { return stored.getString(key, fallback); }
    catch (ClassCastException invalid) { return fallback; }
  }

  @Override public long getLong(String key, long fallback) {
    try { return stored.getLong(key, fallback); }
    catch (ClassCastException invalid) { return fallback; }
  }

  @Override public Set<String> getStringSet(String key, Set<String> fallback) {
    try { return stored.getStringSet(key, fallback); }
    catch (ClassCastException invalid) { return fallback; }
  }

  @Override public boolean contains(String key) { return stored.contains(key); }
  @Override public Map<String, ?> getAll() { return stored.getAll(); }
  @Override public Editor edit() { return stored.edit(); }
  @Override public void registerOnSharedPreferenceChangeListener(OnSharedPreferenceChangeListener listener) {
    stored.registerOnSharedPreferenceChangeListener(listener);
  }
  @Override public void unregisterOnSharedPreferenceChangeListener(OnSharedPreferenceChangeListener listener) {
    stored.unregisterOnSharedPreferenceChangeListener(listener);
  }
}
