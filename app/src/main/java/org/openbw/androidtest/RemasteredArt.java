package org.openbw.androidtest;

import android.graphics.*;
import java.io.*;
import java.util.*;

/** Optional local HD presentation. Classic bitmaps retain layout, palettes and hit masks. */
final class RemasteredArt {
  private static volatile File root;
  private static volatile boolean carbot141;
  static ConsoleSkin211 consoleSkin;
  private static final Map<Bitmap, Bitmap> replacements = Collections.synchronizedMap(new WeakHashMap<Bitmap, Bitmap>());
  private static final Map<Bitmap, String> backdrops = Collections.synchronizedMap(new WeakHashMap<Bitmap, String>());
  private static final LinkedHashMap<String, Bitmap> textures = new LinkedHashMap<String, Bitmap>(32, .75f, true);
  private static final Set<String> missing = new HashSet<>();
  private static final Map<String, long[]> groups = new HashMap<>();
  private static final Map<byte[], String> groupSources = new WeakHashMap<>();
  private static final Map<Bitmap, WireState> wireStates = new WeakHashMap<>();
  private static final class WireState {
    final int id; final String kind; final byte[] grp; final int[] pixels, scratch;
    Rect cargoBounds;
    int generation; boolean dirty;
    WireState(int id, String kind, byte[] grp, int[] pixels, int generation) {
      this.id=id; this.kind=kind; this.grp=grp; this.pixels=pixels;
      this.generation=generation; this.scratch=new int[pixels.length];
    }
  }
  private static volatile long artRevision165;
  static long revision165() { return artRevision165; }

  // AndroidBitmap writes must not rely on Java's generation ID changing.
  // The two native wire callers mark writes explicitly before conversion.
  static void dirtyWire165(Bitmap bitmap) {
    WireState state = wireStates.get(bitmap);
    if (state != null) state.dirty = true;
  }

  private static long textureBytes, cacheHits136, cacheMisses136, cacheEvictions136;

  /** Called by the renderer worker; counts describe reusable cache ownership only. */
  static synchronized long[] memoryStats136() {
    return new long[]{textureBytes, cacheLimit, textures.size(), cacheHits136, cacheMisses136,
        cacheEvictions136};
  }
  private static volatile long cacheLimit = 48L << 20;

  static synchronized void setMemoryLimit(long bytes) {
    cacheLimit = Math.max(0, bytes);
    while (!textures.isEmpty() && textureBytes > cacheLimit) {
      Map.Entry<String, Bitmap> first = textures.entrySet().iterator().next();
      textureBytes -= first.getValue().getAllocationByteCount();
      textures.remove(first.getKey()); ++cacheEvictions136;
    }
    if (cacheLimit == 0) clearMemory();
  }

  static synchronized void trimMemory() {
    // Active screens own their replacements through weak classic-image keys.
    // Drop reusable cache ownership without making those screens flash to SD.
    textures.clear(); groups.clear(); missing.clear(); textureBytes = 0;
  }

  static synchronized void clearMemory() {
    ++artRevision165;
    textures.clear(); groups.clear(); groupSources.clear(); missing.clear();
    replacements.clear(); backdrops.clear(); wireStates.clear(); textureBytes = 0;
  }

  static synchronized void configure(File directory) {
    if (Objects.equals(root, directory)) return;
    root = directory;
    ++artRevision165;
    carbot141 = CarbotPack141.isRenderDirectory(directory);
    textures.clear(); groups.clear(); groupSources.clear(); missing.clear(); replacements.clear(); backdrops.clear(); wireStates.clear(); textureBytes = 0;
  }

  static boolean enabled() { return root != null && cacheLimit > 0; }
  static File directory() { return root; }
  static boolean carbot141() { return enabled() && carbot141; }

  static File file(String path) {
    File directory = root;
    if (directory == null || cacheLimit == 0 || path == null) return null;
    String normalized = path.replace('\\', '/').toLowerCase(Locale.ROOT);
    if (normalized.startsWith("/") || normalized.contains(":") || normalized.indexOf('\0') >= 0) return null;
    for (String part : normalized.split("/")) if (part.equals("..") || part.equals(".")) return null;
    if(normalized.startsWith("hd2/smk/")||normalized.startsWith("smk/")) {
      File localized=GameLocales149.mediaFile(normalized);if(localized!=null)return localized;
    }
    File candidate = new File(directory, normalized);
    return candidate.isFile() ? candidate : null;
  }

  static void register(Bitmap classic, Bitmap hd) {
    if (classic != null && hd != null) replacements.put(classic, hd);
  }

