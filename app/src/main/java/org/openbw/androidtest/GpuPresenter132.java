package org.openbw.androidtest;

import android.graphics.Canvas;
import android.graphics.SurfaceTexture;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.SystemClock;
import android.view.Surface;

/** One EGL display producer with a separate hardware-Canvas UI producer. */
final class GpuPresenter132 implements AutoCloseable {
  private final Thread owner = Thread.currentThread();
  private final Object frames = new Object();
  private final float[] transform = new float[16];
  private long handle;
  private SurfaceTexture texture;
  private Surface canvasSurface;
  private HandlerThread callbacks;
  private long availableFrames;
  private boolean closing;
  private int width, height;

  GpuPresenter132(Surface display, int width, int height) {
    try {
      handle = nativeOpen(display);
      if (handle == 0) throw new IllegalStateException("GPU display is unavailable.");
      texture = new SurfaceTexture(nativeTexture(handle));
      callbacks = new HandlerThread("StarDroid GPU UI frames");
      callbacks.start();
      texture.setOnFrameAvailableListener(ignored -> {
        synchronized (frames) { availableFrames++; frames.notifyAll(); }
      }, new Handler(callbacks.getLooper()));
      resize(width, height);
      canvasSurface = new Surface(texture);
    } catch (RuntimeException | Error failure) {
      try { close(); }
      catch (RuntimeException | Error cleanup) { failure.addSuppressed(cleanup); }
      throw failure;
    }
  }

  private void checkThread() {
    if (Thread.currentThread() != owner) throw new IllegalStateException("GPU display used from the wrong thread.");
  }

  private void resize(int width, int height) {
    if (width <= 0 || height <= 0) throw new IllegalArgumentException("GPU display size is invalid.");
    if (this.width == width && this.height == height) return;
    texture.setDefaultBufferSize(width, height);
    this.width = width;
    this.height = height;
  }

  Canvas lockCanvas(int width, int height) {
    checkThread();
    if (closing || canvasSurface == null) throw new IllegalStateException("GPU display is closed.");
    makeCurrent();
    resize(width, height);
    return canvasSurface.lockHardwareCanvas();
  }

  void unlockCanvas(Canvas canvas) {
    checkThread();
    long submittedAfter;
    synchronized (frames) { submittedAfter = availableFrames; }
    canvasSurface.unlockCanvasAndPost(canvas);
    // HWUI records on this worker and draws on RenderThread. Its completion
    // callback runs on a dedicated HandlerThread, never the blocked UI thread.
    // Only one UI frame is outstanding, so no stale frame may be composited.
    final long deadline = SystemClock.uptimeMillis() + 1000;
    synchronized (frames) {
      while (availableFrames == submittedAfter && !closing) {
        long remaining = deadline - SystemClock.uptimeMillis();
        if (remaining <= 0) throw new IllegalStateException("GPU interface frame timed out.");
        try { frames.wait(remaining); }
        catch (InterruptedException interrupted) {
          Thread.currentThread().interrupt();
          throw new IllegalStateException("GPU interface frame was interrupted.", interrupted);
        }
      }
    }
    makeCurrent();
    texture.updateTexImage();
    texture.getTransformMatrix(transform);
  }

  void present(boolean drawWorld, int logicalWidth, int worldBottom, boolean smooth, boolean grayscale) {
    checkThread();
    nativePresent(handle, transform, drawWorld, logicalWidth, worldBottom, smooth, grayscale);
  }

  void makeCurrent() {
    checkThread();
    nativeMakeCurrent(handle);
  }

  /** Free world textures when CPU mode is selected; keep the UI presenter. */
  void releaseWorld() {
    checkThread();
    nativeReleaseWorld(handle);
  }

  /** Free HD resources on this context without closing the UI presenter. */
  void trimHdResources() {
    checkThread();
    nativeTrimHdResources(handle);
  }

  /** Advance simulation once and render its world on the current GL context. */
  static boolean frame(int steps, double milliseconds) {
    return nativeFrameGpu(steps, milliseconds);
  }

  static String takeRendererError() { return nativeRendererError(); }

  @Override public void close() {
    checkThread();
    synchronized (frames) { closing = true; frames.notifyAll(); }
    // Disconnect HWUI before abandoning its consumer, and release the texture
    // while its owning EGL context is still alive on this worker.
    Surface oldSurface = canvasSurface; canvasSurface = null;
    SurfaceTexture oldTexture = texture; texture = null;
    HandlerThread oldCallbacks = callbacks; callbacks = null;
    long oldHandle = handle; handle = 0;
    try {
      if (oldSurface != null) oldSurface.release();
    } finally {
      try {
        if (oldTexture != null) {
          try { oldTexture.setOnFrameAvailableListener(null); }
          finally { oldTexture.release(); }
        }
      } finally {
        try { if (oldCallbacks != null) oldCallbacks.quitSafely(); }
        finally { if (oldHandle != 0) nativeClose(oldHandle); }
      }
    }
  }

  private static native long nativeOpen(Surface display);
  private static native int nativeTexture(long handle);
  private static native void nativeMakeCurrent(long handle);
  private static native void nativeReleaseWorld(long handle);
  private static native void nativeTrimHdResources(long handle);
  private static native void nativePresent(long handle, float[] transform, boolean world,
      int logicalWidth, int worldBottom, boolean smooth, boolean grayscale);
  private static native void nativeClose(long handle);
  private static native boolean nativeFrameGpu(int steps, double milliseconds);
  private static native String nativeRendererError();
}
