package org.openbw.androidtest;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.PorterDuff;
import android.graphics.PorterDuffXfermode;
import android.graphics.RectF;
import java.io.File;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.WeakHashMap;
import java.util.ArrayList;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.ThreadFactory;

/** Optional WebM presentation. Decoding never blocks the game's drawing thread. */
final class Hd2Movie implements AutoCloseable {
  private static volatile long frameLimit = 32L << 20, compressedLimit = 64L << 20;
  private static final int MAX_PIXELS = 1024 * 1024, MAX_DECODERS = 8;
  private static final Object BUFFER_LOCK = new Object(), SESSION_LOCK = new Object();
  // Volatile accounting permits diagnostics without taking the decoder lock,
  // which can be held while a worker opens/closes a codec. Each value is sampled
  // independently; an in-flight generation may still be draining after a trim.
  private static volatile long bufferBytes, compressedBytes;
  // CASC also supplies the original, low-resolution movies as WebM. These
  // small independent budgets remain available when every HD limit is zero.
  private static final long CLASSIC_FRAME_LIMIT140 = 8L << 20, CLASSIC_COMPRESSED_LIMIT140 = 16L << 20;
  private static volatile long classicBufferBytes140, classicCompressedBytes140;
  static long[] classicMemoryStats140() {
    return new long[]{classicBufferBytes140, CLASSIC_FRAME_LIMIT140,
        classicCompressedBytes140, CLASSIC_COMPRESSED_LIMIT140};
  }
  static long[] memoryStats136() {
    return new long[]{bufferBytes, frameLimit, compressedBytes, compressedLimit};
  }
  private static final Map<Hd2Movie, Boolean> OWNERS = new WeakHashMap<>();
  private static final LinkedHashMap<Hd2Movie, Decoder> SESSIONS =
      new LinkedHashMap<>(16, .75f, true);
  private static final ExecutorService WORKERS = Executors.newFixedThreadPool(2, new ThreadFactory() {
    public Thread newThread(Runnable task) {
      Thread thread = new Thread(task, "StarDroid WebM");
      thread.setDaemon(true);
      return thread;
    }
  });

  private static native long nativeOpen(String path);
  private static native int[] nativeInfo(long handle);
  private static native void nativeFrame(long handle, long timeMs, Bitmap bitmap);
  private static native void nativeClose(long handle);

  private static final class Decoder {
    final long handle, duration, bytes, generation;
    final int width, height, interval;
    final int[] info;
    boolean busy;
    Decoder(File file, long generation) {
      this.generation = generation;
      bytes = file.length();
      handle = nativeOpen(file.getAbsolutePath());
      boolean opened = false;
      try {
        info = nativeInfo(handle);
        if (info == null || info.length < 4) throw new IllegalArgumentException("Invalid WebM metadata");
        width = info[0]; height = info[1]; duration = info[2]; interval = info[3];
        if (width < 1 || height < 1 || width > 4096 || height > 4096
            || (long)width * height > 4L * 1024 * 1024 || duration <= 0 || duration > 601000 || interval < 1)
          throw new IllegalArgumentException("Unsupported WebM dimensions or duration");
        opened = true;
      } finally {
        if (!opened) release();
      }
    }
    void release() { nativeClose(handle); }
  }

  /** Scratch belongs to the worker; display is only written by the drawing thread. */
  private static final class Buffers {
    final Bitmap scratch, display;
    final Canvas copy;
    final Paint source = new Paint();
    final long bytes;
    Buffers(int width, int height) {
      bytes = (long)width * height * 8;
      scratch = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
      display = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
      copy = new Canvas(display);
      source.setXfermode(new PorterDuffXfermode(PorterDuff.Mode.SRC));
    }
    void publish() { copy.drawBitmap(scratch, 0, 0, source); }
  }