  static Bitmap replacement(Bitmap bitmap) { return replacements.get(bitmap); }

  static void draw(Canvas canvas, Bitmap bitmap, float x, float y, Paint paint) {
    if (bitmap == null) return;
    Bitmap hd = replacements.get(bitmap);
    if (hd == null) canvas.drawBitmap(bitmap, x, y, paint);
    else canvas.drawBitmap(hd, null, new RectF(x, y, x + bitmap.getWidth(), y + bitmap.getHeight()), paint);
  }

  static void draw(Canvas canvas, Bitmap bitmap, Rect source, RectF target, Paint paint) {
    if (bitmap == null) return;
    Bitmap hd = replacements.get(bitmap);
    if (hd == null) canvas.drawBitmap(bitmap, source, target, paint);
    else {
      Rect crop = source == null ? null : new Rect(
          Math.round(source.left * hd.getWidth() / (float)bitmap.getWidth()),
          Math.round(source.top * hd.getHeight() / (float)bitmap.getHeight()),
          Math.round(source.right * hd.getWidth() / (float)bitmap.getWidth()),
          Math.round(source.bottom * hd.getHeight() / (float)bitmap.getHeight()));
      canvas.drawBitmap(hd, crop, target, paint);
    }
  }

  /** Keep uncropped illustration art available to the fullscreen story compositor. */
  static Bitmap fullBackdrop137(Bitmap classic) {
    String path=backdrops.get(classic);
    Bitmap full=path==null?null:texture(path,-1);
    if(full!=null)return full;
    Bitmap replacement=replacements.get(classic);
    return replacement==null?classic:replacement;
  }

  /** Reveal authored side scenery without moving the classic controls or stretching the room. */
  static void drawBackdrop(Canvas canvas, Bitmap classic, float viewportWidth, Paint paint) {
    String path = viewportWidth > 640 ? backdrops.get(classic) : null;
    Bitmap hd = path == null ? null : texture(path, -1);
    if (hd == null) { draw(canvas, classic, 0, 0, paint); return; }
    float height = classic.getHeight(), width = hd.getWidth() * height / hd.getHeight();
    canvas.drawBitmap(hd, null, new RectF((640 - width) / 2, 0, (640 + width) / 2, height), paint);
  }

  /** Keep the complete title composition inside the viewport, centered on the control plane. */
  static void drawTitle(Canvas canvas,Bitmap classic,float width,float height,Paint paint) {
    Bitmap hd=replacements.get(classic);
    if(hd==null){draw(canvas,classic,null,new RectF(0,0,640,height),paint);return;}
    float scale=Math.min(width/hd.getWidth(),height/hd.getHeight());
    float w=hd.getWidth()*scale,h=hd.getHeight()*scale;
    canvas.drawBitmap(hd,null,new RectF((640-w)/2,(height-h)/2,(640+w)/2,(height+h)/2),paint);
  }

  /** HD room panels include scenery beyond the classic control rectangle. */
  static boolean drawMenuPanel(Canvas canvas,Bitmap classic,float x,float y,float controlWidth,
      boolean anchorRight,Paint paint) {
    Bitmap hd=replacements.get(classic);
    if(hd==null)return false;
    float width=hd.getWidth()/2f,height=hd.getHeight()/2f;
    float left=anchorRight?x+controlWidth-width:x;
    canvas.drawBitmap(hd,null,new RectF(left,y,left+width,y+height),paint);
    return true;
  }

  static void pcx(String name, NativeArt.PCX classic) {
    if (!enabled()) return;
    String n = NativeArt.normal(name);
    // Palette and lookup PCXs are data, never display texture replacements.
    if (n.contains("tfont") || n.contains("ticon") || n.contains("teffect") || n.contains("twire")) return;
    String path = "hd2/" + n.replaceFirst("\\.pcx$", ".dds");
    if (n.matches("game/[ztp](conover|pbrempt|pbrfull)\\.pcx")) {
      String race = n.charAt(5) == 'z' ? "zerg" : n.charAt(5) == 't' ? "terran" : "protoss";
      path = "hd2/game/consoles/" + race + "/" + n.substring(6).replace(".pcx", ".dds");
    }
    Bitmap hd = texture(path, -1);
    if (hd == null) return;
    // HD backgrounds include 16:9 side scenery. Existing dialogs occupy the central 4:3 area.
    if (n.endsWith("/backgnd.pcx") || n.matches("glue/pal[tzp][abc]x?/[^/]+\\.pcx")) {
      backdrops.put(classic.image, path);
      int centerWidth=Math.round(hd.getHeight()*classic.width/(float)classic.height);
      if(centerWidth>0&&centerWidth<hd.getWidth())
        hd=Bitmap.createBitmap(hd,(hd.getWidth()-centerWidth)/2,0,centerWidth,hd.getHeight());
    }
    register(classic.image, hd);
  }

