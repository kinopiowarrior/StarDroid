package org.openbw.androidtest;

import android.media.AudioAttributes;
import android.media.AudioFocusRequest;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioTrack;
import android.content.Context;
import android.os.Handler;
import android.os.Looper;

/** A single streaming mixer retains channel priorities and stereo panning. */
final class NativeAudio implements AutoCloseable {
  private volatile boolean running = true;
  private final Thread thread;
  private volatile AudioTrack track;
  private final AudioManager manager;
  private final AudioFocusRequest focusRequest;
  private volatile Runnable focusChanged;
  private volatile boolean foreground, focused;

  NativeAudio(Context context, Runnable focusChanged) {
    this.focusChanged = focusChanged;
    manager = (AudioManager) context.getSystemService(Context.AUDIO_SERVICE);
    AudioAttributes attributes = new AudioAttributes.Builder()
        .setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build();
    focusRequest = new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
        .setAudioAttributes(attributes).setAcceptsDelayedFocusGain(true)
        .setWillPauseWhenDucked(true)
        .setOnAudioFocusChangeListener(this::focus, new Handler(Looper.getMainLooper())).build();
    thread = new Thread(() -> stream(attributes), "StarDroid audio");
    thread.start();
  }

  private void stream(AudioAttributes attributes) {
    android.os.Process.setThreadPriority(android.os.Process.THREAD_PRIORITY_AUDIO);
    final int rate = 48000;
    final short[] buffer = new short[2048];
    int failures = 0;
    while (running) {
      try {
        int min = AudioTrack.getMinBufferSize(
            rate, AudioFormat.CHANNEL_OUT_STEREO, AudioFormat.ENCODING_PCM_16BIT);
        track = new AudioTrack.Builder()
            .setAudioAttributes(attributes)
            .setAudioFormat(new AudioFormat.Builder()
                .setSampleRate(rate).setChannelMask(AudioFormat.CHANNEL_OUT_STEREO)
                .setEncoding(AudioFormat.ENCODING_PCM_16BIT).build())
            .setTransferMode(AudioTrack.MODE_STREAM)
            .setBufferSizeInBytes(Math.max(min, 8192))
            .setPerformanceMode(AudioTrack.PERFORMANCE_MODE_LOW_LATENCY)
            .build();
        outputVolume();
        track.play();
        while (running) {
          NativeBridge.mix(buffer, rate);
          int at = 0;
          while (running && at < buffer.length) {
            int n = track.write(buffer, at, buffer.length - at, AudioTrack.WRITE_BLOCKING);
            if (n < 0) throw new IllegalStateException("Audio output " + n);
            if (n == 0) java.util.concurrent.locks.LockSupport.parkNanos(2000000L);
            at += n;
          }
          if (at == buffer.length) failures = 0;
        }
      } catch (RuntimeException error) {
        if (running && failures == 0) android.util.Log.e("StarDroid", "Audio output unavailable", error);
        failures = Math.min(6, failures + 1);
      } finally {
        AudioTrack old = track;
        track = null;
        if (old != null) {
          try { old.stop(); } catch (IllegalStateException ignored) {}
          old.release();
        }
      }
      // Advance speech and movie clocks during an outage. Retry a dead device
      // after 2..64 silent blocks and recover even after a long disconnect.
      for (int i = 0; running && i < (1 << failures); i++) {
        NativeBridge.mix(buffer, rate);
        java.util.concurrent.locks.LockSupport.parkNanos(
            1000000000L * (buffer.length / 2) / rate);
      }
    }
  }

  boolean canPlay() { return running && foreground && focused; }

  void setFocusListener201(Runnable listener) { focusChanged = listener; }

  void focus(int change) {
    focused = change == AudioManager.AUDIOFOCUS_GAIN && foreground;
    outputVolume();
    focusChanged.run();
  }

  private void outputVolume() {
    AudioTrack t = track;
    if (t != null) try {t.setVolume(canPlay() ? 1 : 0);} catch (IllegalStateException ignored) {}
  }

  void foreground(boolean value) {
    if (foreground == value) return;
    foreground = value;
    if (value && running) {
      focused = manager != null && manager.requestAudioFocus(focusRequest) == AudioManager.AUDIOFOCUS_REQUEST_GRANTED;
    } else {
      focused = false;
      if (manager != null) manager.abandonAudioFocusRequest(focusRequest);
    }
    outputVolume();
    focusChanged.run();
  }

  public void close() {
    running = false;
    foreground(false);
    AudioTrack t = track;
    if (t != null)
      try {
        t.pause();
        t.flush();
      } catch (Exception ignored) {
      }
    try {
      thread.join(1200);
    } catch (InterruptedException e) {
      Thread.currentThread().interrupt();
    }
  }
}