  private final File file;
  private final boolean classic140, cinematic144;
  private final int maxWidth, maxHeight;
  private volatile boolean closed, failed, held;
  private volatile long resourceGeneration;
  private volatile long duration = -1;
  private volatile int interval = 67;
  private volatile int[] packetTimes198;
  private volatile int sourceWidth, sourceHeight;
  private long requestedTime, decodedTime, displayedTime = -1;
  private boolean requestedLoop, decoding, pending, firstRequestSeen;
  private Buffers buffers;

  Hd2Movie(File file, int maxWidth, int maxHeight) {
    this(file, maxWidth, maxHeight, false);
  }

  Hd2Movie(File file, int maxWidth, int maxHeight, boolean classic) {
    this(file, maxWidth, maxHeight, classic, false);
  }

  Hd2Movie(File file, int maxWidth, int maxHeight, boolean classic, boolean cinematic) {
    this.classic140 = classic;
    this.cinematic144 = cinematic;
    if (file == null || !file.isFile() || file.length() <= 0 || file.length() > (64L << 20))
      throw new IllegalArgumentException("Missing or oversized WebM");
    if (classic && cinematic && file.length() > (32L << 20))
      throw new IllegalArgumentException("Oversized original cinematic");
    this.file = file;
    this.maxWidth = Math.max(1, Math.min(2048, maxWidth));
    this.maxHeight = Math.max(1, Math.min(2048, maxHeight));
    synchronized (OWNERS) { OWNERS.put(this, Boolean.TRUE); }
    // Invisible hover layers and immediately replaced geometry never open a codec.
    // The first draw schedules work, without waiting for disk or the decoder.
  }

  private long frameBudget140() { return classic140 ? CLASSIC_FRAME_LIMIT140 : frameLimit; }
  // A full-screen SD film can be 26 MiB. Only that one on-demand decoder may
  // use 32 MiB; Classic menu/portrait admission remains capped at 16 MiB.
  private long compressedBudget140() { return classic140 ? (cinematic144 ? 32L << 20 : CLASSIC_COMPRESSED_LIMIT140) : compressedLimit; }
  private long compressedUsed140() { return classic140 ? classicCompressedBytes140 : compressedBytes; }
  private void compressedChange140(long value) {
    if (classic140) classicCompressedBytes140 += value; else compressedBytes += value;
  }
  private void buffersChange140(long value) {
    if (classic140) classicBufferBytes140 += value; else bufferBytes += value;
  }

  static void closeClassicResources140() {
    ArrayList<Hd2Movie> owners;
    synchronized (OWNERS) { owners = new ArrayList<>(OWNERS.keySet()); }
    for (Hd2Movie owner : owners) if (owner != null && owner.classic140) owner.close();
  }

  /** Limits allocate on demand; Classic admits no HD decoding or display buffers. */
  static void setMemoryLimits(long frames, long compressed) {
    long previous = frameLimit;
    synchronized (BUFFER_LOCK) { frameLimit = Math.max(0, frames); }
    compressedLimit = Math.max(0, compressed);
    if (frameLimit == 0 || frameLimit < previous) discardResources();
  }

  /** Drop all HD owners, including held portraits no longer in the codec LRU. */
  static void discardResources() {
    ArrayList<Hd2Movie> owners;
    synchronized (OWNERS) { owners = new ArrayList<>(OWNERS.keySet()); }
    for (Hd2Movie owner : owners) if (owner != null) owner.discardFrames();
  }

  private void discardFrames() {
    synchronized (this) {
      resourceGeneration++;
      pending = false;
      displayedTime = -1;
      if (!decoding) releaseBuffers();
    }
    // A busy decoder/scratch pair remains owned until its worker exits. It can
    // never publish the old generation or race nativeClose after this reset.
    queueRelease();
  }

  long durationMs() { return duration; }
  int displayWidth() { return sourceWidth; }
  int displayHeight() { return sourceHeight; }
  boolean failed() { return failed; }

  synchronized boolean hasFrame() { return !closed && frameBudget140() > 0 && (pending || displayedTime >= 0); }