  /** The same authored console pieces serve compact and expanded HUDs. */
  static Bitmap console137(int width, int race, boolean expanded) {
    if (!enabled() || width < 640 || race < 0 || race > 2) return null;
    ConsoleSkin211 skin = consoleSkin;
    boolean cartoon = skin == null && carbot141();
    String directory = "hd2/game/consoles/" + new String[]{"zerg", "terran", "protoss"}[race] + "/";
    Bitmap left = texture(directory + "console_left.dds", -1);
    Bitmap center = texture(directory + "console_center.dds", -1);
    Bitmap right = texture(directory + "console_right.dds", -1);
    Bitmap portraitRim = texture(directory + "conover.dds", -1);
    if (left == null || center == null || right == null || portraitRim == null
        || (skin == null && (portraitRim.getWidth() != (cartoon ? (race == 1 ? 136 : 128) : PortraitLayout134.RIM_SIZE)
        || portraitRim.getHeight() != (cartoon ? 144 : PortraitLayout134.RIM_SIZE)))) return null;
    // Cartooned's three consoles share the same authored anchors. Its 397px
    // left piece and 332px right piece are not the normal HD race dimensions.
    int leftCrop = skin != null ? 212 : cartoon ? 210 : race == 2 ? 212 : 208;
    int rightCrop = skin != null ? skin.rightCrop(right.getWidth()) : cartoon ? 456 : race == 0 ? 456 : race == 1 ? 468 : 442;
    if (left.getWidth() < leftCrop + 432 || right.getWidth() < rightCrop + 472) return null;
    int pixelsWide = width * 2, extension = (width - 640) * 2;
    Bitmap hd = Bitmap.createBitmap(pixelsWide, 960, Bitmap.Config.ARGB_8888);
    Canvas canvas = new Canvas(hd);
    Paint paint = new Paint(); paint.setFilterBitmap(true);
    int centerLeft = 276 + (expanded ? 0 : extension / 2);
    int centerWidth = center.getWidth() + (expanded ? extension : 0);
    int centerHeight = cartoon || skin != null ? center.getHeight() : 256;
    int centerTop = 960 - centerHeight;
    // Retain each piece's authored 2x scale, including its transparent padding.
    // The old 578px center was squeezed into 532px, putting queues under its rim.
    int leftWidth = left.getWidth() - leftCrop, rightWidth = rightCrop + 472;
    canvas.drawBitmap(left, new Rect(leftCrop, 0, left.getWidth(), left.getHeight()),
        new RectF(0, 960 - left.getHeight(), leftWidth, 960), paint);
    canvas.drawBitmap(right, new Rect(0, 0, rightWidth, right.getHeight()),
        new RectF(pixelsWide - rightWidth, 960 - right.getHeight(), pixelsWide, 960), paint);
    // On very wide viewports extend only the decorative wings. Never stretch
    // the minimap, portrait, command cells or information opening.
    int centerMiddle = centerLeft + centerWidth / 2;
    for (int x = leftWidth; x < centerMiddle; x += 256) {
      int span = Math.min(256, centerMiddle - x);
      canvas.drawBitmap(left, new Rect(left.getWidth() - 256, 0, left.getWidth() - 256 + span, left.getHeight()),
          new RectF(x, 960 - left.getHeight(), x + span, 960), paint);
    }
    for (int x = pixelsWide - rightWidth; x > centerMiddle; x -= 256) {
      int span = Math.min(256, x - centerMiddle);
      canvas.drawBitmap(right, new Rect(256 - span, 0, 256, right.getHeight()),
          new RectF(x - span, 960 - right.getHeight(), x, 960), paint);
    }
    if (!expanded || extension == 0) {
      canvas.drawBitmap(center, null, new RectF(centerLeft, centerTop, centerLeft + centerWidth, 960), paint);
    } else {
      // Preserve both curved sides at native size. Only the middle beam and
      // empty black information area grow for the single-row large selection.
      int cap = 256;
      canvas.drawBitmap(center, new Rect(0, 0, cap, centerHeight),
          new RectF(centerLeft, centerTop, centerLeft + cap, 960), paint);
      int middle = center.getWidth() - cap * 2;
      float span = centerWidth - cap * 2;
      int pieces = Math.max(1, Math.round(span / middle));
      if ((pieces & 1) == 0) ++pieces;
      // Alternate direction at each join. The organic Zerg beam keeps its
      // texture and both end seams match, instead of becoming a long smear.
      for (int i = 0; i < pieces; i++) {
        float x0 = centerLeft + cap + span * i / pieces;
        float x1 = centerLeft + cap + span * (i + 1) / pieces;
        canvas.save();
        if ((i & 1) != 0) { canvas.translate(x0 + x1, 0); canvas.scale(-1, 1); }
        canvas.drawBitmap(center, new Rect(cap, 0, center.getWidth() - cap, centerHeight),
            new RectF(x0, centerTop, x1, 960), paint);
        canvas.restore();
      }
      canvas.drawBitmap(center, new Rect(center.getWidth() - cap, 0, center.getWidth(), centerHeight),
          new RectF(centerLeft + centerWidth - cap, centerTop, centerLeft + centerWidth, 960), paint);
    }
    // Transfer the authored portrait opening after composition. No Classic
    // underlay or Classic alpha mask can leak through the HD console.
    int videoLeft = (skin == null ? PortraitLayout134.videoLeft(race, cartoon) : skin.videoLeft()) + extension;
    int videoTop = skin == null ? PortraitLayout134.videoTop(cartoon) : skin.videoTop();
    int videoWidth = PortraitLayout134.VIDEO_WIDTH;
    int videoHeight = PortraitLayout134.videoHeight(cartoon);
    int[] opening = new int[videoWidth * videoHeight];
    portraitRim.getPixels(opening, 0, videoWidth,
        videoLeft - extension - (skin == null ? PortraitLayout134.rimLeft(race, cartoon) : skin.rimLeft()),
        videoTop - (skin == null ? PortraitLayout134.RIM_TOP : skin.rimTop()), videoWidth, videoHeight);
    hd.setPixels(opening, 0, videoWidth, videoLeft, videoTop, videoWidth, videoHeight);
    return hd;
  }

