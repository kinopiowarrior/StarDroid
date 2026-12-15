package org.openbw.androidtest;

import android.media.AudioAttributes;
import android.media.MediaPlayer;
import android.os.Handler;
import android.os.Looper;
import java.io.File;

/** Localized CASC film soundtrack. Android streams the file; its clock drives video. */
final class CinematicAudio144 implements AutoCloseable {
  private final Handler handler = new Handler(Looper.getMainLooper());
  private final File file;
  // MediaPlayer is created, queried and released only on its Handler thread.
  private MediaPlayer player;
  private boolean prepared, playing, waitingForPicture;
  private volatile boolean closed, completed;
  private volatile int position;
  private volatile String failure;
  private volatile boolean paused = true, videoReady;
  private volatile float gain;
  private final Runnable prepareTimeout = () -> {
    if (!closed && !prepared && player != null)
      fail(new IllegalStateException("Timed out preparing cinematic audio"));
  };
  private final Runnable pictureTimeout = () -> {
    waitingForPicture = false;
    if (!closed && prepared && !paused && !videoReady)
      fail(new IllegalStateException("Timed out decoding cinematic picture"));
  };
  private final Runnable poll = new Runnable() {
    public void run() {
      if (closed || !prepared || completed || player == null) return;
      try {
        position = Math.max(position, player.getCurrentPosition());
        if (playing) handler.postDelayed(this, 16);
      } catch (RuntimeException error) { fail(error); }
    }
  };

  CinematicAudio144(File source) {
    file = source;
    handler.post(this::open);
  }

  private void open() {
    if (closed) return;
    try {
      player = new MediaPlayer();
      player.setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME)
          .setContentType(AudioAttributes.CONTENT_TYPE_MOVIE).build());
      player.setLooping(false);
      player.setVolume(0, 0);
      player.setOnPreparedListener(p -> {
        if (closed || p != player) return;
        handler.removeCallbacks(prepareTimeout);
        prepared = true;
        apply();
      });
      player.setOnCompletionListener(p -> {
        if (closed || p != player) return;
        completed = true; playing = false;
        handler.removeCallbacks(poll);
      });
      player.setOnErrorListener((p, what, extra) -> {
        if (!closed && p == player)
          fail(new IllegalStateException("Cinematic audio " + what + "/" + extra));
        return true;
      });
      player.setDataSource(file.getAbsolutePath());
      player.prepareAsync();
      handler.postDelayed(prepareTimeout, 30000);
    } catch (Exception error) { fail(error); }
  }

  void sync(boolean pause, float volume, boolean pictureReady) {
    float value = Float.isFinite(volume) ? Math.max(0, Math.min(1, volume)) : 0;
    if (closed || (paused == pause && gain == value && videoReady == pictureReady)) return;
    paused = pause; gain = value; videoReady = pictureReady;
    handler.post(this::apply);
  }

  private void apply() {
    if (closed || !prepared || completed || player == null) return;
    try {
      if (paused || videoReady) {
        handler.removeCallbacks(pictureTimeout); waitingForPicture = false;
      } else if (!waitingForPicture) {
        waitingForPicture = true; handler.postDelayed(pictureTimeout, 30000);
      }
      player.setVolume(gain, gain);
      boolean shouldPlay = !paused && videoReady;
      if (playing == shouldPlay) return;
      if (shouldPlay) {
        player.start(); playing = true;
        handler.removeCallbacks(poll); poll.run();
      } else {
        player.pause(); playing = false;
        position = Math.max(position, player.getCurrentPosition());
        handler.removeCallbacks(poll);
      }
    } catch (RuntimeException error) { fail(error); }
  }

  int positionMs() {
    if (failure != null) throw new IllegalStateException(failure);
    return position;
  }
  boolean completed() { return completed; }

  private void fail(Exception error) {
    failure = "Could not play imported cinematic: " + error.getMessage();
    release();
  }

  private void release() {
    handler.removeCallbacks(poll);
    handler.removeCallbacks(prepareTimeout);
    handler.removeCallbacks(pictureTimeout); waitingForPicture = false;
    MediaPlayer old = player; player = null; prepared = playing = false;
    if (old != null) try { old.release(); } catch (RuntimeException ignored) { }
  }

  public void close() {
    if (closed) return;
    closed = true;
    handler.removeCallbacksAndMessages(null);
    handler.post(this::release);
  }
}