  /** Consume a hidden variant's completed frame before requesting its new phase. */
  boolean prepareHandoffFrame(double time, boolean loop) {
    displayFrame();
    boolean ready = hasFrameNear(time, loop);
    request(frameTime(time, loop), loop);
    return ready;
  }

  /** A restarted hover must first present frame zero, never its parked old frame. */
  boolean prepareStartFrame153(boolean loop) {
    displayFrame();
    boolean ready;
    synchronized (this) {
      ready = !closed && !decoding && frameBudget140() > 0 && displayedTime == 0;
    }
    request(0, loop);
    return ready;
  }

  /** A menu variant may replace its companion only near the shared playhead. */
  private synchronized boolean hasFrameNear(double time, boolean loop) {
    if (closed || frameBudget140() == 0) return false;
    long stamp = pending ? decodedTime : displayedTime;
    if (stamp < 0) return false;
    long target = frameTime(time, loop), distance = Math.abs(target - stamp);
    if (loop && duration > 0) distance = Math.min(distance, duration - distance);
    return distance <= Math.max(100L, interval * 2L);
  }

  /** Retain the last HD picture through a portrait variant switch, without a codec. */
  void hold() {
    held = true;
    queueRelease();
  }

  private long frameTime(double time, boolean loop) {
    long value = Double.isNaN(time) || time < 0 ? 0 : (long)Math.min(time, Integer.MAX_VALUE);
    long length = duration;
    if (length <= 0) return value;
    value = loop ? value % length : Math.min(value, length - 1);
    int[] times=packetTimes198;
    if(times!=null) {
      int i=java.util.Arrays.binarySearch(times,4,times.length,(int)value);
      if(i<0)i=-i-2;
      return i<4 ? 0 : times[i];
    }
    return value / interval * interval;
  }

  /** Queue one picture without drawing it; ordinary cache and lifecycle guards apply. */
  void prepareFrame(double time, boolean loop) {
    request(frameTime(time, loop), loop);
  }

  /** False means that the caller should draw its already loaded classic movie. */
  boolean draw(Canvas canvas, float x, float y, float width, float height,
      double time, boolean loop, Paint paint) {
    long target = frameTime(time, loop);
    Bitmap display = displayFrame();
    request(target, loop);
    return drawFrame(canvas, display, x, y, width, height, paint);
  }

  boolean drawLastFrame(Canvas canvas, float x, float y, float width, float height, Paint paint) {
    return drawFrame(canvas, displayFrame(), x, y, width, height, paint);
  }

  /** Last presented picture stays immutable once the owner closes. The story
   * holds at most one such display bitmap while its next WebM starts. */
  synchronized Bitmap lastPresentedPicture() {
    return buffers != null && displayedTime >= 0 ? buffers.display : null;
  }

  private Bitmap displayFrame() {
    synchronized (this) {
      if (closed || frameBudget140() == 0) return null;
      if (pending) {
        // No codec is running against this completed scratch frame. Copying into
        // the persistent display bitmap also updates Android's bitmap generation.
        buffers.publish();
        displayedTime = decodedTime;
        pending = false;
      }
      return displayedTime < 0 ? null : buffers.display;
    }
  }

  private static boolean drawFrame(Canvas canvas, Bitmap display, float x, float y,
      float width, float height, Paint paint) {
    if (display == null) return false;
    canvas.drawBitmap(display, null, new RectF(x, y, x + width, y + height), NativeArt.bitmapPaint(paint));
    return true;
  }