  static void console(NativeArt.PCX classic, int race) {
    if (classic.width == 640 && classic.height == 480)
      register(classic.image, console137(640, race, false));
  }

  // Match each HD wire segment to the color the existing simulation renderer
  // already selected. This preserves randomized damage, shields and Zerg heatmaps.
  static void wire(Bitmap classic, byte[] grp, int unitId, String kind) {
    if (!enabled() || classic == null || grp == null || unitId < 0 || grp.length < 6 || unitId >= u16(grp, 0)) { wireFallback192(classic); return; }
    WireState prior = wireStates.get(classic);
    int generation = classic.getGenerationId();
    boolean sameSource165 = prior != null && prior.id == unitId && prior.grp == grp
        && prior.kind.equals(kind) && prior.pixels.length == classic.getWidth() * classic.getHeight();
    if (sameSource165 && !prior.dirty && prior.generation == generation && replacements.get(classic) != null) return;
    // The single-selection atlas contains each unit's full HD/Carbot damage layers.
    // Apply the passenger's own native damage colors to those same layers.
    boolean cargo = kind.equals("tranwire");
    if (!cargo && !kind.equals("grpwire") && !kind.equals("wirefram")) { wireFallback192(classic); return; }
    int box = classic.getWidth(), at = 6 + unitId * 8;
    if ((box != 32 && box != 64) || classic.getHeight() != box) { wireFallback192(classic); return; }
    if (at + 8 > grp.length) { wireFallback192(classic); return; }
    int ox = grp[at] & 255, oy = grp[at + 1] & 255;
    int width = grp[at + 2] & 255, height = grp[at + 3] & 255;
    long baseLong = u32(grp, at + 4);
    if (baseLong + height * 2 > grp.length || ox + width > box || oy + height > box) { wireFallback192(classic); return; }
    int base = (int)baseLong;
    int[] original = sameSource165 ? prior.scratch : new int[box * box];
    classic.getPixels(original, 0, box, 0, 0, box, box);
    if (sameSource165 && Arrays.equals(prior.pixels, original) && replacements.get(classic) != null) {
      prior.generation = generation; prior.dirty = false;
      return;
    }
    Bitmap atlas = group("hd2/unit/wirefram/wirefram.dds.grp", unitId);
    if (atlas == null) { wireFallback192(classic); return; }
    int[] indices = new int[box * box], colors = new int[256];
    try {
      for (int y = 0; y < height; y++) {
        int p = base + u16(grp, base + y * 2), x = 0;
        while (x < width) {
          if (p >= grp.length) { wireFallback192(classic); return; }
          int control = grp[p++] & 255;
          int n = (control & 128) != 0 ? control & 127 : (control & 64) != 0 ? control & 63 : control;
          if (n == 0 || x + n > width) { wireFallback192(classic); return; }
          if ((control & 128) != 0) { x += n; continue; }
          int repeat = -1;
          if ((control & 64) != 0) { if (p >= grp.length) { wireFallback192(classic); return; } repeat = grp[p++] & 255; }
          for (int i = 0; i < n; i++, x++) {
            if (repeat < 0 && p >= grp.length) { wireFallback192(classic); return; }
            int index = repeat < 0 ? grp[p++] & 255 : repeat;
            int pixel = (oy + y) * box + ox + x;
            indices[pixel] = index;
            if ((original[pixel] >>> 24) != 0) colors[index] = original[pixel];
          }
        }
      }
    } catch (IndexOutOfBoundsException invalid) { wireFallback192(classic); return; }
    int aw = atlas.getWidth(), ah = atlas.getHeight();
    // Some authored Carbot masks have six layers, others eight. Only the first
    // six carry body/shield coverage; both formats use 128-square layers.
    if (ah != 128 || (aw != 768 && aw != 1024)) { wireFallback192(classic); return; }
    boolean organic = false;
    for (int index : indices) if (index >= 216 && index <= 219) { organic = true; break; }
    if (cargo) {
      // A map may replace a passenger's native silhouette. Keep its custom art.
      for (int i = 0; i < indices.length; ++i)
        if (indices[i] == 0 && (original[i] >>> 24) != 0) { wireFallback192(classic); return; }
    }
    if (kind.equals("grpwire") || cargo) {
      // Unusual/EUD silhouettes may not expose every damage band. Keep their
      // actual native picture rather than inventing a health color.
      for (int i = 0; i < 4; i++) if (colors[(organic ? 216 : 208) + i] == 0) { wireFallback192(classic); return; }
    }
    int output = 128;
    int[] source = new int[aw * ah]; atlas.getPixels(source, 0, aw, 0, 0, aw, ah);
    Bitmap hd = replacements.get(classic);
    if (hd == null || hd.getWidth() != output || hd.getHeight() != output)
      hd = Bitmap.createBitmap(output, output, Bitmap.Config.ARGB_8888);
    int[] result = new int[output * output];
    int[] map = {organic ? 216 : 208, organic ? 217 : 209, organic ? 218 : 210, organic ? 219 : 211, 192, 193};
    int w = 128;
    for (int layer = 0; layer < map.length; layer++) {
      int tint = colors[map[layer]];
      if (tint == 0) continue;
      for (int y = 0; y < ah; y++) for (int x = 0; x < w; x++) {
        int pixel = source[y * aw + layer * w + x];
        int alpha = pixel >>> 24;
        if (alpha == 0) continue;
        // Segment files are white coverage masks; retain their antialiasing.
        int shade = Math.max((pixel >>> 16) & 255, Math.max((pixel >>> 8) & 255, pixel & 255));
        int color = (tint & 0xffffff) | ((alpha * shade + 127) / 255 << 24);
        int dst = y * w + x;
        result[dst] = over(result[dst], color);
      }
    }
    WireState state = new WireState(unitId, kind, grp, original, generation);
    if (cargo) {
      state.cargoBounds = visibleBounds(result, output);
      if (state.cargoBounds.isEmpty()) { wireFallback192(classic); return; }
    }
    hd.setPixels(result, 0, output, 0, 0, output, output);
    register(classic, hd);
    wireStates.put(classic, state);
  }

