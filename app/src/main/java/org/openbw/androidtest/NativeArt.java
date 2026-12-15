package org.openbw.androidtest;

import android.graphics.*;
import java.nio.charset.Charset;
import java.io.File;
import java.util.*;
import java.text.BreakIterator;
import java.text.Normalizer;

/** Original PCX, GRP, FONT, BIN and Smacker presentation, drawn by Android Canvas. */
final class NativeArt {
  static final Charset CP = Charset.forName("windows-1252");

  static int u16(byte[] b, int p) {
    return (b[p] & 255) | (b[p + 1] & 255) << 8;
  }

  static int u32(byte[] b, int p) {
    return u16(b, p) | u16(b, p + 2) << 16;
  }

  static String str(byte[] b, int p) { return str(b, p, GameLanguage.charset()); }

  static String str(byte[] b, int p, Charset charset) {
    if (p < 1 || p >= b.length) return "";
    int e = p;
    while (e < b.length && b[e] != 0) e++;
    return NativeScenarioText.decode(b, p, e - p, charset);
  }

  static String clean(String s) {
    return s.replaceAll("[\\x00-\\x09\\x0b-\\x1f]", "");
  }

  static String normal(String s) {
    return s.replace('\\', '/').toLowerCase(Locale.ROOT);
  }

  static String[] tbl(byte[] b) {
    if (b == null || b.length < 2) return new String[0];
    int count = u16(b, 0);
    if (2 + 2 * count > b.length) throw new IllegalArgumentException("Invalid string table");
    String[] out = new String[count];
    Charset charset = GameLanguage.tableCharset116(b, GameLanguage.charset());
    for (int i = 0; i < count; i++) out[i] = str(b, u16(b, 2 + i * 2), charset);
    return out;
  }

  static final Paint PIXELS = new Paint();
  private static final Paint MAP_PREVIEW136 = new Paint();

  // Menu thumbnails are scaled terrain samples, not world pixels. Keep them
  // smooth in HD even when the player's Classic pixel filter is disabled.
  static Paint mapPreviewPaint136() {
    return RemasteredArt.enabled() ? MAP_PREVIEW136 : PIXELS;
  }
  static { setSmoothGraphics(true); MAP_PREVIEW136.setFilterBitmap(true); }

  // One sampling policy for the battlefield and every bitmap in the interface.
  // NativeSurface changes it on the renderer thread before loading/drawing art.
  static void setSmoothGraphics(boolean enabled) {
    PIXELS.setFilterBitmap(enabled);
    PIXELS.setDither(false);
  }

  // Animated menu layers and portrait masks have their own alpha/color/blend
  // effects. Copy only sampling flags, preserving those presentation effects.
  static Paint bitmapPaint(Paint paint) {
    paint.setFilterBitmap(PIXELS.isFilterBitmap());
    paint.setDither(false);
    return paint;
  }

  static final class PCX {
    Bitmap image;
    byte[] pixels;
    int[] palette = new int[256];
    int width, height, stride;

    // Both retail epilogues use a plain black 640x480 screen. The script
    // ships in the core MPQs even if the CD-only copy of Blank.pcx is absent.
    static PCX blackStoryBackdrop(int[] palette) {
      PCX blank = new PCX();
      blank.palette = palette;
      blank.width = blank.stride = 640;
      blank.height = 480;
      blank.image = Bitmap.createBitmap(blank.width, blank.height, Bitmap.Config.ARGB_8888);
      blank.image.eraseColor(Color.BLACK);
      return blank;
    }

    private PCX() {}

    static int[] readPalette(byte[] data) {
      return new PCX(data, false).palette;
    }

    // Validate the encoded rows in both paths so a broken patch entry still falls
    // back to the same lower-priority archive as the full menu background.
    private PCX(byte[] b, boolean keepPixels) {
      if (b == null || b.length < 897 || b[0] != 10 || (b[2] != 0 && b[2] != 1) || b[3] != 8 || b[65] != 1)
        throw new IllegalArgumentException("Missing or invalid PCX");
      width = u16(b, 8) - u16(b, 4) + 1;
      height = u16(b, 10) - u16(b, 6) + 1;
      stride = u16(b, 66);
      if (width < 1
          || height < 1
          || width > 2048
          || height > 2048
          || stride < width
          || stride > 4096) throw new IllegalArgumentException("Invalid PCX dimensions");
      int pixelCount = stride * height;
      if (keepPixels) pixels = new byte[pixelCount];
      for (int i = 0; i < 256; i++) {
        int p = b.length - 768 + i * 3;
        palette[i] = Color.rgb(b[p] & 255, b[p + 1] & 255, b[p + 2] & 255);
      }
      int p = 128, o = 0;
      if (b[2] == 0) {
        if (pixelCount > b.length - 897) throw new IllegalArgumentException("Truncated uncompressed PCX");
        if (keepPixels) System.arraycopy(b, p, pixels, 0, pixelCount);
        return;
      }
      while (o < pixelCount) {
        if (p >= b.length - 769) throw new IllegalArgumentException("Truncated PCX");
        int v = b[p++] & 255, n = (v & 192) == 192 ? v & 63 : 1;
        if ((v & 192) == 192) {
          if (p >= b.length - 769) throw new IllegalArgumentException("Truncated PCX run");
          v = b[p++] & 255;
        }
        if (n == 0 || o + n > pixelCount) throw new IllegalArgumentException("Invalid PCX run");
        if (keepPixels) Arrays.fill(pixels, o, o + n, (byte) v);
        o += n;
      }
    }