  private void request(long time, boolean loop) {
    long generation;
    LaunchTiming205 trace;
    synchronized (this) {
      if (closed || failed || held || frameBudget140() == 0 || compressedBudget140() == 0) return;
      requestedTime = time;
      requestedLoop = loop;
      if (decoding || pending || displayedTime == time) return;
      decoding = true;
      generation = resourceGeneration;
      // Only the first submission can belong to this clip's launch. Store no Activity/timer on the clip.
      trace = firstRequestSeen ? null : LaunchTiming205.current();
      firstRequestSeen = true;
    }
    String category = classic140 ? "Classic menu WebM workers" : "HD menu WebM workers";
    try {
      if (trace == null) {
        WORKERS.execute(() -> decodeLatest(generation, null));
      } else {
        LaunchTiming205.count(category, "First-frame requests", 1);
        LaunchTiming205.count(category, "First frames ready before Tap to continue", 0);
        LaunchTiming205.count(category, "Attempts finished before Tap to continue", 0);
        LaunchTiming205.note(category, "Background work never blocks readiness; only stages completed by Tap to continue are timed");
        long queuedAt = trace.now();
        WORKERS.execute(() -> {
          try (LaunchTiming205.Binding ignored = trace.bind()) {
            trace.since(category, "Worker queue wait", queuedAt);
            decodeLatest(generation, category);
          }
        });
      }
    } catch (RuntimeException | OutOfMemoryError error) {
      if (trace != null) LaunchTiming205.count(category, "Worker submissions rejected", 1);
      synchronized (this) {
        decoding = false;
        failed = true;
        if (displayedTime < 0) releaseBuffers();
      }
      queueRelease();
    }
  }

  private void queueRelease() {
    try { WORKERS.execute(() -> releaseDecoder(null)); }
    catch (RuntimeException | OutOfMemoryError unavailable) {
      // A later worker also sweeps retired sessions; never throw from close/draw.
    }
  }

  // Called only by workers while holding SESSION_LOCK, including after a failed
  // cleanup submission. Retired pictures keep their buffers, but not their codec.
  private static void sweepSessions() {
    Iterator<Map.Entry<Hd2Movie, Decoder>> entries = SESSIONS.entrySet().iterator();
    while (entries.hasNext()) {
      Map.Entry<Hd2Movie, Decoder> entry = entries.next();
      Hd2Movie owner = entry.getKey(); Decoder decoder = entry.getValue();
      if ((owner.closed || owner.failed || owner.held || decoder.generation != owner.resourceGeneration
          || owner.compressedBudget140() == 0) && !decoder.busy) {
        entries.remove(); owner.compressedChange140(-decoder.bytes); decoder.release();
      }
    }
  }

  /** One owner retains its predictive decode history regardless of worker thread. */
  private Decoder acquireDecoder(long generation) {
    synchronized (SESSION_LOCK) {
      sweepSessions();
      if (closed || failed || held || generation != resourceGeneration
          || frameBudget140() == 0 || compressedBudget140() == 0) return null;
      Decoder decoder = SESSIONS.get(this);
      if (decoder == null) {
        long bytes = file.length();
        Iterator<Map.Entry<Hd2Movie, Decoder>> old = SESSIONS.entrySet().iterator();
        while ((SESSIONS.size() >= MAX_DECODERS || compressedUsed140() + bytes > compressedBudget140()) && old.hasNext()) {
          Map.Entry<Hd2Movie, Decoder> entry = old.next();
          Hd2Movie owner = entry.getKey(); Decoder candidate = entry.getValue();
          if (candidate.busy || (SESSIONS.size() < MAX_DECODERS && owner.classic140 != classic140)) continue;
          old.remove(); owner.compressedChange140(-candidate.bytes); candidate.release();
        }
        if (SESSIONS.size() >= MAX_DECODERS || compressedUsed140() + bytes > compressedBudget140())
          return null; // Another in-flight large clip owns the budget; try a later draw.
        decoder = new Decoder(file, generation);
        boolean admitted = false;
        try {
          SESSIONS.put(this, decoder);
          compressedChange140(decoder.bytes);
          admitted = true;
        } finally {
          if (!admitted) {
            // HashMap may link a node before a failed resize allocation.
            SESSIONS.remove(this);
            decoder.release();
          }
        }
      }
      decoder.busy = true;
      return decoder;
    }
  }