  private static Rect visibleBounds(int[] pixels, int stride) {
    int left = stride, top = pixels.length / stride, right = 0, bottom = 0;
    for (int y = 0; y < pixels.length / stride; ++y) {
      for (int x = 0; x < stride; ++x) {
        if ((pixels[y * stride + x] >>> 24) == 0) continue;
        left = Math.min(left, x); right = Math.max(right, x + 1);
        top = Math.min(top, y); bottom = y + 1;
      }
    }
    return new Rect(left, top, right, bottom);
  }

  static void drawPassenger(Canvas c, Bitmap classic, byte[] grp, int id, RectF slot,
      boolean mapCanEditArt, int[] scratch, Paint paint) {
    Bitmap hd = replacement(classic);
    WireState state = wireStates.get(classic);
    Rect bounds;
    int at = 6 + 8 * id;
    if (hd != null && state != null && state.cargoBounds != null) {
      bounds = state.cargoBounds;
    } else if (!mapCanEditArt && grp != null && id >= 0 && grp.length >= 6
        && id < u16(grp, 0) && at + 8 <= grp.length) {
      int x = grp[at] & 255, y = grp[at + 1] & 255;
      bounds = new Rect(x, y, Math.min(classic.getWidth(), x + (grp[at + 2] & 255)),
          Math.min(classic.getHeight(), y + (grp[at + 3] & 255)));
    } else {
      classic.getPixels(scratch, 0, classic.getWidth(), 0, 0, classic.getWidth(), classic.getHeight());
      bounds = visibleBounds(scratch, classic.getWidth());
    }
    int w = bounds.width(), h = bounds.height();
    if (w <= 0 || h <= 0) return;
    float scale = Math.min((slot.width() - 4) / w, (slot.height() - 4) / h);
    if (hd == null) scale = Math.min(1, scale);
    if (scale <= 0) return;
    float x = slot.centerX() - w * scale / 2, y = slot.centerY() - h * scale / 2;
    c.drawBitmap(hd == null ? classic : hd, bounds, new RectF(x, y, x + w * scale, y + h * scale), paint);
  }