    PCX(byte[] b, boolean transparent, int glass) {
      this(b, true);
      int[] out = new int[width * height];
      for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++) {
          int i = pixels[y * stride + x] & 255;
          out[y * width + x] =
              transparent && i == 0
                  ? 0
                  : i == glass ? (palette[i] & 0xffffff) | 0x99000000 : palette[i];
        }
      image = Bitmap.createBitmap(out, width, height, Bitmap.Config.ARGB_8888);
    }
  }

  static Bitmap grp(byte[] b, int id, int[] palette, boolean raw, boolean centered) {
    if (b == null || b.length < 6 || id < 0 || id >= u16(b, 0)) return null;
    int at = 6 + id * 8;
    if (at + 8 > b.length) return null;
    int w = b[at + 2] & 255,
        h = b[at + 3] & 255,
        base = u32(b, at + 4),
        cw = centered ? u16(b, 2) : w,
        ch = centered ? u16(b, 4) : h;
    if (w == 0
        || h == 0
        || cw > 1024
        || ch > 768
        || w > cw
        || h > ch
        || base < 0
        || base >= b.length) return null;
    int[] out = new int[cw * ch];
    int ox = (cw - w) / 2, oy = (ch - h) / 2;
    if (raw) {
      if (base + (long) w * h > b.length) return null;
      for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
          int i = b[base + y * w + x] & 255;
          out[(y + oy) * cw + x + ox] = i == 0 ? 0 : palette[i];
        }
    } else {
      if (base + h * 2 > b.length) return null;
      for (int y = 0; y < h; y++) {
        int p = base + u16(b, base + y * 2), x = 0;
        while (x < w) {
          if (p >= b.length) return null;
          int v = b[p++] & 255, n = (v & 128) != 0 ? v & 127 : (v & 64) != 0 ? v & 63 : v;
          if (n == 0 || x + n > w) return null;
          if ((v & 128) != 0) {
            x += n;
            continue;
          }
          int repeat = -1;
          if ((v & 64) != 0) {
            if (p >= b.length) return null;
            repeat = b[p++] & 255;
          }
          for (int k = 0; k < n; k++, x++) {
            if (repeat < 0 && p >= b.length) return null;
            int i = repeat < 0 ? b[p++] & 255 : repeat;
            out[(y + oy) * cw + x + ox] = palette[i];
          }
        }
      }
    }
    return RemasteredArt.groupBitmap(b, id, Bitmap.createBitmap(out, cw, ch, Bitmap.Config.ARGB_8888));
  }

  static final class Font {
    private static final Paint OUTLINE_PIXELS137 = new Paint();
    static { OUTLINE_PIXELS137.setFilterBitmap(true); }
    final byte[] data;
    final PCX tint;
    final int[] palette;
    final boolean game, fallback, wide;
    final Font substitute;
    final int low, high, height, spacing;
    // CJK fonts can see many thousands of distinct characters. Keep a bounded
    // cache and drop old references without recycling a bitmap still in a draw.
    final Map<Long, Bitmap> glyphs = new LinkedHashMap<Long, Bitmap>(128, .75f, true) {
      protected boolean removeEldestEntry(Map.Entry<Long, Bitmap> entry) { return size() > 1024; }
    };
    private boolean glyphsSmooth = PIXELS.isFilterBitmap();
    int fixedColor, shadedColor;
    private SystemFont systemFont;
    private RemasteredFont presentationFont;
    // Each immutable font face/size owns its own bounded layout cache. Translate
    // and normalize before lookup so locale/table changes cannot reuse old text.
    private final HudCache165.Text<Integer> widths165 = new HudCache165.Text<>();
    private final HudCache165.Text<List<String>> wraps165 = new HudCache165.Text<>();
    private long textArtRevision165 = -1;
    private boolean textHd165;
    private String textLanguage165, textDataLanguage165;
    private File textGeneration165;

    void clearTextCaches165() { widths165.clear(); wraps165.clear(); }

    private void prepareTextCaches165() {
      long revision = RemasteredArt.revision165();
      boolean hd = RemasteredArt.enabled();
      String language = PortText.language, dataLanguage = GameLanguage.dataCode();
      if(presentationFont!=null)presentationFont.selectLanguage(language);
      File generation = GameLocales149.generation();
      if (revision != textArtRevision165 || hd != textHd165
          || !Objects.equals(language, textLanguage165) || !Objects.equals(dataLanguage, textDataLanguage165)
          || !Objects.equals(generation, textGeneration165)) {
        clearTextCaches165();
        textArtRevision165 = revision; textHd165 = hd;
        textLanguage165 = language; textDataLanguage165 = dataLanguage; textGeneration165 = generation;
      }
    }

    Font withShadedColor(int color) {
      Font copy = substitute != null ? new Font(substitute.withShadedColor(color), height, spacing)
          : new Font(fallback ? null : data, tint, palette, spacing, height, wide);
      copy.presentationFont=presentationFont;
      copy.shadedColor = color;
      return copy;
    }

    Font withColor(int color) {
      Font copy = substitute != null ? new Font(substitute.withColor(color), height, spacing)
          : new Font(fallback ? null : data, tint, palette, spacing, height, wide);
      copy.presentationFont=presentationFont;
      copy.fixedColor = color;
      return copy;
    }

    Font presentation(boolean extended) {
      RemasteredFont selected=RemasteredFont.load(extended,height,spacing);
      if(selected==null)return this;
      selected.selectLanguage(PortText.language);
      Font copy=new Font(this,height,spacing);copy.presentationFont=selected;return copy;
    }

    private int presentationColor(int color) {
      if(fixedColor!=0)return fixedColor;
      int[] row=ramp(color);int index=row[0]*tint.stride+row[1]*8+1;
      int rgb=index<tint.pixels.length?palette[tint.pixels[index]&255]:0xffcbd3e8;
      if(Color.red(rgb)>=248&&Color.green(rgb)==0&&Color.blue(rgb)>=248)rgb=0xffcbd3e8;
      if(shadedColor!=0) {
        int light=Math.max(Color.red(rgb),Math.max(Color.green(rgb),Color.blue(rgb)));
        return Color.rgb(Color.red(shadedColor)*light/255,Color.green(shadedColor)*light/255,Color.blue(shadedColor)*light/255);
      }
      return rgb;
    }

    Font(byte[] bytes, PCX tint, int[] palette, int spacing, int size) {
      this(bytes, tint, palette, spacing, size, false);
    }

    Font(byte[] bytes, PCX tint, int[] palette, int spacing, int size, boolean wide) {
      this.wide = wide;
      substitute = null;
      fallback = bytes == null;
      if (fallback) {
        bytes = new byte[12];
        System.arraycopy("FONT".getBytes(CP), 0, bytes, 0, 4);
        bytes[6] = (byte) (size * .65);
        bytes[7] = (byte) size;
      }
      if (bytes == null || bytes.length < 8 || !new String(bytes, 0, 4, CP).equals("FONT"))
        throw new IllegalArgumentException("Original font is missing");
      data = bytes;
      low = data[4] & 255;
      high = data[5] & 255;
      height = data[7] & 255;
      if (high < low || height < 1 || height > 64 || 8 + 4 * (high - low + 1) > data.length)
        throw new IllegalArgumentException("Invalid FONT");
      this.tint = tint;
      this.palette = palette;
      this.spacing = spacing;
      game = tint.stride >= 64 && tint.pixels.length >= 192;
    }

    // Keep the available original letterforms and color ramps when only a
    // different size exists. The normal renderer still owns layout/wrapping.
    Font(Font source, int height, int spacing) {
      substitute = source;
      data = source.data;
      tint = source.tint;
      palette = source.palette;
      low = source.low;
      high = source.high;
      this.height = height;
      this.spacing = spacing;
      game = source.game;
      wide = source.wide;
      fallback = false;
      fixedColor = source.fixedColor;
      shadedColor = source.shadedColor;
    }

    int[] ramp(int c) {
      if (!game) return new int[] {0, c >= 2 && c <= 6 ? c - 2 : 0};
      switch (c) {
        case 3:
          return new int[] {0, 1};
        case 4:
          return new int[] {0, 2};
        case 5:
          return new int[] {0, 3};
        case 6:
          return new int[] {0, 4};
        case 7:
          return new int[] {0, 5};
        case 8:
          return new int[] {1, 0};
        case 11:
          return new int[] {0, 6};
        case 14:
          return new int[] {1, 1};
        case 15:
          return new int[] {1, 2};
        case 16:
          return new int[] {1, 3};
        case 17:
          return new int[] {1, 4};
        case 20:
          return new int[] {0, 7};
        case 21:
          return new int[] {1, 5};
        case 22:
          return new int[] {1, 6};
        case 23:
          return new int[] {1, 7};
        case 24:
          return new int[] {2, 0};
        case 25:
          return new int[] {2, 1};
        case 27:
          return new int[] {2, 2};
        case 28:
          return new int[] {2, 3};
        case 29:
          return new int[] {2, 4};
        case 30:
          return new int[] {2, 5};
        case 31:
          return new int[] {2, 7};
        default:
          return new int[] {0, 0};
      }
    }

    Bitmap glyph(int code, int color) {
      if(presentationFont!=null&&presentationFont.enabled()) {
        Bitmap hd=presentationFont.glyph(code,new int[]{presentationColor(color)});
        if(hd!=null)return hd;
      }
      if (substitute != null && glyphsSmooth != PIXELS.isFilterBitmap()) {
        // Resized substitute fonts must not retain the previous sampling mode.
        glyphs.clear();
        glyphsSmooth = PIXELS.isFilterBitmap();
      }
      long key = (long)color << 32 | (code & 0xffffffffL);
      if (glyphs.containsKey(key)) return glyphs.get(key);
      if (substitute != null) {
        Bitmap original = substitute.glyph(code, color);
        if (original == null) return null;
        int w = Math.max(1, Math.round((original.getWidth() - 1) * height / (float) substitute.height) + 1);
        Bitmap scaled = Bitmap.createBitmap(w, height, Bitmap.Config.ARGB_8888);
        new Canvas(scaled).drawBitmap(original, null, new RectF(0, 0, w, height), PIXELS);
        glyphs.put(key, scaled);
        return scaled;
      }
      int nativeCode = GameLanguage.glyphCode(code);
      int nativeOffset = nativeCode >= low && nativeCode <= high ? u32(data, 8 + (nativeCode - low) * 4) : 0;
      if (fallback || nativeOffset < 1 || nativeOffset + 4 > data.length) {
        int[] r = ramp(color), shades = new int[4];
        for (int i = 0; i < shades.length; i++) {
          int index = r[0] * tint.stride + r[1] * 8 + i + 1;
          int rgb = index < tint.pixels.length ? palette[tint.pixels[index] & 255] : 0xffcbd3e8;
          if (Color.red(rgb) >= 248 && Color.green(rgb) == 0 && Color.blue(rgb) >= 248)
            rgb = i == 0 ? 0xffcbd3e8 : shades[i - 1];
          if (shadedColor != 0) {
            int light = Math.max(Color.red(rgb), Math.max(Color.green(rgb), Color.blue(rgb)));
            rgb = Color.rgb(Color.red(shadedColor) * light / 255,
                Color.green(shadedColor) * light / 255, Color.blue(shadedColor) * light / 255);
          }
          shades[i] = fixedColor != 0 ? fixedColor : rgb;
        }
        Bitmap bitmap = systemFont().glyph(code, shades);
        glyphs.put(key, bitmap);
        return bitmap;
      }
      int p = nativeOffset;
      if (p < 1 || p + 4 > data.length) return null;
      int w = data[p++] & 255, h = data[p++] & 255, ox = data[p++] & 255, oy = data[p++] & 255;
      if (w > 64 || h > 64 || ox + w > 96 || oy + h > height || w == 0) return null;
      int cw = Math.max(1, w + ox + 1), n = 0;
      int[] out = new int[cw * height], r = ramp(color);
      while (n < w * h && p < data.length) {
        int b = data[p++] & 255;
        n += b >> 3;
        if (n >= w * h) break;
        int col = b & 7;
        if (col != 0) {
          int index = tint.pixels[r[0] * tint.stride + r[1] * 8 + col] & 255, rgb = palette[index];
          boolean transparent = index == 0 || (Color.red(rgb) >= 248 && Color.green(rgb) == 0 && Color.blue(rgb) >= 248);
          if (shadedColor != 0 && !transparent) {
            int shade = Math.max(Color.red(rgb), Math.max(Color.green(rgb), Color.blue(rgb)));
            rgb = Color.rgb(Color.red(shadedColor) * shade / 255,
                Color.green(shadedColor) * shade / 255, Color.blue(shadedColor) * shade / 255);
          }
          if (!transparent)
            out[(n / w + oy) * cw + n % w + ox] =
                fixedColor != 0 && (rgb & 0xffffff) != 0 ? fixedColor : rgb;
          n++;
        }
        // A zero-colour byte is a transparent run only. It does not emit an
        // extra pixel. Localized fonts use these runs between every row.
      }
      Bitmap image = Bitmap.createBitmap(out, cw, height, Bitmap.Config.ARGB_8888);
      glyphs.put(key, image);
      return image;
    }

    int advance(int c) {
      if(presentationFont!=null&&presentationFont.enabled()) {
        int advance=presentationFont.advance(c);if(advance>=0)return advance;
      }
      if (substitute != null) {
        if (c == 32 || c == 9) return Math.max(1, Math.round(substitute.advance(c) * height / (float) substitute.height));
        if (c < 32) return 0;
        Bitmap b = glyph(c, 2);
        return b == null ? 0 : b.getWidth() - 1 + spacing;
      }
      if (fallback) {
        if (c == 9) return advance(32) * 4;
        if (c < 32) return 0;
        return systemFont().advance(c);
      }
      if (c == 32) return (data[6] & 255) / 2;
      if (c == 9) return (data[6] & 255) * 2;
      if (c < 32) return 0;
      Bitmap b = glyph(c, 2);
      return b == null ? 0 : b.getWidth() - 1 + spacing;
    }

    private SystemFont systemFont() {
      if (systemFont == null) systemFont = new SystemFont(height, spacing, wide);
      return systemFont;
    }

    int measure(String s) {
      s = Normalizer.normalize(PortText.text(s), Normalizer.Form.NFC);
      return measureLiteral203(s);
    }

    private int measureLiteral203(String s){
      prepareTextCaches165();
      Integer cached = widths165.get(s, 0);
      if (cached != null) return cached;
      int w = 0;
      for (int i = 0; i < s.length();) { int code = s.codePointAt(i); w += advance(code); i += Character.charCount(code); }
      return widths165.put(s, 0, w, s.length());
    }

    List<String> lines(String s, int width) {
      s = Normalizer.normalize(PortText.text(s), Normalizer.Form.NFC).replace("\r", "");
      return wrap203(s,width,false);
    }

    List<String> wrap203(String s,int width,boolean literal){
      prepareTextCaches165();
      int cacheWidth=literal?~Math.max(0,width):Math.max(0,width);
      List<String> cached = wraps165.get(s, cacheWidth);
      if (cached != null) return cached;
      ArrayList<String> lines = new ArrayList<String>();
      // Unicode line boundaries support text without spaces and avoid leaving
      // CJK closing punctuation at the start of a line. Measure and split by
      // code point so supplementary characters are never cut in half.
      for (String paragraph : s.split("\n", -1)) {
        StringBuilder line = new StringBuilder();
        int x = 0;
        BreakIterator breaks = BreakIterator.getLineInstance(Locale.ROOT);
        breaks.setText(paragraph);
        int from = breaks.first();
        for (int to = breaks.next(); to != BreakIterator.DONE; from = to, to = breaks.next()) {
          String token = paragraph.substring(from, to);
          int w = literal?measureLiteral203(token):measure(token);
          if (width > 0 && x > 0 && x + w > width) {
            lines.add(line.toString().replaceAll(" +$", "")); line.setLength(0); x = 0;
          }
          if (width > 0 && w > width) {
            for (int i = 0; i < token.length();) {
              int code = token.codePointAt(i), a = advance(code); i += Character.charCount(code);
              if (x > 0 && x + a > width) { lines.add(line.toString()); line.setLength(0); x = 0; }
              line.appendCodePoint(code); x += a;
            }
          } else { line.append(token); x += w; }
        }
        lines.add(line.toString().replaceAll(" +$", ""));
      }
      int retained = s.length();
      for (String line : lines) retained += line.length();
      return wraps165.put(s, cacheWidth, Collections.unmodifiableList(lines), retained);
    }

    float draw(
        Canvas c,
        String s,
        float left,
        float top,
        int width,
        int align,
        int color,
        int lineHeight) {
      return drawStyled203(c,s,left,top,width,align,color,lineHeight,null);
    }

    float drawStyled203(Canvas c,String s,float left,float top,int width,int align,int color,
                        int lineHeight,java.util.function.IntFunction<Font> faceAt){
      int offset=0;
      // The outline face sits one logical pixel above the original green
      // menu actions. Move the whole caption, including its mnemonic and
      // secondary line; preserve identical geometry across hover/disabled.
      float menuOffset = presentationFont != null && presentationFont.enabled()
          && !game && color >= 3 && color <= 5 ? 1 : 0;
      for (String line : faceAt==null?lines(s,width):wrap203(s,width,true)) {
        int start=faceAt==null?0:s.indexOf(line,offset);
        if(start>=0)offset=start+line.length();
        // Classic text controls are line-local. Invisible and grey lock the
        // remainder of this line; a following color does not reveal it again.
        int current = color, previous = color;
        boolean hidden = false, locked = false;
        int remaining = faceAt==null?measure(line):measureLiteral203(line);
        float x = left + (align == 1 ? (width - remaining) / 2f : align == 2 ? width - remaining : 0);
        for (int i = 0; i < line.length();) {
          int code = line.codePointAt(i); i += Character.charCount(code);
          int step=advance(code);
          remaining-=step;
          if (code < 32) {
            if ((code==18 || code==19) && width>0) {
              float room=left+width-x-remaining;
              x+=code==18 ? room : (int)Math.floor(room/2);
            } else if (code == 9) x += step;
            else if (code == 11 || code == 12 || code == 20) hidden = true;
            else if (code == 1 && !locked) {
              int was = current; current = previous; previous = was;
            } else if (code != 1 && code != 13 && code != 18 && code != 19 && code != 26 && !locked) {
              previous = current; current = code;
              if (code == 5) locked = true;
            }
            continue;
          }
          Font face=faceAt==null||start<0?null:faceAt.apply(start+i-Character.charCount(code));
          Bitmap b = (face==null?this:face).glyph(code,current);
          if (b != null && !hidden) RemasteredArt.draw(c, b, x, top + menuOffset,
              presentationFont != null && presentationFont.enabled()
                  && RemasteredArt.replacement(b) != null ? OUTLINE_PIXELS137 : PIXELS);
          x += step;
        }
        top += lineHeight > 0 ? Math.max(lineHeight,height+1) : height;
      }
      return top;
    }
  }

  /** Rasterize the installed Android sans font once, then use the menu's own
   * highlight/face/shadow ramp. No external or bundled game font is needed. */
  private static final class SystemFont {
    final int height, spacing, baseline;
    final Paint ink = new Paint(Paint.ANTI_ALIAS_FLAG);
    final Map<Integer, Mask> masks = new LinkedHashMap<Integer, Mask>(128, .75f, true) {
      protected boolean removeEldestEntry(Map.Entry<Integer, Mask> entry) { return size() > 1024; }
    };

    static final class Mask {
      int width, advance;
      int[] pixels;
    }

    SystemFont(int height, int spacing, boolean wide) {
      this.height = height;
      this.spacing = spacing;
      ink.setTypeface(Typeface.create("sans-serif", height >= 14 ? Typeface.BOLD : Typeface.NORMAL));
      ink.setTextScaleX(wide ? 1.15f : 1f);
      ink.setTextSize(height);
      // Size from visible letters, not platform-dependent line padding.
      Rect bounds = new Rect();
      ink.getTextBounds("Hg", 0, 2, bounds);
      if (bounds.height() > height - 2)
        ink.setTextSize(height * Math.max(1, height - 2) / (float) bounds.height());
      ink.getTextBounds("Hg", 0, 2, bounds);
      baseline = Math.max(0, (height - 1 - bounds.height()) / 2) - bounds.top;
      ink.setColor(Color.WHITE);
    }

    Mask mask(int code) {
      Mask cached = masks.get(code);
      if (cached != null) return cached;
      String letter = new String(Character.toChars(Character.isValidCodePoint(code) && !(code >= 0xd800 && code <= 0xdfff) ? code : 0xfffd));
      Rect bounds = new Rect();
      float size = ink.getTextSize();
      ink.getTextBounds(letter, 0, letter.length(), bounds);
      if (bounds.height() > height - 1) {
        ink.setTextSize(size * Math.max(1, height - 1) / (float) bounds.height());
        ink.getTextBounds(letter, 0, letter.length(), bounds);
      }
      int left = Math.max(0, -bounds.left);
      int body = Math.max(Math.round(ink.measureText(letter)), bounds.right + left);
      Mask result = new Mask();
      result.advance = Math.max(1, body + (code == 32 ? 0 : spacing));
      result.width = Math.max(result.advance, body + 1);
      Bitmap mask = Bitmap.createBitmap(result.width, height, Bitmap.Config.ARGB_8888);
      float y = Math.max(-bounds.top, Math.min(baseline, height - 1 - bounds.bottom));
      new Canvas(mask).drawText(letter, left, y, ink);
      result.pixels = new int[result.width * height];
      mask.getPixels(result.pixels, 0, result.width, 0, 0, result.width, height);
      mask.recycle();
      ink.setTextSize(size);
      masks.put(code, result);
      return result;
    }

    int advance(int code) { return mask(code).advance; }

    Bitmap glyph(int code, int[] shades) {
      Mask mask = mask(code);
      int w = mask.width;
      int[] out = new int[w * height];
      for (int y = 0; y < height - 1; y++) for (int x = 0; x < w - 1; x++) {
        int alpha = mask.pixels[y * w + x] >>> 24;
        if (alpha != 0) out[(y + 1) * w + x + 1] = (alpha * 3 / 4 << 24) | (shades[3] & 0xffffff);
      }
      for (int y = 0; y < height; y++) for (int x = 0; x < w; x++) {
        int alpha = mask.pixels[y * w + x] >>> 24;
        if (alpha == 0) continue;
        int above = y == 0 ? 0 : mask.pixels[(y - 1) * w + x] >>> 24;
        int below = y == height - 1 ? 0 : mask.pixels[(y + 1) * w + x] >>> 24;
        int shade = height < 12 || above < 96 ? 0 : below < 96 ? 2 : 1;
        out[y * w + x] = (alpha << 24) | (shades[shade] & 0xffffff);
      }
      return Bitmap.createBitmap(out, w, height, Bitmap.Config.ARGB_8888);
    }
  }

  static final class Widget {
    int id, type, x, y, w, h, flags, smk, tx, ty, rx, ry, rx2, ry2, rw, rh;
    String text;

    RectF rect() {
      return new RectF(x, y, x + w, y + h);
    }

    RectF hit() {
      return (flags & 16) != 0 && rx2 > rx && ry2 > ry
          ? new RectF(x + rx, y + ry, x + rx2 + 1, y + ry2 + 1)
          : rect();
    }
  }

  static final class Anim {
    String name;
    int flags, x, y;
  }

  static final class Dialog {
    final byte[] b;
    final List<Widget> widgets = new ArrayList<Widget>();

    Dialog(byte[] b) {
      if (b == null || b.length < 86) throw new IllegalArgumentException("Missing original dialog");
      this.b = b;
      Set<Integer> seen = new HashSet<Integer>();
      ArrayList<Integer> textOffsets = new ArrayList<Integer>();
      ArrayList<byte[]> textSamples = new ArrayList<byte[]>();
      int p = u32(b, 66);
      while (p > 0) {
        if (p > b.length - 86 || !seen.add(p) || seen.size() > 512)
          throw new IllegalArgumentException("Invalid dialog chain");
        Widget w = new Widget();
        w.x = u16(b, p + 4);
        w.y = u16(b, p + 6);
        w.w = u16(b, p + 12);
        w.h = u16(b, p + 14);
        int textOffset = u32(b, p + 20);
        textOffsets.add(textOffset);
        if (textOffset > 0 && textOffset < b.length) {
          int end = textOffset; while (end < b.length && end - textOffset < 4096 && b[end] != 0) end++;
          textSamples.add(Arrays.copyOfRange(b, textOffset, end));
        }
        w.flags = u32(b, p + 24);
        w.id = u16(b, p + 32);
        w.type = u32(b, p + 34);
        w.smk = u32(b, p + 66);
        w.tx = u16(b, p + 70);
        w.ty = u16(b, p + 72);
        w.rx = u16(b, p + 54);
        w.ry = u16(b, p + 56);
        w.rx2 = u16(b, p + 58);
        w.ry2 = u16(b, p + 60);
        w.rw = u16(b, p + 74);
        w.rh = u16(b, p + 76);
        widgets.add(w);
        p = u32(b, p);
      }
      if (p < 0 || widgets.isEmpty()) throw new IllegalArgumentException("Invalid or empty dialog");
      Charset charset = GameLanguage.detectTextCharset116(textSamples, GameLanguage.charset());
      for (int i = 0; i < widgets.size(); i++) widgets.get(i).text = str(b, textOffsets.get(i), charset);
    }

    Widget get(int id) {
      for (Widget w : widgets) if (w.id == id) return w;
      return null;
    }

    List<Anim> animations(Widget w) {
      ArrayList<Anim> list = new ArrayList<Anim>();
      Set<Integer> seen = new HashSet<Integer>();
      int p = w.smk;
      while (p > 0) {
        if (p > b.length - 30 || !seen.add(p)) break;
        Anim a = new Anim();
        a.name = normal(str(b, u32(b, p + 10)));
        a.flags = u16(b, p + 4);
        a.x = (short) u16(b, p + 18);
        a.y = (short) u16(b, p + 20);
        list.add(a);
        p = u32(b, p);
      }
      Collections.reverse(list);
      return list;
    }
  }

  static final class Movie implements AutoCloseable {
    final int id, frames, interval, durationMs;
    final Bitmap bitmap;
    private Hd2Movie hdMovie, classicMovie140;
    private CinematicAudio144 cinematicAudio144;
    private boolean audio, cinematic;
    private float cinematicViewportWidth, cinematicViewportHeight;
    private final RectF cinematicPicture150 = new RectF();
    private double cinematicPosition150;
    private float[] menuBounds;
    private float menuOriginX, menuOriginY;
    private boolean drawingMenu, menuPrepared;
    int frame = -1;

    Movie(byte[] data) {
      this(data, false);
    }

    Movie(byte[] data, String sourcePath) {
      this(data);
      tryHdMovie(sourcePath);
    }

    Movie(java.io.File classicFile, String sourcePath) {
      this(ClassicMovies140.info(classicFile));
      classicMovie140 = new Hd2Movie(classicFile, bitmap.getWidth(), bitmap.getHeight(), true);
      if (sourcePath != null) tryHdMovie(sourcePath);
    }

    static Movie cascCinematic144(java.io.File file, String sourcePath) {
      Movie movie = new Movie(ClassicMovies140.infoCinematic149(file));
      try {
        movie.cinematic = true;
        movie.classicMovie140 = new Hd2Movie(file, movie.bitmap.getWidth(), movie.bitmap.getHeight(), true, true);
        movie.tryHdMovie(sourcePath);
        movie.cinematicAudio144 = new CinematicAudio144(file);
        movie.classicMovie140.prepareFrame(0, false);
        if (movie.hasHdMovie()) movie.hdMovie.prepareFrame(0, false);
        return movie;
      } catch (RuntimeException error) { movie.close(); throw error; }
    }

    private boolean synchronizedHdCinematic144() {
      if (!hasHdMovie() || hdMovie.failed()) return false;
      long length = hdMovie.durationMs();
      return length < 0 || Math.abs(length - durationMs) <= Math.max(1000, durationMs * .03);
    }

    void syncCinematic144(boolean paused, float gain) {
      if (cinematicAudio144 == null) return;
      boolean hdReady = synchronizedHdCinematic144() && hdMovie.hasFrame();
      boolean sdReady = classicMovie140 != null && classicMovie140.hasFrame();
      if (!hdReady && classicMovie140.failed()
          && (!hasHdMovie() || hdMovie.failed() || !synchronizedHdCinematic144()))
        throw new IllegalStateException("Could not decode imported cinematic");
      cinematicAudio144.sync(paused, gain, hdReady || sdReady);
    }

    double cinematicTime144(double originalTime) {
      return cinematicAudio144 == null ? originalTime : cinematicAudio144.positionMs();
    }

    boolean cinematicFinished144(double originalTime) {
      return cinematicAudio144 == null ? originalTime >= durationMs : cinematicAudio144.completed();
    }

    private Movie(ClassicMovies140.Info info) {
      this(new int[]{-1, info.width, info.height, info.duration, 1, info.duration});
    }

    private void tryHdMovie(String sourcePath) {
      if (!RemasteredArt.enabled()) return;
      String webm = normal(sourcePath).replaceFirst("\\.smk$", ".webm");
      java.io.File hd = RemasteredArt.file("hd2/" + webm);
      if (hd == null) hd = RemasteredArt.file(webm);
      // Remastered stores the identical campaign pedestal once per race.
      if (hd == null && webm.equals("glue/campaign/disk.webm")) hd = RemasteredArt.file("glue/campaign/diskprot.webm");
      if (hd != null) try {
        hdMovie = new Hd2Movie(hd, bitmap.getWidth() * 2, bitmap.getHeight() * 2);
      } catch (RuntimeException unavailable) {
        // A partial or damaged HD import must not remove the working classic movie.
        hdMovie = null;
      }
    }

    Movie(String hdPath,int width,int height) {
      this(new int[]{-1,Math.max(1,width),Math.max(1,height),1,67});
      tryHdMovie(hdPath);
      if(hdMovie==null)throw new IllegalArgumentException("Missing menu movie");
    }

    void menuGeometry(String path, float[] bounds) {
      java.io.File file=RemasteredArt.file("hd2/"+normal(path));
      if(file==null)file=RemasteredArt.file(path);
      if(file==null||bounds==null||bounds.length!=4)return;
      try {
        Hd2Movie replacement=new Hd2Movie(file,Math.round(bounds[2]*2),Math.round(bounds[3]*2));
        if(hdMovie!=null)hdMovie.close();
        hdMovie=replacement; menuBounds=bounds.clone();
      } catch(RuntimeException unavailable) { }
    }

    boolean hasHdMovie() { return hdMovie != null && RemasteredArt.enabled(); }
    private Hd2Movie menuMovie140() { return hasHdMovie() ? hdMovie : classicMovie140; }
    boolean hasAsyncMenuMovie140() { return menuMovie140() != null; }

    // CASC Classic portraits are asynchronous too. Keep their last picture
    // through idle/talking handoffs while releasing the retired decoder.
    boolean hasPortraitFrame151() {
      return classicMovie140 != null ? classicMovie140.hasFrame() : frame >= 0;
    }

    void holdPortraitFrame151() {
      if (classicMovie140 != null) classicMovie140.hold();
    }

    boolean drawLastPortraitFrame151(Canvas c, float x, float y, float width, float height, Paint paint) {
      if (classicMovie140 != null)
        return classicMovie140.drawLastFrame(c, x, y, width, height, bitmapPaint(paint));
      if (frame < 0) return false;
      c.drawBitmap(bitmap, null, new RectF(x, y, x + width, y + height), bitmapPaint(paint));
      return true;
    }

    float menuCenterX() {
      return hasHdMovie() && menuBounds != null ? menuBounds[0] + menuBounds[2] / 2f : Float.NaN;
    }

    void prepareMenuFrame() {
      // Only the visible briefing asks for its first hover picture. Do not
      // rewarm automatically after a memory-pressure trim.
      Hd2Movie movie = menuMovie140();
      if (menuPrepared || movie == null) return;
      menuPrepared = true;
      movie.prepareFrame(0, true);
    }

    boolean prepareMenuHandoff(double time, boolean loop) {
      Hd2Movie movie = menuMovie140();
      if (movie == null || movie.failed()) return true;
      // Keep the previous appearance until this asynchronous variant catches up.
      // A retained first frame is not a synchronized hover frame.
      return movie.prepareHandoffFrame(time, loop);
    }

    boolean prepareMenuStart153(boolean loop) {
      Hd2Movie movie = menuMovie140();
      return movie == null || movie.failed() || movie.prepareStartFrame153(loop);
    }

    boolean waitingForHdFrame() {
      Hd2Movie movie = menuMovie140();
      return movie != null && !movie.failed() && !movie.hasFrame();
    }

    void drawMenu(Canvas c,float originX,float originY,float classicX,float classicY,
        double time,boolean loop,Paint paint) {
      drawingMenu=true; menuOriginX=originX; menuOriginY=originY;
      try { draw(c,originX+classicX,originY+classicY,bitmap.getWidth(),bitmap.getHeight(),time,loop,paint); }
      finally {drawingMenu=false;}
    }

    Movie(byte[] data, boolean audio) {
      this(NativeBridge.movieOpen(data, audio));
      this.audio = audio;
    }

    Movie(int slot, String path) {
      this(NativeBridge.movieOpenAsset(slot, path, true));
      audio = cinematic = true;
      tryHdMovie(path);
    }

    private Movie(int[] m) {
      id = m[0];
      frames = m[3];
      interval = Math.max(1, m[4]);
      durationMs = m.length > 5 ? Math.max(1, m[5]) : frames * interval;
      bitmap = Bitmap.createBitmap(m[1], m[2], Bitmap.Config.ARGB_8888);
    }

    void drawCinematic(Canvas canvas, float width, float height, double time, Paint paint) {
      time = cinematicTime144(time);
      cinematicPosition150 = time;
      cinematicViewportWidth = width; cinematicViewportHeight = height;
      try {
        float fallbackWidth = Math.min(width, 640);
        cinematicPicture150.set((width-fallbackWidth)/2f,(height-bitmap.getHeight())/2f,
            (width+fallbackWidth)/2f,(height+bitmap.getHeight())/2f);
        draw(canvas, (width - fallbackWidth) / 2f, (height - bitmap.getHeight()) / 2f,
            fallbackWidth, bitmap.getHeight(), time, false, paint);
      } finally {
        cinematicViewportWidth = cinematicViewportHeight = 0;
      }
    }

    RectF cinematicPicture150() { return cinematicPicture150; }
    double cinematicPosition150() { return cinematicPosition150; }

    void draw(
        Canvas c,
        float x,
        float y,
        float width,
        float height,
        double time,
        boolean loop,
        Paint paint) {
      if (hdMovie != null && RemasteredArt.enabled()) {
        // Keep the original Smacker timeline and fallback picture current.
        // Its soundtrack remains on the existing native audio channel.
        if (audio) updateFrame(time, loop);
        long hdDuration = hdMovie.durationMs();
        double originalDuration = durationMs;
        boolean synchronizedMovie = !cinematic || hdDuration < 0
            || Math.abs(hdDuration - originalDuration) <= Math.max(1000, originalDuration * .03);
        float dx = x, dy = y, dw = width, dh = height;
        if(drawingMenu&&menuBounds!=null) {
          dx=menuOriginX+menuBounds[0];dy=menuOriginY+menuBounds[1];dw=menuBounds[2];dh=menuBounds[3];
        }
        // The Blizzard logo retains the original non-square stored pixels.
        // Identical source dimensions keep the classic display rectangle.
        if (cinematic && hdMovie.displayWidth() > 0 && hdMovie.displayHeight() > 0
            && (hdMovie.displayWidth() != bitmap.getWidth() || hdMovie.displayHeight() != bitmap.getHeight())) {
          float availableWidth = cinematicViewportWidth > 0 ? cinematicViewportWidth : width;
          float availableHeight = cinematicViewportHeight > 0 ? cinematicViewportHeight : height;
          float scale = Math.min(availableWidth / hdMovie.displayWidth(), availableHeight / hdMovie.displayHeight());
          dw = hdMovie.displayWidth() * scale; dh = hdMovie.displayHeight() * scale;
          dx = (cinematicViewportWidth > 0 ? 0 : x) + (availableWidth - dw) / 2;
          dy = (cinematicViewportHeight > 0 ? 0 : y) + (availableHeight - dh) / 2;
        }
        // Matching cuts share timestamps. Extra tail frames must not stretch
        // the whole movie and gradually move speech out of sync.
        if (synchronizedMovie && hdMovie.draw(c, dx, dy, dw, dh, time, loop, bitmapPaint(paint))) {
          if(cinematicViewportWidth>0)cinematicPicture150.set(dx,dy,dx+dw,dy+dh);
          return;
        }
        // Menu hover layers are decoded lazily. Their HD base/backdrop remains
        // visible until ready; drawing an SD movie here flashes the old artwork.
        if (drawingMenu && RemasteredArt.enabled() && synchronizedMovie && !hdMovie.failed()) return;
      }
      if (classicMovie140 != null) {
        classicMovie140.draw(c, x, y, width, height, time, loop, bitmapPaint(paint));
        return;
      }
      updateFrame(time, loop);
      c.drawBitmap(bitmap, null, new RectF(x, y, x + width, y + height), bitmapPaint(paint));
    }

    private void updateFrame(double time, boolean loop) {
      if(id<0)return;
      int f = (int) (Math.max(0, time) / interval);
      f = loop ? f % frames : Math.min(f, frames - 1);
      if (f != frame) {
        NativeBridge.movieFrame(id, time, loop, bitmap);
        frame = f;
      }
    }

    public void close() {
      if (cinematicAudio144 != null) cinematicAudio144.close();
      if (hdMovie != null) hdMovie.close();
      if (classicMovie140 != null) classicMovie140.close();
      if(id>=0)NativeBridge.movieClose(id);
    }
  }

  final Map<String, byte[]> bytes = new HashMap<String, byte[]>();
  final Map<String, PCX> images = new HashMap<String, PCX>();
  final Map<String, byte[]> fonts = new HashMap<String, byte[]>();
  private final Map<String, String> fontEncodings = new HashMap<String, String>();
  private final Set<String> unavailableFonts = new HashSet<String>();
  private final Map<String, String> rejected = new LinkedHashMap<String, String>();
  private final Map<String, String> selected = new LinkedHashMap<String, String>();
  private final Map<String, String> fontStatus = new LinkedHashMap<String, String>();
  private final Set<String> missing = new LinkedHashSet<String>();
  private static final int[] SOURCES = {2, 1, 0, 4};
  private static final String[] SOURCE_NAMES = {"StarDat.mpq", "BrooDat.mpq", "Patch_rt.mpq", "map", "imported interface"};

  private interface Decoder<T> { T decode(int source, byte[] data); }

  // A patch can contain an unreadable entry while a lower-priority archive has
  // a usable copy. Validate each candidate before committing to that source.
  private <T> T decode(String name, Decoder<T> decoder) {
    String n = normal(name);
    for (int slot : SOURCES) {
      try {
        byte[] data;
        try (LaunchTiming205.Span ignored = LaunchTiming205.span("Classic interface assets", "Read MPQ members")) {
          data = NativeBridge.asset(slot, n);
        }
        if (data == null || data.length == 0) {
          LaunchTiming205.count("Classic interface assets", "Missing member probes", 1);
          continue;
        }
        LaunchTiming205.count("Classic interface assets", "Unpacked member bytes", data.length);
        T decoded;
        try (LaunchTiming205.Span ignored = LaunchTiming205.span("Classic interface assets", "Parse or decode members")) {
          decoded = decoder.decode(slot, data);
        }
        if (selected.size() < 96 || selected.containsKey(n))
          selected.put(n, SOURCE_NAMES[slot] + " (" + data.length + " bytes)");
        missing.remove(n);
        return decoded;
      } catch (RuntimeException error) {
        LaunchTiming205.count("Classic interface assets", "Rejected member probes", 1);
        String key = SOURCE_NAMES[slot] + ": " + n;
        if (rejected.size() < 16 || rejected.containsKey(key))
          rejected.put(key, error.getClass().getSimpleName() + ": " + error.getMessage());
      }
    }
    if (missing.size() < 48) missing.add(n);
    throw new IllegalArgumentException("Missing or unreadable asset: " + n);
  }

  String diagnostics() {
    StringBuilder result = new StringBuilder();
    result.append("Font choices:\n");
    for (Map.Entry<String, String> entry : fontStatus.entrySet())
      result.append("font").append(entry.getKey()).append(": ").append(entry.getValue()).append('\n');
    result.append("Loaded assets:\n");
    for (Map.Entry<String, String> entry : selected.entrySet())
      result.append(entry.getKey()).append(" <- ").append(entry.getValue()).append('\n');
    result.append("Missing/unreadable candidates (another path may have loaded):\n");
    for (String path : missing) result.append(path).append('\n');
    result.append("Rejected candidates:\n");
    for (Map.Entry<String, String> entry : rejected.entrySet())
      result.append(entry.getKey()).append(" — ").append(entry.getValue()).append('\n');
    return result.toString();
  }

  Dialog dialog(String name) { return decode("rez/" + name + ".bin", (slot, data) -> new Dialog(data)); }

  byte[] read(String name) {
    String n = normal(name);
    if (bytes.containsKey(n)) return bytes.get(n);
    byte[] b;
    try { b = decode(n, (slot, data) -> data); }
    catch (IllegalArgumentException missing) { return null; }
    RemasteredArt.groupSource(n, b);
    if (b != null && b.length < 1024 * 1024) bytes.put(n, b);
    return b;
  }

  int[] pcxPalette(String name) {
    return decode(name, (slot, data) -> PCX.readPalette(data));
  }

  PCX pcx(String name, boolean alpha, int glass) {
    String k = name + ":" + alpha + ":" + glass;
    if (images.containsKey(k)) return images.get(k);
    PCX p = decode(name, (slot, data) -> new PCX(data, alpha, glass));
    RemasteredArt.pcx(name, p);
    images.put(k, p);
    return p;
  }

  Font font(String size, PCX tint, int[] pal, int spacing) {
    int height = Integer.parseInt(size.replace("x", ""));
    Font exact = originalFont(size, tint, pal, spacing);
    if (exact != null) {
      fontStatus.put(size, "ORIGINAL: font" + size + ".fnt; " + fontSource(size));
      return exact;
    }
    List<String> alternatives = new ArrayList<String>(Arrays.asList("8", "10", "12", "14", "16", "16x", "32", "50"));
    alternatives.remove(size);
    Collections.sort(alternatives, (a, b) -> Double.compare(fontDistance(a, size), fontDistance(b, size)));
    for (String candidate : alternatives) {
      Font original = originalFont(candidate, tint, pal, spacing);
      if (original != null) {
        fontStatus.put(size, "ORIGINAL SUBSTITUTE: font" + candidate + ".fnt scaled to " + height
            + " px; " + fontSource(candidate));
        return new Font(original, height, spacing);
      }
    }
    fontStatus.put(size, "STYLED SYSTEM FALLBACK: Android sans-serif "
        + (height >= 14 ? "bold" : "regular") + (size.endsWith("x") ? ", wide buttons" : "")
        + ", menu palette shading; no usable original font in either path at any supported size");
    return new Font(null, tint, pal, spacing, height, size.endsWith("x"));
  }

  private static double fontDistance(String candidate, String requested) {
    int actual = Integer.parseInt(candidate.replace("x", ""));
    int desired = Integer.parseInt(requested.replace("x", ""));
    return Math.abs(Math.log(actual / (double) desired))
        + (candidate.endsWith("x") == requested.endsWith("x") ? 0 : .05);
  }

  private String fontSource(String size) {
    for (String prefix : new String[]{"files/font/", "font/"}) {
      String path = prefix + "font" + size + ".fnt";
      if (selected.containsKey(path)) return path + " <- " + selected.get(path)
          + "; " + fontEncodings.get(size);
    }
    return "validated original font";
  }

  private Font originalFont(String size, PCX tint, int[] pal, int spacing) {
    if (unavailableFonts.contains(size)) return null;
    int height = Integer.parseInt(size.replace("x", ""));
    byte[] b = fonts.get(size);
    if (b != null) return new Font(b, tint, pal, spacing, height, size.endsWith("x"));
    for (String prefix : GameLanguage.russianData ? new String[]{"font/", "files/font/"} : new String[]{"files/font/", "font/"}) {
      try {
        Font font = decode(prefix + "font" + size + ".fnt", (slot, data) -> {
          byte[] readable = fontBytes(slot, data);
          Font decoded = new Font(readable, tint, pal, spacing, height, size.endsWith("x"));
          fontEncodings.put(size, readable == data ? "plain FONT" : "installed font decrypted; checksum verified");
          return decoded;
        });
        fonts.put(size, font.data);
        return font;
      } catch (RuntimeException unavailableFont) {
        // Installed archives may contain unreadable font payloads. Try the
        // next original source, then use the readable UI fallback.
      }
    }
    unavailableFonts.add(size);
    return null;
  }

  private byte[] fontBytes(int source, byte[] data) {
    if (ClassicFontCipher.isPlain(data)) return data;
    if (!ClassicFontCipher.isWrapped(data))
      throw new IllegalArgumentException("Unsupported font data; original file exists");
    String failure = "Encrypted font: installation metadata unavailable";
    // Prefer metadata from the font's own archive; an installed patch can use
    // the base game's metadata. Neither metadata nor its contents are logged.
    for (int slot : source == 0 ? new int[]{0} : new int[]{source, 0}) {
      byte[] metadata = null;
      try {
        byte[] stored = NativeBridge.asset(slot, "font/font.gid");
        if (stored == null) continue;
        metadata = stored.clone();
        return ClassicFontCipher.decodeFont(data, metadata);
      } catch (RuntimeException invalid) {
        failure = "Encrypted font: installed metadata or font checksum could not be validated";
      } finally {
        if (metadata != null) Arrays.fill(metadata, (byte) 0);
      }
    }
    throw new IllegalArgumentException(failure);
  }

  void clearImages() {
    images.clear();
    bytes.clear();
  }
}
