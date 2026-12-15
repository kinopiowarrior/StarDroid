package org.openbw.androidtest;

import android.graphics.Canvas;
import android.os.Parcel;
import android.view.Surface;

/** Own the fallback HWUI connection without attaching it to SurfaceHolder. */
final class LegacyCanvas132 implements AutoCloseable {
  private final Thread owner = Thread.currentThread();
  private Surface surface;

  LegacyCanvas132(Surface display) {
    // Surface's public Parcelable contract creates a local reference to the
    // same queue. Flags=0 retains the holder's reference and ownership. The
    // separate Java Surface keeps our HWUI renderer independently releasable.
    Parcel parcel = Parcel.obtain();
    try {
      display.writeToParcel(parcel, 0);
      parcel.setDataPosition(0);
      surface = Surface.CREATOR.createFromParcel(parcel);
      if (surface == null || !surface.isValid())
        throw new IllegalStateException("CPU display surface is unavailable.");
    } catch (RuntimeException | Error failure) {
      try { close(); }
      catch (RuntimeException | Error cleanup) { failure.addSuppressed(cleanup); }
      throw failure;
    } finally {
      parcel.recycle();
    }
  }

  private void checkThread() {
    if (Thread.currentThread() != owner) throw new IllegalStateException("CPU display used from the wrong thread.");
  }

  Canvas lockCanvas() {
    checkThread();
    if (surface == null) throw new IllegalStateException("CPU display is closed.");
    return surface.lockHardwareCanvas();
  }

  void unlockCanvas(Canvas canvas) {
    checkThread();
    surface.unlockCanvasAndPost(canvas);
  }

  @Override public void close() {
    checkThread();
    Surface previous = surface; surface = null;
    if (previous != null) previous.release();
  }
}