  private static void wireFallback192(Bitmap classic) {
    if (classic == null) return;
    replacements.remove(classic);
    wireStates.remove(classic);
  }

  private static int over(int background, int foreground) {
    int a = foreground >>> 24, b = background >>> 24;
    int outAlpha = a + (b * (255 - a) + 127) / 255;
    if (outAlpha == 0) return 0;
    int result = outAlpha << 24;
    for (int shift : new int[]{16, 8, 0}) {
      int weighted = ((foreground >>> shift) & 255) * a * 255 + ((background >>> shift) & 255) * b * (255 - a);
      result |= (weighted + outAlpha * 127) / (outAlpha * 255) << shift;
    }
    return result;
  }

  static void groupSource(String name, byte[] bytes) {
    if (!enabled() || bytes == null) return;
    String n = NativeArt.normal(name), target = null;
    if (n.startsWith("glue/") || n.equals("game/icons.grp")) target = "hd2/" + n.replace(".grp", ".dds.grp");
    else if (n.matches("dlgs/(zerg|terran|protoss)\\.grp")) target = "hd2/game/consoles/" + n.substring(5).replace(".grp", "/dlg.dds.grp");
    else if (n.matches("unit/cmdbtns/[ztp]cmdbtns\\.grp")) {
      char letter = n.charAt(13);
      target = "hd2/game/consoles/" + (letter == 'z' ? "zerg" : letter == 't' ? "terran" : "protoss") + "/cmdbtns.dds.grp";
    }
    if (target != null && file(target) != null) groupSources.put(bytes, target);
  }

  static Bitmap groupBitmap(byte[] bytes, int id, Bitmap classic) {
    String path = groupSources.get(bytes);
    return path == null ? classic : decorateGroup(classic, path, id, 0);
  }

  static Canvas panelCanvas(Bitmap logical) {
    if (!enabled()) return new Canvas(logical);
    Bitmap hd = Bitmap.createBitmap(logical.getWidth() * 2, logical.getHeight() * 2, Bitmap.Config.ARGB_8888);
    register(logical, hd);
    Canvas canvas = new Canvas(hd); canvas.scale(2, 2); return canvas;
  }

  static void finishPanel(Bitmap logical) {
    Bitmap hd = replacements.get(logical);
    if (hd != null) new Canvas(logical).drawBitmap(hd, null,
        new RectF(0, 0, logical.getWidth(), logical.getHeight()), NativeArt.PIXELS);
  }

  static Bitmap group(String canonicalPath, int id) { return texture(canonicalPath, id); }

  static Bitmap decorateGroup(Bitmap classic, String path, int id, int color) {
    if (classic == null) return null;
    Bitmap hd = group(path, id);
    if (hd == null) return classic;
    if (color != 0) {
      int w = hd.getWidth(), h = hd.getHeight(), peak = 1;
      int[] pixels = new int[w * h]; hd.getPixels(pixels, 0, w, 0, 0, w, h);
      for (int pixel : pixels) if ((pixel >>> 24) > 128)
        peak = Math.max(peak, Math.max((pixel >>> 16) & 255, Math.max((pixel >>> 8) & 255, pixel & 255)));
      // Several command glyphs use mid-gray as their brightest authored shade.
      // Normalize that shade before applying the selected classic command ramp.
      for (int i = 0; i < pixels.length; i++) {
        int pixel = pixels[i], value = Math.max((pixel >>> 16) & 255, Math.max((pixel >>> 8) & 255, pixel & 255));
        value = Math.min(255, value * 255 / peak);
        pixels[i] = pixel & 0xff000000 | ((color >>> 16) & 255) * value / 255 << 16
            | ((color >>> 8) & 255) * value / 255 << 8 | (color & 255) * value / 255;
      }
      hd = Bitmap.createBitmap(pixels, w, h, Bitmap.Config.ARGB_8888);
    }
    register(classic, hd);
    return classic;
  }