  private void releaseDecoder(Decoder decoder) {
    synchronized (SESSION_LOCK) {
      if (decoder != null) decoder.busy = false;
      sweepSessions();
    }
  }

  private Buffers allocateBuffers(Decoder decoder) {
    double scale = Math.min(1, Math.min(maxWidth / (double)decoder.width, maxHeight / (double)decoder.height));
    scale = Math.min(scale, Math.sqrt(MAX_PIXELS / ((double)decoder.width * decoder.height)));
    int width = Math.max(1, (int)Math.floor(decoder.width * scale));
    int height = Math.max(1, (int)Math.floor(decoder.height * scale));
    long bytes = (long)width * height * 8;
    synchronized (BUFFER_LOCK) {
      if ((classic140 ? classicBufferBytes140 : bufferBytes) + bytes > frameBudget140()) return null;
      buffersChange140(bytes);
    }
    try { return new Buffers(width, height); }
    catch (RuntimeException | OutOfMemoryError error) {
      synchronized (BUFFER_LOCK) { buffersChange140(-bytes); }
      throw error;
    }
  }

  private void releaseBuffers() {
    if (buffers == null) return;
    synchronized (BUFFER_LOCK) { buffersChange140(-buffers.bytes); }
    // Do not recycle: a submitted hardware Canvas may still retain display.
    buffers = null; pending = false; displayedTime = -1;
  }

  private void decodeLatest(long generation, String startupCategory) {
    Decoder decoder = null;
    try {
      if (closed || failed || generation != resourceGeneration) return;
      try (LaunchTiming205.Span ignored = startupCategory == null ? null
          : LaunchTiming205.span(startupCategory, "Acquire and open decoder")) {
        decoder = acquireDecoder(generation);
      }
      if (decoder == null) return;
      sourceWidth = decoder.width; sourceHeight = decoder.height;
      interval = decoder.interval; packetTimes198 = decoder.info.length>4 ? decoder.info : null; duration = decoder.duration;
      long wanted;
      synchronized (this) {
        if (closed || generation != resourceGeneration) return;
        wanted = frameTime(requestedTime, requestedLoop);
      }
      if (buffers == null) {
        Buffers created;
        try (LaunchTiming205.Span ignored = startupCategory == null ? null
            : LaunchTiming205.span(startupCategory, "Allocate first-frame bitmaps")) {
          created = allocateBuffers(decoder);
        }
        if (created == null) return; // Preserve existing visible frames under budget pressure.
        synchronized (this) {
          buffers = created;
          if (closed || generation != resourceGeneration) return;
        }
      }
      try (LaunchTiming205.Span ignored = startupCategory == null ? null
          : LaunchTiming205.span(startupCategory, "Decode first requested frame")) {
        nativeFrame(decoder.handle, wanted, buffers.scratch);
      }
      synchronized (this) {
        if (!closed && generation == resourceGeneration) {
          decodedTime = wanted;
          pending = true;
          if (startupCategory != null) LaunchTiming205.count(startupCategory, "First frames ready before Tap to continue", 1);
        }
      }
    } catch (RuntimeException | OutOfMemoryError error) {
      if (generation == resourceGeneration) failed = true;
      // One failure falls back for this movie; it never interrupts the mission.
      android.util.Log.w("StarDroid", "Remastered movie unavailable", error);
    } finally {
      try { releaseDecoder(decoder); }
      finally {
        synchronized (this) {
          decoding = false;
          if (closed || generation != resourceGeneration || (failed && displayedTime < 0)) releaseBuffers();
        }
        if (startupCategory != null) LaunchTiming205.count(startupCategory, "Attempts finished before Tap to continue", 1);
      }
    }
  }

  public void close() {
    synchronized (this) {
      if (closed) return;
      closed = true;
      if (!decoding) releaseBuffers();
    }
    synchronized (OWNERS) { OWNERS.remove(this); }
    // Idle sessions also close on a worker. Closing a screen never waits on I/O.
    queueRelease();
  }
}
