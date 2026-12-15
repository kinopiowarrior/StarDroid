package org.openbw.androidtest;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Rect;
import android.graphics.Typeface;
import java.io.File;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.WeakHashMap;
import java.util.ArrayList;

/** Outline presentation fonts from the player's installation; never used for map text. */
final class RemasteredFont {
  // The retail web UI uses Eurostile for body text, Eurostile Extended for
  // headings/buttons, and BlizzardGlobal for additional scripts. Its 640px
  // stylesheet also specifies the one-pixel black shadow used below.
  private static final int SCALE = 3;
  private static final long CACHE_BYTES = 2L << 20;
  private static final Map<String, Typeface> FACES = new LinkedHashMap<String, Typeface>(8, .75f, true) {
    protected boolean removeEldestEntry(Map.Entry<String, Typeface> e) { return size() > 8; }
  };
  private static final Map<RemasteredFont, Boolean> OWNERS = new WeakHashMap<>();
  final int height, spacing;
  final String path;
  private final File generation;
  private Paint primary, global, localized;
  private String languagePath="";
  private final LinkedHashMap<Integer, Mask> masks = new LinkedHashMap<Integer, Mask>(64, .75f, true);
  private final LinkedHashMap<Long, Glyph> glyphs = new LinkedHashMap<Long, Glyph>(64, .75f, true);
  private long maskBytes, glyphBytes;

  private static final class Mask {
    int width, advance;
    int[] pixels;
  }

  private static final class Glyph {
    final Bitmap logical, pixels;
    Glyph(Bitmap logical, Bitmap pixels) { this.logical = logical; this.pixels = pixels; }
  }

  static RemasteredFont load(boolean extended, int height, int spacing) {
    if (height < 4 || height > 64 || spacing < 0 || spacing > 16) return null;
    String path = extended ? "font/eurostileext-reg.ttf" : "font/eurostile-reg.ttf";
    File file = RemasteredArt.file(path);
    Typeface face = face(file);
    if (face == null) return null;
    return new RemasteredFont(path, file, face, face(RemasteredArt.file("font/bl.ttf")), height, spacing);
  }

  private static synchronized Typeface face(File file) {
    if (file == null || file.length() < 12 || file.length() > 16L * 1024 * 1024) return null;
    String key = file.getPath() + ':' + file.length() + ':' + file.lastModified();
    Typeface found = FACES.get(key);
    if (found != null) return found;
    try {
      found = Typeface.createFromFile(file);
      FACES.put(key, found);
      return found;
    } catch (RuntimeException invalid) { return null; }
  }

  private RemasteredFont(String path, File source, Typeface face, Typeface fallback, int height, int spacing) {
    this.path = path; this.generation = RemasteredArt.directory(); this.height = height; this.spacing = spacing;
    primary = ink(face);
    global = fallback == null ? null : ink(fallback);
    synchronized (OWNERS) { OWNERS.put(this, Boolean.TRUE); }
  }

  static void clearMemory() {
    ArrayList<RemasteredFont> owners;
    synchronized (OWNERS) { owners = new ArrayList<>(OWNERS.keySet()); }
    synchronized (RemasteredFont.class) { FACES.clear(); }
    for (RemasteredFont owner : owners) if (owner != null) owner.clearCached();
  }

  private synchronized void clearCached() {
    // Submitted glyph bitmaps may still belong to a hardware Canvas frame.
    masks.clear(); glyphs.clear(); maskBytes = glyphBytes = 0;
    primary = global = localized = null;
  }

  boolean enabled() {
    return RemasteredArt.enabled() && generation != null && generation.equals(RemasteredArt.directory());
  }

  synchronized void selectLanguage(String language) {
    String next="ja".equals(language) ? (path.contains("ext") ? "font/udtypos510b_p_h.ttf" : "font/udtypos58b_p_h.ttf")
        : "ko".equals(language) ? "font/kostar.ttf" : "zh-TW".equals(language) ? "font/arudjingxiheiu20_b.ttf" : "";
    if(next.equals(languagePath))return;
    clearCached();languagePath=next;
  }

  private boolean restoreFaces() {
    if (primary != null) return true;
    Typeface face = face(RemasteredArt.file(path));
    if (face == null) return false;
    primary = ink(face);
    Typeface local=languagePath.isEmpty()?null:face(RemasteredArt.file(languagePath));
    localized=local==null?null:ink(local);
    Typeface fallback = face(RemasteredArt.file("font/bl.ttf"));
    global = fallback == null ? null : ink(fallback);
    return true;
  }

  private Paint ink(Typeface face) {
    Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    paint.setTypeface(face);
    paint.setColor(Color.WHITE);
    paint.setTextSize(height * SCALE);
    Rect bounds = new Rect();
    paint.getTextBounds("Hg", 0, 2, bounds);
    int available = Math.max(SCALE, (height - 2) * SCALE);
    if (bounds.height() > available) paint.setTextSize(paint.getTextSize() * available / bounds.height());
    return paint;
  }