  private static synchronized Bitmap texture(String path, int frame) {
    if (!enabled() || cacheLimit == 0) return null;
    if (consoleSkin != null && path.startsWith(ConsoleSkin211.ROOT)) {
      int slash = path.indexOf('/', ConsoleSkin211.ROOT.length());
      if (slash > 0) {
        String replacement = ConsoleSkin211.ROOT + consoleSkin.id + path.substring(slash);
        if (file(replacement) != null) path = replacement;
      }
    }
    String key = path + ':' + frame;
    if (textures.containsKey(key)) { ++cacheHits136; return textures.get(key); }
    ++cacheMisses136;
    if (missing.contains(key)) return null;
    File f = file(path);
    if (f == null) {
      LaunchTiming205.count("HD menu assets", "Missing texture lookups", 1);
      missing.add(key);
      return null;
    }
    try {
      byte[] bytes;
      try (LaunchTiming205.Span ignored = LaunchTiming205.span("HD menu assets", "Read DDS or group frame");
           RandomAccessFile input = new RandomAccessFile(f, "r")) {
        long offset = 0, length = input.length();
        if (frame >= 0) {
          long[] index = groups.get(path);
          if (index == null) {
            if (length < 8 || length > (128L << 20)) throw new IOException("Invalid DDS group size");
            byte[] header = new byte[8]; input.readFully(header);
            int count = u16(header, 4);
            if (count < 1 || count > 4096 || header[7] != 16 || u32(header, 0) != length)
              throw new IOException("Invalid DDS group header");
            index = new long[count * 2];
            long at = 8;
            byte[] descriptor = new byte[12];
            for (int i = 0; i < count; i++) {
              if (at + 12 > length) throw new IOException("Truncated DDS group");
              input.seek(at); input.readFully(descriptor);
              long size = u32(descriptor, 8);
              if (size < 128 || size > (64L << 20) || at + 12 + size > length)
                throw new IOException("Invalid DDS group frame");
              index[i * 2] = at + 12; index[i * 2 + 1] = size;
              at += 12 + size;
            }
            if (at != length) throw new IOException("Invalid DDS group extent");
            groups.put(path, index);
          }
          if (frame >= index.length / 2) return null;
          offset = index[frame * 2]; length = index[frame * 2 + 1];
        }
        if (length < 128 || length > (64L << 20)) throw new IOException("Invalid DDS texture size");
        bytes = new byte[(int)length]; input.seek(offset); input.readFully(bytes);
      }
      LaunchTiming205.count("HD menu assets", "DDS bytes read", bytes.length);
      Bitmap bitmap;
      try (LaunchTiming205.Span ignored = LaunchTiming205.span("HD menu assets", "Decode DDS textures")) {
        bitmap = decodeDds(bytes);
      }
      long used = bitmap.getAllocationByteCount();
      while (!textures.isEmpty() && textureBytes + used > cacheLimit) {
        Map.Entry<String, Bitmap> first = textures.entrySet().iterator().next();
        textureBytes -= first.getValue().getAllocationByteCount(); textures.remove(first.getKey()); ++cacheEvictions136;
      }
      if (used <= cacheLimit) { textures.put(key, bitmap); textureBytes += used; }
      return bitmap;
    } catch (IOException | IllegalArgumentException invalid) {
      LaunchTiming205.count("HD menu assets", "Unreadable texture fallbacks", 1);
      missing.add(key); return null;
    }
  }

  static int u16(byte[] b, int p) { return (b[p] & 255) | ((b[p + 1] & 255) << 8); }
  static long u32(byte[] b, int p) { return (u16(b, p) | ((long)u16(b, p + 2) << 16)); }

  private static int color565(int c) {
    int r = (c >>> 11) & 31, g = (c >>> 5) & 63, b = c & 31;
    return 0xff000000 | ((r * 255 + 15) / 31 << 16) | ((g * 255 + 31) / 63 << 8) | (b * 255 + 15) / 31;
  }

  private static int mix(int a, int b, int na, int nb, int divisor) {
    return 0xff000000 | ((((a >>> 16) & 255) * na + ((b >>> 16) & 255) * nb) / divisor << 16)
        | ((((a >>> 8) & 255) * na + ((b >>> 8) & 255) * nb) / divisor << 8)
        | ((a & 255) * na + (b & 255) * nb) / divisor;
  }

