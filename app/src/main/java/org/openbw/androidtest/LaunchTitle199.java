package org.openbw.androidtest;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.os.SystemClock;
import android.view.MotionEvent;
import android.view.KeyEvent;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.ImageView;

/** The launch frame is available before the data directory or JNI renderer is opened. */
final class LaunchTitle199 extends FrameLayout {
  private Runnable firstFrame;
  private final Runnable continueToMenu;
  private final ImageView importedArtwork;
  private String message;
  private NativeArt.Font caption;
  private final Paint fallback = new Paint(Paint.ANTI_ALIAS_FLAG);
  private boolean artworkPresented, ready, consumed, touchStartedReady;
  private static final int LOADING_PHASE_MS = 750;
  private long loadingStarted;
  private int readyKey = KeyEvent.KEYCODE_UNKNOWN;

  LaunchTitle199(Context context, Runnable continueToMenu) {
    super(context);
    this.continueToMenu = continueToMenu;
    setBackgroundColor(0xff000000);
    setFocusableInTouchMode(true);
    setClickable(true);
    setSoundEffectsEnabled(false);
    setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_YES);
    importedArtwork = new ImageView(context);
    importedArtwork.setScaleType(ImageView.ScaleType.FIT_CENTER);
    importedArtwork.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
    addView(importedArtwork, new LayoutParams(-1, -1));

    fallback.setColor(0xffa4b4f8);
    fallback.setTextSize(16);
    fallback.setTextAlign(Paint.Align.CENTER);
    updateText();
  }

  void setCaption201(NativeArt.Font font) { caption=font; invalidate(); }

  private void updateText() {
    message=PortText.text(ready ? "Tap to continue" : "Loading…");
    setContentDescription(message);
    invalidate();
  }

  @Override protected void dispatchDraw(Canvas canvas) {
    super.dispatchDraw(canvas);
    float scale = Math.min(getWidth()/640f, getHeight()/480f);
    if (artworkPresented && scale > 0) {
      int saved = canvas.save();
      canvas.translate((getWidth()-640*scale)/2, (getHeight()-480*scale)/2);
      canvas.scale(scale, scale);
      // Invalidate only at the edge of each equal on/off interval.
      long phase = (SystemClock.uptimeMillis() - loadingStarted) % (2 * LOADING_PHASE_MS);
      boolean flashing = !ready && isEnabled();
      if (!flashing || phase < LOADING_PHASE_MS) {
        if (caption != null) caption.draw(canvas, message, 80, 440, 480, 1, 2, 0);
        else canvas.drawText(message, 320, 440-fallback.ascent(), fallback);
      }
      if (flashing) postInvalidateDelayed(phase < LOADING_PHASE_MS ? LOADING_PHASE_MS - phase : 2 * LOADING_PHASE_MS - phase);
      canvas.restoreToCount(saved);
    }
    if (firstFrame != null) {
      Runnable start=firstFrame;
      firstFrame=null;
      post(start);
    }
  }

  // The loading frame containing the imported composition must be drawn before preparation starts.
  void presentArtwork200(Bitmap bitmap, Runnable afterDraw) {
    if(bitmap!=null && !bitmap.isRecycled())importedArtwork.setImageBitmap(bitmap);
    loadingStarted=SystemClock.uptimeMillis();
    artworkPresented=true;
    firstFrame=afterDraw;
    invalidate();
  }

  void ready() {
    if(ready || consumed)return;
    ready=true;
    updateText();
    announceForAccessibility(message);
  }

  void releaseArtwork() { importedArtwork.setImageDrawable(null); }

  void foreground202(boolean active) {
    setEnabled(active);
    invalidate();
    if (!active) {
      cancelPendingInputEvents();
      setPressed(false);
      touchStartedReady = false;
      readyKey = KeyEvent.KEYCODE_UNKNOWN;
    }
  }

  @Override public boolean onTouchEvent(MotionEvent event) {
    if(event.getActionMasked()==MotionEvent.ACTION_DOWN)touchStartedReady=isEnabled() && ready && !consumed;
    if(!touchStartedReady)return true;
    super.onTouchEvent(event);
    return true;
  }

  boolean handleKey199(KeyEvent event) {
    int key=event.getKeyCode();
    // Android retains ownership of Back, volume, and other system controls.
    if(event.isSystem() && key!=KeyEvent.KEYCODE_DPAD_CENTER)return false;
    if(key==KeyEvent.KEYCODE_ENTER || key==KeyEvent.KEYCODE_NUMPAD_ENTER ||
        key==KeyEvent.KEYCODE_DPAD_CENTER || key==KeyEvent.KEYCODE_BUTTON_A || key==KeyEvent.KEYCODE_SPACE) {
      if(event.getAction()==KeyEvent.ACTION_DOWN && event.getRepeatCount()==0)
        readyKey=isEnabled() && ready && !consumed ? key : KeyEvent.KEYCODE_UNKNOWN;
      else if(event.getAction()==KeyEvent.ACTION_UP) {
        boolean activate=key==readyKey && !event.isCanceled();
        readyKey=KeyEvent.KEYCODE_UNKNOWN;
        if(activate)performClick();
      }
    }
    return true;
  }

  @Override public boolean performClick() {
    if(!isEnabled() || !ready || consumed)return false;
    consumed=true;
    super.performClick();
    continueToMenu.run();
    return true;
  }
}