  private Mask mask(int code) {
    if (!restoreFaces()) return null;
    Mask cached = masks.get(code);
    if (cached != null) return cached;
    if (!Character.isValidCodePoint(code) || code >= 0xd800 && code <= 0xdfff || code < 32) return null;
    String text = new String(Character.toChars(code));
    Paint paint = localized!=null && localized.hasGlyph(text) ? localized : primary.hasGlyph(text) ? primary : global != null && global.hasGlyph(text) ? global : null;
    // Keep NativeArt's existing localized glyph fallback for unsupported text.
    if (paint == null) return null;
    Rect bounds = new Rect(), reference = new Rect();
    paint.getTextBounds(text, 0, text.length(), bounds);
    primary.getTextBounds("Hg", 0, 2, reference);
    float originalSize = paint.getTextSize();
    int available = Math.max(SCALE, (height - 1) * SCALE);
    if (bounds.height() > available) {
      paint.setTextSize(originalSize * available / bounds.height());
      paint.getTextBounds(text, 0, text.length(), bounds);
    }
    int left = Math.max(0, -bounds.left);
    int body = Math.max((int)Math.ceil(paint.measureText(text)) + left, bounds.right + left);
    Mask result = new Mask();
    result.advance = Math.max(1, (body + SCALE - 1) / SCALE + (code == 32 ? 0 : spacing));
    result.width = Math.min(256, Math.max(result.advance, (body + SCALE - 1) / SCALE + 1));
    Bitmap bitmap = Bitmap.createBitmap(result.width * SCALE, height * SCALE, Bitmap.Config.ARGB_8888);
    int baseline = (height * SCALE - SCALE - reference.height()) / 2 - reference.top;
    int y = Math.max(-bounds.top, Math.min(baseline, available - bounds.bottom));
    new Canvas(bitmap).drawText(text, left, y, paint);
    paint.setTextSize(originalSize);
    result.pixels = new int[result.width * height * SCALE * SCALE];
    bitmap.getPixels(result.pixels, 0, result.width * SCALE, 0, 0, result.width * SCALE, height * SCALE);
    bitmap.recycle();
    masks.put(code, result); maskBytes += result.pixels.length * 4L;
    while ((maskBytes > CACHE_BYTES || masks.size() > 256) && masks.size() > 1) {
      Integer oldest = masks.keySet().iterator().next();
      maskBytes -= masks.remove(oldest).pixels.length * 4L;
    }
    return result;
  }

  /** A negative result requests the original localized font's metrics. */
  synchronized int advance(int code) {
    if (!enabled()) return -1;
    if (code == 9) { int space = advance(32); return space < 0 ? -1 : space * 4; }
    if (code < 32) return 0;
    Mask mask = mask(code);
    return mask == null ? -1 : mask.advance;
  }

  /** Returns logical pixels with a registered high-resolution image. */
  synchronized Bitmap glyph(int code, int[] shades) {
    if (!enabled() || shades == null || shades.length == 0) return null;
    Mask mask = mask(code);
    if (mask == null) return null;
    int color = shades[0];
    long key = (long)color << 32 | code & 0xffffffffL;
    Glyph cached = glyphs.get(key);
    if (cached == null) {
      int width = mask.width * SCALE, high = height * SCALE;
      int[] pixels = new int[mask.pixels.length];
      for (int y = 0; y < high - SCALE; y++) for (int x = 0; x < width - SCALE; x++) {
        int alpha = mask.pixels[y * width + x] >>> 24;
        if (alpha != 0) pixels[(y + SCALE) * width + x + SCALE] = alpha << 24;
      }
      for (int i = 0; i < pixels.length; i++) {
        int alpha = mask.pixels[i] >>> 24;
        if (alpha == 0) continue;
        int shadow = pixels[i] >>> 24;
        int outAlpha = alpha + shadow * (255 - alpha) / 255;
        // Compose the antialiased face over its black drop shadow.
        int red = Color.red(color) * alpha / outAlpha;
        int green = Color.green(color) * alpha / outAlpha;
        int blue = Color.blue(color) * alpha / outAlpha;
        pixels[i] = outAlpha << 24 | red << 16 | green << 8 | blue;
      }
      Bitmap highResolution = Bitmap.createBitmap(pixels, width, high, Bitmap.Config.ARGB_8888);
      Bitmap logical = Bitmap.createBitmap(mask.width, height, Bitmap.Config.ARGB_8888);
      cached = new Glyph(logical, highResolution);
      glyphs.put(key, cached); glyphBytes += pixels.length * 4L;
      while ((glyphBytes > CACHE_BYTES || glyphs.size() > 256) && glyphs.size() > 1) {
        Long oldest = glyphs.keySet().iterator().next();
        Glyph removed = glyphs.remove(oldest);
        glyphBytes -= removed.pixels.getWidth() * removed.pixels.getHeight() * 4L;
      }
    }
    // configure() clears the registry when switching classic/HD or generations.
    RemasteredArt.register(cached.logical, cached.pixels);
    return cached.logical;
  }
}