  private static int channel(long value, long mask, int fallback) {
    if (mask == 0) return fallback;
    int shift = Long.numberOfTrailingZeros(mask);
    long maximum = mask >>> shift;
    return (int)(((value & mask) >>> shift) * 255 / maximum);
  }

  /** Strict DDS subset used by imported HD2 UI: BC1/2/3 and 32-bit RGBA/BGRA. */
  static Bitmap decodeDds(byte[] bytes) throws IOException {
    if (bytes.length < 128 || u32(bytes, 0) != 0x20534444L || u32(bytes, 4) != 124 || u32(bytes, 76) != 32)
      throw new IOException("Invalid DDS header");
    int height = (int)u32(bytes, 12), width = (int)u32(bytes, 16);
    if (width < 1 || height < 1 || width > 8192 || height > 4096 || (long)width * height > 8L * 1024 * 1024)
      throw new IOException("Invalid DDS dimensions");
    int[] pixels = new int[width * height];
    long format = u32(bytes, 84);
    if ((u32(bytes, 80) & 4) == 0) {
      if (u32(bytes, 88) != 32 || 128L + (long)width * height * 4 > bytes.length)
        throw new IOException("Unsupported or truncated DDS pixels");
      long rm = u32(bytes, 92), gm = u32(bytes, 96), bm = u32(bytes, 100), am = u32(bytes, 104);
      for (int i = 0; i < pixels.length; i++) {
        long value = u32(bytes, 128 + i * 4);
        pixels[i] = channel(value, am, 255) << 24 | channel(value, rm, 0) << 16 | channel(value, gm, 0) << 8 | channel(value, bm, 0);
      }
    } else {
      boolean bc1 = format == 0x31545844L, bc2 = format == 0x33545844L, bc3 = format == 0x35545844L;
      if (!bc1 && !bc2 && !bc3) throw new IOException("Unsupported DDS compression");
      int blockSize = bc1 ? 8 : 16;
      if (128L + ((width + 3L) / 4) * ((height + 3L) / 4) * blockSize > bytes.length)
        throw new IOException("Truncated DDS blocks");
      int at = 128;
      int[] colors = new int[4], alpha = new int[8];
      for (int y = 0; y < height; y += 4) for (int x = 0; x < width; x += 4) {
        long alphaBits = 0;
        if (bc3) {
          alpha[0] = bytes[at] & 255; alpha[1] = bytes[at + 1] & 255;
          if (alpha[0] > alpha[1]) for (int i = 2; i < 8; i++) alpha[i] = ((8 - i) * alpha[0] + (i - 1) * alpha[1]) / 7;
          else {
            for (int i = 2; i < 6; i++) alpha[i] = ((6 - i) * alpha[0] + (i - 1) * alpha[1]) / 5;
            alpha[6] = 0; alpha[7] = 255;
          }
          for (int i = 0; i < 6; i++) alphaBits |= (long)(bytes[at + 2 + i] & 255) << (i * 8);
        } else if (bc2) for (int i = 0; i < 8; i++) alphaBits |= (long)(bytes[at + i] & 255) << (i * 8);
        int cp = at + (bc1 ? 0 : 8), c0 = u16(bytes, cp), c1 = u16(bytes, cp + 2);
        colors[0] = color565(c0); colors[1] = color565(c1);
        if (c0 > c1 || !bc1) { colors[2] = mix(colors[0], colors[1], 2, 1, 3); colors[3] = mix(colors[0], colors[1], 1, 2, 3); }
        else { colors[2] = mix(colors[0], colors[1], 1, 1, 2); colors[3] = 0; }
        long indices = u32(bytes, cp + 4);
        for (int row = 0; row < 4; row++) for (int col = 0; col < 4; col++) {
          int i = row * 4 + col, pixel = colors[(int)(indices >>> (2 * i)) & 3];
          if (bc3) pixel = pixel & 0xffffff | alpha[(int)(alphaBits >>> (3 * i)) & 7] << 24;
          if (bc2) pixel = pixel & 0xffffff | (int)((alphaBits >>> (4 * i)) & 15) * 17 << 24;
          if (x + col < width && y + row < height) pixels[(y + row) * width + x + col] = pixel;
        }
        at += blockSize;
      }
    }
    return Bitmap.createBitmap(pixels, width, height, Bitmap.Config.ARGB_8888);
  }

  private RemasteredArt() {}
}
