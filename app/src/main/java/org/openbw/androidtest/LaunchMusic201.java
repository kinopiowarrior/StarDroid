package org.openbw.androidtest;

import android.content.Context;
import android.content.SharedPreferences;
import java.io.File;

/** Owns the native title channel until the renderer takes the same output and playback position. */
final class LaunchMusic201 {
  static final String TRACK = "music/title.wav";
  private NativeAudio output;
  private boolean resumed, closed;
  private float effects, music;

  static byte[] read(File gameData, File cache, boolean expansion) {
    String[] bundles = expansion ? new String[]{"StarDroid-Music-BroodWar.zip", MusicData.NAME} : new String[]{MusicData.NAME};
    long wait = LaunchTiming205.begin("Audio", "Wait for title archive lock");
    synchronized (NativeSurface.class) {
      LaunchTiming205.end("Audio", "Wait for title archive lock", wait);
      for (String name : bundles) {
        boolean opened = false;
        try {
          File source = ProjectFiles.existing(gameData, name);
          if (!source.isFile()) {
            LaunchTiming205.note("Audio", "Title music bundle absent: " + name);
            continue;
          }
          File compact;
          try (LaunchTiming205.Span span = LaunchTiming205.span("Audio", "Prepare cached title track")) {
            compact = NativeData.prepareEntry(source, cache, "launch-title-music201", TRACK);
          }
          if (compact == null) continue;
          try (LaunchTiming205.Span span = LaunchTiming205.span("Audio", "Open compact music archive")) {
            opened = true;
            NativeBridge.open(10, compact.getPath());
          }
          byte[] wave;
          try (LaunchTiming205.Span span = LaunchTiming205.span("Audio", "Read title WAV")) {
            wave = NativeBridge.asset(10, TRACK);
          }
          if (wave != null && wave.length > 0) {
            LaunchTiming205.count("Audio", "Title WAV bytes", wave.length);
            return wave;
          }
        } catch (Exception unavailable) {
          LaunchTiming205.note("Audio", "Title music bundle could not supply track: " + name);
        } finally {
          if (opened) NativeBridge.open(10, "");
        }
      }
    }
    LaunchTiming205.note("Audio", "No imported title track available");
    return null;
  }

  synchronized void play(Context context, SharedPreferences prefs, byte[] wave) {
    if (closed || output != null || wave == null) return;
    boolean mute = prefs.getBoolean("muted", false);
    effects = mute ? 0 : prefs.getFloat("effects", .5f);
    music = mute || !prefs.getBoolean("music-enabled", true) ? 0 : prefs.getFloat("music", .25f);
    try (LaunchTiming205.Span span = LaunchTiming205.span("Audio", "Decode and start title in native mixer")) {
      NativeBridge.audio(true, effects, music);
      NativeBridge.sound(wave, 63, true);
    }
    try (LaunchTiming205.Span span = LaunchTiming205.span("Audio", "Create title audio output and apply focus")) {
      output = new NativeAudio(context, this::sync);
      output.foreground(resumed);
      sync();
    }
  }

  private synchronized void sync() {
    if (output != null) NativeBridge.audio(!output.canPlay(), effects, music);
  }

  synchronized void foreground(boolean active) {
    resumed = active;
    if (output != null) { output.foreground(active); sync(); }
  }

  synchronized NativeAudio take(Runnable rendererFocusChanged) {
    if (output == null) return null;
    NativeAudio retained = output;
    output = null;
    closed = true;
    retained.setFocusListener201(rendererFocusChanged);
    return retained;
  }

  synchronized void close() {
    closed = true;
    if (output == null) return;
    NativeBridge.audio(true, effects, music);
    NativeBridge.sound(null, 63, false);
    NativeAudio old = output;
    output = null;
    old.close();
  }
}
