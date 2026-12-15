package org.openbw.androidtest;

import android.graphics.*;
import java.util.*;

/** Original glue screen artwork and time-based menu movement. */
final class NativeGlue implements AutoCloseable {
  private static final String MENU = "Main menu assets";
  final NativeArt art;
  final NativeArt.Dialog layout;
  final RemasteredMenu remastered;
  final NativeArt.PCX background, tint;
  final NativeArt.Font tiny, small, large, button, dialogue;
  private final NativeArt.Font mainButton;
  final String name;
  final String paletteName;
  final String recovery;
  final String artworkRecovery;
  private final boolean deferMainHover;
  final Map<Integer, NativeArt.PCX> panels = new HashMap<Integer, NativeArt.PCX>();
  final Set<Integer> scaledPanels = new HashSet<Integer>();
  String connectionPanelDiagnostics155 = "";

  static final class Layer {
    NativeArt.Widget widget;
    NativeArt.Anim spec;
    NativeArt.Movie movie;
    java.util.function.Supplier<NativeArt.Movie> loader;
    double hotTime;
    int fadeLevel;
    boolean wasHot;
    boolean startingHover153;

    boolean prepare() {
      if (loader != null) {
        try {
          movie = loader.get();
        } catch (RuntimeException unavailable) {
          // The optional movie can be absent or damaged in a partial import.
        } finally {
          loader = null;
        }
      }
      return movie != null;
    }
  }

  final List<Layer> layers = new ArrayList<Layer>();
  private final List<Layer> hdLayers = new ArrayList<Layer>();
  final Paint paint = new Paint();
  private final Paint scrollbarPaint = new Paint();
  final Map<String, Bitmap> selectors = new HashMap<String, Bitmap>();
  private final Bitmap campaignFrameLeft, campaignFrameRight;
  final Bitmap[] portraitMasks = new Bitmap[4], portraitFrames = new Bitmap[4], speakerFrames = new Bitmap[4];
  final Paint maskPaint = new Paint();
  static final int ENTER_MS = MenuMotion195.ENTER_MS, EXIT_MS = MenuMotion195.EXIT_MS;
  private static final ColorMatrixColorFilter DIM_CHARACTER = brightnessFilter(.25f);
  private static final ColorMatrixColorFilter DIM_TERRAN_START = brightnessFilter(.55f);

  private static ColorMatrixColorFilter brightnessFilter(float scale) {
    return new ColorMatrixColorFilter(new float[] {
        scale,0,0,0,0, 0,scale,0,0,0, 0,0,scale,0,0, 0,0,0,1,0});
  }

  double elapsed = 0, animationElapsed = 0;
  boolean slide;
  boolean exiting;
  boolean enterSoundPlayed;
  boolean selectedStart;
  private boolean presentedStartHot;
  int hot = -1;

  NativeGlue(NativeArt art, String bin, String pal, boolean slide) {
    this(art, bin, pal, slide, false);
  }

  NativeGlue(NativeArt art, String bin, String pal, boolean slide, boolean initialMenu) {
    this.art = art;
    deferMainHover = initialMenu && bin.equals("glumain");
    // A screen owns its decoded images; release the previous screen's cache.
    // HD replacements use weak classic-image keys and a bounded texture cache.
    art.clearImages();
    name = bin;
    this.slide = slide;
    try (LaunchTiming205.Span ignored = LaunchTiming205.span(MENU, "Read and parse Classic dialog BIN")) {
      layout = art.dialog(bin);
    }
    if (name.equals("gluload")) ReplayMenuLayout160.normalize(layout);
    remastered = new RemasteredMenu(bin);
    // Retail adds these two RECTs to its JSON layout; the older BIN has neither.
    // They carry the full top, side and bottom frame, independently of the
    // button assemblies already supplied by pBotL/pBotR.
    boolean campaignScreen = name.equals("glucmpgn") || name.equals("gluexpcmpgn");
    campaignFrameLeft = campaignScreen ? RemasteredArt.group("hd2/glue/palcs/backgndl.dds", -1) : null;
    campaignFrameRight = campaignScreen ? RemasteredArt.group("hd2/glue/palcs/backgndr.dds", -1) : null;
    NativeArt.PCX bg, colors;
    String issue = "", actualPalette = pal;
    try {
      bg = menuImage206(pal, true);
      colors = menuImage206(pal, false);
    } catch (RuntimeException missingPalette) {
      // Some classic installation-media variants provide the fonts but omit
      // palcs. Preserve the dialog/actions with the core archive's neutral UI.
      if (pal.equals("palnl")) throw missingPalette;
      issue = missingPalette.getMessage();
      actualPalette = "palnl";
      LaunchTiming205.note(MENU, "Original neutral palette fallback");
      bg = menuImage206(actualPalette, true);
      colors = menuImage206(actualPalette, false);
    }
    paletteName = actualPalette;
    artworkRecovery = issue;
    background = bg;
    tint = colors;
    try (LaunchTiming205.Span ignored = LaunchTiming205.span(MENU, "Build menu font faces")) {
      small = art.font("10", tint, background.palette, 1).presentation(false);
      tiny = art.font("8", tint, background.palette, 1).presentation(false);
      // RC_BIGTEXT uses the ordinary16px face; RC_BIGGERTEXT/16x below is
      // the extended button face. Keeping those roles distinct fits the authored
      // Objectives header without reducing the text height.
      large = art.font("16", tint, background.palette, 1).presentation(false);
      dialogue = art.font("14", tint, background.palette, 1).presentation(false);
      NativeArt.Font alt;
      try {
        alt = art.font("16x", tint, background.palette, 1).presentation(true);
      } catch (Exception e) {
        alt = large;
      }
      button = alt;
      mainButton = name.equals("glumain") && RemasteredArt.enabled()
          ? art.font("14", tint, background.palette, 1).presentation(true) : button;
    }
    List<String> fallbackFonts = new ArrayList<String>();
    if (tiny.fallback) fallbackFonts.add("8");
    if (small.fallback) fallbackFonts.add("10");
    if (dialogue.fallback) fallbackFonts.add("14");
    if (large.fallback) fallbackFonts.add("16");
    if (button.fallback) fallbackFonts.add("16x");
    if (!fallbackFonts.isEmpty()) issue += (issue.isEmpty() ? "" : "\n")
        + "Original fonts unavailable: " + String.join(", ", fallbackFonts)
        + ". Styled Android font with menu palette shading is in use.";
    if (tiny.substitute != null || small.substitute != null || dialogue.substitute != null
        || large.substitute != null || button.substitute != null)
      issue += (issue.isEmpty() ? "" : "\n")
          + "Available original font sizes are reused for missing sizes. See Font choices below.";
    recovery = issue;
    int glass = 138;
    // glumain only consults teffect for static panels with the glass flag.
    // The standard menu has none. Imported layouts can still request it.
    if (!name.equals("glumain") || hasGlassPanel206(layout)) {
      try (LaunchTiming205.Span ignored = LaunchTiming205.span(MENU, "Read panel effects palette")) {
        glass = art.pcx("glue/" + paletteName + "/teffect.pcx", false, -1).pixels[1] & 255;
      } catch (RuntimeException unavailable) { /* Use the original default glass index. */ }
    } else {
      LaunchTiming205.note(MENU, "Panel effects palette skipped; no glass panels");
    }
    boolean hdOptionsDock = name.equals("glumain") && RemasteredArt.enabled()
        && layout.get(5) != null && layout.get(8) != null && layout.get(9) != null;
    for (NativeArt.Widget w : layout.widgets) {
      if (w.type == 5 && ((w.flags & 8) != 0 || name.startsWith("glurdy") && w.id == 65523))
        try {
          panels.put(
              w.id, art.pcx(NativeArt.normal(w.text), true, (w.flags & 0x40000) != 0 ? glass : -1));
        } catch (Exception ignored) {
          // Core-only installs may lack the CD's custom-game panels. Keep the
          // original multiplayer frames until the optional interface import is present.
          if(name.equals("glucustm")&&(w.id==1||w.id==2||w.id==19))try {
            NativeArt.PCX original=art.pcx(w.id==2?"glue/chatroom/pjoin.pcx":"glue/chatroom/plist.pcx",true,glass);
            // Resize from the original at draw time so toggling smoothing also
            // updates an already open custom-game screen.
            panels.put(w.id,original);scaledPanels.add(w.id);
          }catch(Exception missing){}
        }
      NativeArt.PCX panel = panels.get(w.id);
      String panelPath = remastered.panelPath140(w.id);
      if (panel != null && panelPath != null) {
        Bitmap replacement = RemasteredArt.group(panelPath, -1);
        if (replacement != null) RemasteredArt.register(panel.image, replacement);
      }
      // The HD Options dock removes this decoration. Avoid opening the editor movie just to close it.
      if (hdOptionsDock && w.id == 5) continue;
      List<NativeArt.Anim> animations = layout.animations(w);
      if (!name.startsWith("glurdy")) {
        Collections.reverse(animations);
        Collections.sort(animations, (a, b) -> Integer.compare(a.flags & 8, b.flags & 8));
      }
      for (NativeArt.Anim a : animations) {
        addMovie(w, a, () -> {
          try (LaunchTiming205.Span ignored = LaunchTiming205.span(MENU, animationStage206(a.name))) {
            byte[] b = art.read(a.name);
            RemasteredMenu.Animation presentation=remastered.animation(w.id,a);
            java.io.File original = b == null ? ClassicMovies140.file(a.name) : null;
            if (b == null && original == null && presentation == null) return null;
            NativeArt.Movie movie = b != null ? new NativeArt.Movie(b,a.name)
                : original != null ? new NativeArt.Movie(original,a.name)
                : new NativeArt.Movie(presentation.path,Math.round(presentation.bounds[2]),Math.round(presentation.bounds[3]));
            if(presentation!=null)movie.menuGeometry(presentation.path,presentation.bounds);
            return movie;
          }
        });
      }
    }
    maskPaint.setXfermode(new PorterDuffXfermode(PorterDuff.Mode.DST_IN));
    if (name.startsWith("glurdy")) {
      // The replay artwork is one assembly. Its full PCX (including the support)
      // uses the same slide transform as its caption and button animation.
      String letter = name.substring(name.length() - 1), prefix = "glue/ready" + letter + "/";
      for (int i = 0; i < 4; i++) try {
        NativeArt.Widget w = layout.get(15 + i), border = layout.get(9 + i);
        NativeArt.PCX panel = panels.get(9 + i);
        if (w != null && panel != null) {
          int[] pixels = new int[w.w * w.h];
          for (int y = 0; y < w.h; y++) for (int x = 0; x < w.w; x++) {
            int px = w.x + x - border.x, py = w.y + y - border.y;
            if (px >= 0 && py >= 0 && px < panel.width && py < panel.height
                && (panel.pixels[py * panel.stride + px] & 255) == glass) pixels[y * w.w + x] = Color.WHITE;
          }
          portraitMasks[i] = Bitmap.createBitmap(pixels, w.w, w.h, Bitmap.Config.ARGB_8888);
        }
        portraitFrames[i] = art.pcx(prefix + letter + "frame" + (i + 1) + ".pcx", true, -1).image;
        speakerFrames[i] = art.pcx(prefix + letter + "frameh" + (i + 1) + ".pcx", true, -1).image;
      } catch (Exception ignored) {}
      if (name.equals("glurdyt")) {
        Layer base = null;
        boolean hasSelected = false;
        for (Layer l : layers) {
          if (l.spec.name.endsWith("/start.smk")) base = l;
          if (l.spec.name.endsWith("/starton.smk")) hasSelected = true;
        }
        byte[] bytes = art.read(prefix + "starton.smk");
        java.io.File original = bytes == null ? ClassicMovies140.file(prefix + "starton.smk") : null;
        // Cartooned authors one colored planet with FLC_FADED hover lighting.
        // Its starton movie is transparent, not the Remastered green outline.
        // Keep the same playhead and retain the original fallback when no HD
        // planet is available in a partial import.
        boolean carbotPlanet = RemasteredArt.carbot141() && base != null && base.movie.hasHdMovie();
        if (carbotPlanet) for (Iterator<Layer> i = layers.iterator(); i.hasNext();) {
          Layer layer = i.next();
          if (layer.widget.id == base.widget.id && layer.spec.name.endsWith("/starton.smk")) {
            layer.movie.close(); i.remove();
          }
        }
        if (!carbotPlanet && !hasSelected && base != null && (bytes != null || original != null)) {
          Layer selected = new Layer(); selected.widget = base.widget;
          selected.spec = new NativeArt.Anim(); selected.spec.flags = 12;
          selected.spec.name = prefix + "starton.smk";
          selected.movie = bytes != null ? new NativeArt.Movie(bytes,selected.spec.name)
              : new NativeArt.Movie(original,selected.spec.name);
          RemasteredMenu.Animation presentation=remastered.animation(selected.widget.id,selected.spec);
          if(presentation!=null)selected.movie.menuGeometry(presentation.path,presentation.bounds);
          selected.spec.x = base.spec.x + (base.movie.bitmap.getWidth() - selected.movie.bitmap.getWidth()) / 2;
          selected.spec.y = base.spec.y + base.movie.bitmap.getHeight() - selected.movie.bitmap.getHeight();
          layers.add(selected);
        }
      }
      // Projector hardware belongs underneath its planet/crystal, including
      // the first frame of a hover transition.
      Collections.sort(layers, (a, b) -> Integer.compare(projector(a) ? 0 : 1, projector(b) ? 0 : 1));
    }
    hdLayers.addAll(layers);
    // The original Zerg hover replaces its idle movie, so its BIN lists the
    // hover first. HD hover is transparent steam: paint it above the crystal.
    // Keep the original order available for Classic mode and missing HD art.
    if (name.equals("glurdyz")) Collections.sort(hdLayers, (a, b) -> Integer.compare(
        a.spec.name.endsWith("/starton.smk") && a.movie.hasHdMovie() ? 1 : 0,
        b.spec.name.endsWith("/starton.smk") && b.movie.hasHdMovie() ? 1 : 0));
    mainMenuControls140();
    if (deferMainHover && LaunchTiming205.current() != null) {
      int deferred = 0, asynchronous = 0, smacker = 0;
      for (Layer layer : layers) {
        if (layer.loader != null) deferred++;
        else if (layer.movie != null && layer.movie.hasAsyncMenuMovie140()) asynchronous++;
        else if (layer.movie != null) smacker++;
      }
      LaunchTiming205.count(MENU, "Panel bitmaps", panels.size());
      LaunchTiming205.count(MENU, "Hover clips deferred until first use", deferred);
      LaunchTiming205.count(MENU, "Visible Smacker clips", smacker);
      LaunchTiming205.count(MENU, "Visible WebM clips (frames decoded asynchronously)", asynchronous);
      LaunchTiming205.count(MENU, "System fallback font faces", fallbackFonts.size());
      LaunchTiming205.note(MENU, hdOptionsDock ? "HD Options dock; Classic editor clips skipped"
          : "Original control layout");
    }
  }

  private static String animationStage206(String path) {
    switch (path) {
      case "glue/mainmenu/single.smk": return "Load Single Player animation";
      case "glue/mainmenu/multi.smk": return "Load Multiplayer animation";
      case "glue/mainmenu/editor.smk": return "Load App Options animation";
      case "glue/mainmenu/exit.smk": return "Load Exit animation";
      default: return "Load other menu animations";
    }
  }

  private static boolean hasGlassPanel206(NativeArt.Dialog layout) {
    for (NativeArt.Widget widget : layout.widgets) {
      if (widget.type == 5 && (widget.flags & 0x40008) == 0x40008) return true;
    }
    return false;
  }

  private NativeArt.PCX menuImage206(String palette, boolean background) {
    String stage = background ? "Background PCX and optional HD replacement" : "Font tint PCX";
    try (LaunchTiming205.Span ignored = LaunchTiming205.span(MENU, stage)) {
      return art.pcx("glue/" + palette + (background ? "/backgnd.pcx" : "/tfont.pcx"), false, -1);
    }
  }

  private void addMovie(NativeArt.Widget widget, NativeArt.Anim spec, java.util.function.Supplier<NativeArt.Movie> loader) {
    Layer layer = new Layer();
    layer.widget = widget;
    layer.spec = spec;
    layer.loader = loader;
    // Keep original BIN paint order while opening hidden main-menu movies on first hover.
    if ((deferMainHover && (spec.flags & 8) != 0) || layer.prepare()) layers.add(layer);
  }

  private void mainMenuControls140() {
    if (!name.equals("glumain")) return;
    NativeArt.Widget options = layout.get(5), credits = layout.get(9), intro = layout.get(8);
    if (!RemasteredArt.enabled()) {
      // Retail moved Options to the left margin and removed the editor movie.
      // Its converted BIN still has that geometry in older imported packs.
      // Keep Classic's established App Options position without changing an
      // original animated editor control or the separate Remastered dock.
      if (options != null && options.x == 0 && options.y == 345 && options.smk == 0) {
        options.x = 375; options.y = 104; options.w = 225; options.h = 148;
        options.tx = 0; options.ty = 0; options.rw = 224; options.rh = 147;
        options.rx = 3; options.ry = 0; options.rx2 = 160; options.ry2 = 140;
        options.flags = 0x01106218; options.type = 14;
        classicEditorLayer147(options, "glue/mainmenu/editor.smk", 4, 0, 0);
        classicEditorLayer147(options, "glue/mainmenu/editoron.smk", 12, 21, 16);
      }
      return;
    }
    if (options == null || credits == null || intro == null) return;
    // The app's settings belong beside the other small menu actions. The
    // classic editor's large animated region is not an App Options decoration.
    for (Iterator<Layer> i = layers.iterator(); i.hasNext();) {
      Layer layer = i.next();
      if (layer.widget.id == 5) {
        hdLayers.remove(layer);
        if (layer.movie != null) layer.movie.close();
        i.remove();
      }
    }
    options.x = intro.x = credits.x;
    options.y = credits.y - 30; intro.y = credits.y - 60;
    options.w = intro.w = credits.w; options.h = intro.h = credits.h;
    options.tx = credits.tx; options.ty = credits.ty;
    options.rx = credits.rx; options.ry = credits.ry;
    options.rx2 = credits.rx2; options.ry2 = credits.ry2;
    options.rw = credits.rw; options.rh = credits.rh; options.flags = credits.flags;
  }

  private void classicEditorLayer147(NativeArt.Widget options, String path, int flags, int x, int y) {
    // Retail's text-only Options control dropped these references, but its SD
    // installation still contains both original editor movies. Use the original
    // BIN offsets and keep them Classic-only: the HD files are empty placeholders.
    NativeArt.Anim spec = new NativeArt.Anim();
    spec.name = path; spec.flags = flags; spec.x = x; spec.y = y;
    addMovie(options, spec, () -> {
      byte[] bytes = art.read(path);
      java.io.File original = bytes == null ? ClassicMovies140.file(path) : null;
      if (bytes == null && original == null) return null;
      return bytes != null ? new NativeArt.Movie(bytes) : new NativeArt.Movie(original, null);
    });
  }

  /** Replace decoded artwork without replaying menu transitions or hover clocks. */
  NativeGlue refreshGraphics141(NativeArt replacement) {
    NativeGlue refreshed = new NativeGlue(replacement, name, paletteName, slide);
    refreshed.elapsed = elapsed;
    refreshed.enterSoundPlayed = enterSoundPlayed;
    refreshed.animationElapsed = animationElapsed;
    refreshed.exiting = exiting;
    refreshed.selectedStart = selectedStart;
    refreshed.presentedStartHot = presentedStartHot;
    refreshed.hot = hot;
    refreshed.viewportSide = viewportSide;
    for (Layer next : refreshed.layers) for (Layer previous : layers) {
      if (next.widget.id == previous.widget.id && next.spec.name.equals(previous.spec.name)) {
        next.hotTime = previous.hotTime;
        next.fadeLevel = previous.fadeLevel;
        next.wasHot = previous.wasHot;
        next.startingHover153 = previous.startingHover153;
        break;
      }
    }
    return refreshed;
  }

  private static boolean projector(Layer l) {
    return l.spec.name.endsWith("/proj.smk") || l.spec.name.endsWith("/proloop.smk");
  }

  private double projectorIntro(Layer loop) {
    for (Layer l : layers)
      if (l.widget.id == loop.widget.id && l.spec.name.endsWith("/proj.smk"))
        return (double)l.movie.frames * l.movie.interval;
    return 0;
  }

  private float viewportSide;

  float slideDistance(NativeArt.Widget w) {
    if (!slide) return 0;
    if (name.equals("glucmpgn") || name.equals("gluexpcmpgn")) {
      if (w.id >= 6 && w.id <= 8) return 0;
      if (w.id == 5 || w.id == 11) w = layout.get(1);
      else if (w.id == 9 || w.id == 10) w = layout.get(3);
    } else if (name.equals("glucustm")) {
      if (w.id == 12) w = layout.get(4);
      else if (w.id == 13) w = layout.get(3);
      else if (w.id >= 20 && w.id <= 35) w = layout.get(19);
      else if (w.id == 7 || w.id == 8 || w.id == 10 || w.id == 11) w = layout.get(2);
      else if (w.type != 5) w = layout.get(1);
    } else if (name.equals("glulogin")) {
      if (w.id == 4) w = layout.get(3);
      else if (w.id == 5) w = layout.get(2);
      else if (w.id >= 6 && w.id <= 9) w = layout.get(1);
    } else if (name.startsWith("glurdy")) {
      if (w.id >= 15 && w.id <= 18) w = layout.get(w.id - 6);
      else if (w.id == 1 || w.id == 13) return 0; // Room drip and Start are fixed scenery.
      else if (w.id == 14) w = layout.get(7);
      else if (w.id == 20) w = layout.get(5);
      else if (w.id == 65526) w = layout.get(9);
      else if (w.id == 65525 || w.id == 65535) w = layout.get(6);
    }
    if (w == null) return 0;
    return w.x + w.w / 2 < 320 ? -(w.x + w.w) - viewportSide : 640 - w.x + viewportSide;
  }

  // A control and its backing panel travel as one assembly, including the
  // briefing button movies. Campaign selection and the lobby use side entrances.
  private NativeArt.Widget bottomPanel203(NativeArt.Widget w) {
    if (!slide) return null;
    int id = w.id;
    if (name.equals("glulogin") && (id == 2 || id == 5)) return layout.get(2);
    if (name.equals("glucustm") && (id == 3 || id == 13)) return layout.get(3);
    if (name.equals("gluconn") && (id == 3 || id == 10)) return layout.get(3);
    if (name.equals("glujoin") && (id == 3 || id == 14)) return layout.get(3);
    if (name.startsWith("glurdy")) {
      if (id == 5 || id == 20) return layout.get(5);
      if (id == 7 || id == 14) return layout.get(7);
    }
    if (name.equals("gluload")) {
      if (w.type == 5 && w.text != null && NativeArt.normal(w.text).endsWith("/pcancel.pcx")) return w;
      if (id == ReplayMenuLayout160.actionId(layout, false)) {
        for (NativeArt.Widget panel : layout.widgets)
          if (panel.type == 5 && panel.text != null && NativeArt.normal(panel.text).endsWith("/pcancel.pcx")) return panel;
        return w;
      }
    }
    return null;
  }

  float shift(NativeArt.Widget w) {
    return bottomPanel203(w) == null ? MenuMotion195.offset(slideDistance(w), elapsed, exiting) : 0;
  }

  float shiftY(NativeArt.Widget w) {
    NativeArt.Widget panel = bottomPanel203(w);
    return panel == null ? 0 : MenuMotion195.offset(480 - panel.y, elapsed, exiting);
  }

  int transitionDuration(boolean leaving) {
    return slide ? (leaving ? EXIT_MS : ENTER_MS) : 0;
  }

  boolean transitionDone() {
    return elapsed >= transitionDuration(exiting);
  }

  boolean campaignChoice(int id) {
    return (name.equals("glucmpgn") || name.equals("gluexpcmpgn")) && id >= 6 && id <= 8;
  }

  boolean labelVisible(int id) {
    NativeArt.Widget w = layout.get(id);
    // Campaign characters stay fixed while the lower controls slide. Their
    // zero slide distance must not reveal either the art or episode labels early.
    if (campaignChoice(id)) return w != null && !exiting && transitionDone();
    return w != null && ((!exiting && transitionDone()) || (slideDistance(w) == 0 && bottomPanel203(w) == null));
  }

  private boolean startAppearance(boolean requested) {
    if (!name.startsWith("glurdy")) return requested;
    Layer idle = null, hover = null;
    for (Layer layer : layers) if (layer.widget.id == 13) {
      if (layer.spec.name.endsWith("/start.smk")) idle = layer;
      if (layer.spec.name.endsWith("/starton.smk")) hover = layer;
    }
    // Protoss changes its glow strength on one continuous movie. Missing optional
    // HD variants retain their existing Classic fallback behavior.
    if (idle == null || hover == null || !idle.movie.hasAsyncMenuMovie140() || !hover.movie.hasAsyncMenuMovie140())
      return requested;
    if (requested != presentedStartHot) {
      Layer next = requested ? hover : idle;
      if (next.movie.prepareMenuHandoff(animationElapsed, (next.spec.flags & 4) != 0))
        presentedStartHot = requested;
    }
    return presentedStartHot;
  }

  static boolean drawRoomPanel199(Canvas canvas, NativeArt.Widget widget, float shift, Bitmap classic, boolean rightAnchor) {
    if(widget.type!=5) return false;
    int x,y,width,height;
    switch(widget.id) {
      case 1: x=0;y=0;width=364;height=356;break;
      case 2: x=400;y=0;width=240;height=333;break;
      case 3: x=472;y=356;width=168;height=91;break;
      case 4: x=436;y=336;width=204;height=71;break;
      default: return false;
    }
    float left=x+shift;
    // HD panels can contain artwork outside the controls. Keep their HD2
    // geometry and attachment edge; a missing replacement uses its Classic slot.
    if(RemasteredArt.enabled() && RemasteredArt.drawMenuPanel(canvas,classic,left,y,width,rightAnchor,NativeArt.PIXELS))return true;
    canvas.drawBitmap(classic,null,new RectF(left,y,left+width,y+height),NativeArt.PIXELS);
    return true;
  }

  void draw(Canvas c, double dt) { draw(c, dt, 640); }

  void draw(Canvas c, double dt, float viewportWidth) {
    viewportSide = RemasteredArt.enabled() ? Math.max(0, (viewportWidth - 640) / 2) : 0;
    elapsed += dt;
    long previousFadeTick = (long)(animationElapsed / 10);
    animationElapsed += dt;
    int fadeTicks = (int)Math.min(7, (long)(animationElapsed / 10) - previousFadeTick);
    RemasteredArt.drawBackdrop(c, background.image, viewportWidth, NativeArt.PIXELS);
    if (RemasteredArt.enabled() && campaignFrameLeft != null && campaignFrameRight != null) {
      // Anchor the intact corners to the viewport. The full-width backdrop
      // supplies the thin connecting top/bottom rails across the center gap.
      // No corner or control is horizontally stretched on widescreen devices.
      c.drawBitmap(campaignFrameLeft, null, new RectF(-viewportSide, 0, 320 - viewportSide, 480), NativeArt.PIXELS);
      c.drawBitmap(campaignFrameRight, null, new RectF(320 + viewportSide, 0, 640 + viewportSide, 480), NativeArt.PIXELS);
    }
    boolean startHot = startAppearance((hot == 13 && !exiting) || selectedStart);
    for (Layer l : RemasteredArt.enabled() ? hdLayers : layers) {
      if (campaignChoice(l.widget.id) && !labelVisible(l.widget.id)) continue;
      double layerElapsed = Math.max(0, animationElapsed - (slide && campaignChoice(l.widget.id) ? transitionDuration(false) : 0));
      boolean active = l.widget.id == 13 && name.startsWith("glurdy") ? startHot
          : (hot == l.widget.id && !exiting) || (selectedStart && l.widget.id == 13);
      l.fadeLevel = MenuMotion195.fade(l.fadeLevel, l.spec.flags, active, fadeTicks);
      boolean restartingHover = (l.spec.flags & 8) != 0
          && !(name.startsWith("glurdy") && l.widget.id == 13);
      if (active && !l.wasHot) {
        l.hotTime = 0;
        l.startingHover153 = restartingHover;
      }
      l.wasHot = active;
      if ((l.spec.flags & 8) != 0 && !active) {
        if (name.startsWith("glurdy") && l.spec.name.endsWith("/starton.smk")) l.movie.prepareMenuFrame();
        continue;
      }
      if (l.movie == null && !l.prepare()) continue;
      if (active && l.startingHover153) {
        // The asynchronous decoder can still hold the end of the previous
        // hover. Keep the idle art visible and pause this entrance clock until
        // its actual first picture arrives, including the first-ever hover.
        if (!l.movie.prepareMenuStart153((l.spec.flags & 4) != 0)) continue;
        l.startingHover153 = false;
      } else if (active) l.hotTime += dt;
      if (active && name.startsWith("glurdy") && l.spec.name.endsWith("/start.smk")) {
        boolean hasHover = false;
        for (Layer h : layers) if (h.widget.id == l.widget.id && h.spec.name.endsWith("/starton.smk"))
          hasHover = !h.movie.waitingForHdFrame();
        // The retail Zerg HD hover movie is a transparent glow overlay on the
        // idle movie's full canvas. Keep its animated room/crystal underneath.
        if (name.equals("glurdyz") && l.movie.hasHdMovie()) hasHover = false;
        if (hasHover) continue;
      }
      // Idle and hover pictures describe the same continuously moving Start
      // assembly. Pointer changes select its appearance, never its playhead.
      double time = name.startsWith("glurdy") && l.widget.id == 13
          ? layerElapsed : (l.spec.flags & 8) != 0 ? l.hotTime : layerElapsed;
      boolean loop = (l.spec.flags & 4) != 0;
      if (l.spec.name.endsWith("/proloop.smk")) {
        time -= projectorIntro(l);
        if (time < 0) continue;
        loop = true;
      } else if (l.spec.name.endsWith("/proj.smk")) {
        boolean hasLoop = false;
        for (Layer h : layers) if (h.widget.id == l.widget.id && h.spec.name.endsWith("/proloop.smk")) hasLoop = true;
        if (hasLoop && time >= (double)l.movie.frames * l.movie.interval) continue;
        loop = false;
      }
      boolean crystal = name.equals("glurdyp") && l.spec.name.endsWith("/glow.smk");
      // Characters retain their matte and silhouette. Only their authored idle
      // movie is darkened; the pedestal and hover art keep their own colors.
      boolean dimCharacter = campaignChoice(l.widget.id) && (l.spec.flags & 2) != 0 && !active;
      boolean dimStart = name.equals("glurdyt") && l.spec.name.endsWith("/start.smk")
          && !(RemasteredArt.carbot141() && l.movie.hasHdMovie());
      paint.setColorFilter(dimCharacter ? DIM_CHARACTER : dimStart ? DIM_TERRAN_START : null);
      // Campaign characters appear fully visible when the entry gate opens.
      // Preserve BIN fades for other menu movies.
      float alpha = crystal || campaignChoice(l.widget.id) ? 1 : l.fadeLevel / 100f;
      // This movie contains the room scenery as well as the glowing crystal.
      // Blend the intact frame with its matching backdrop; SCREEN doubled the
      // scenery and multiplying RGB made a dark rectangle on hover.
      if (crystal && !active) alpha *= .25f;
      paint.setAlpha(Math.round(255 * alpha));
      paint.setXfermode(null);
      c.save();
      c.translate(0, shiftY(l.widget));
      if (name.equals("glumain") && !l.movie.hasHdMovie()) {
        // Original menu movies belong to their own control. Converted SD
        // canvases must not spill a hover over adjacent controls or offscreen.
        c.clipRect(l.widget.x + shift(l.widget), l.widget.y,
            l.widget.x + shift(l.widget) + l.widget.w, l.widget.y + l.widget.h);
      }
      if (name.startsWith("glurdy")) {
        int parent = l.widget.id == 20 ? 5 : l.widget.id == 14 ? 7 : l.widget.id;
        NativeArt.Widget bounds = layout.get(parent);
        if (bounds != null && (parent == 5 || parent == 7))
          c.clipRect(bounds.x + shift(bounds), bounds.y,
              bounds.x + shift(bounds) + bounds.w, bounds.y + bounds.h);
      }
      l.movie.drawMenu(c,l.widget.x+shift(l.widget),l.widget.y,l.spec.x,l.spec.y,time,loop,paint);
      c.restore();
    }
    for (NativeArt.Widget w : layout.widgets) {
      NativeArt.PCX p = panels.get(w.id);
      if (p != null && !(name.startsWith("glurdy") && w.id == 65523)) {
        c.save();
        c.translate(0, shiftY(w));
        // RECT 11 is the connection panel in both original BINs and converted
        // layouts. Imported filenames and pixel resolutions are not its size.
        boolean connectionPanel = name.equals("gluconn") && w.type == 5 && w.id == 11;
        boolean logicalConnectionPanel = connectionPanel
            && (!RemasteredArt.enabled() || RemasteredArt.replacement(p.image) == null);
        if (connectionPanel) recordConnectionPanel155(c, w, p, logicalConnectionPanel);
        if (name.equals("glujoin") && drawRoomPanel199(c,w,shift(w),p.image,remastered.rightAnchor(w.id))) {
          c.restore();
          continue;
        }
        if (name.equals("gluload")) {
          RectF bounds = ReplayMenuLayout160.panel(w);
          if (bounds != null) {
            bounds.offset(shift(w), 0);
            // HD assemblies contain side scenery outside the Classic control
            // rectangle. Squeezing that scenery into the BIN rectangle moves
            // the frame away from its text and hit targets. Match other glue
            // menus: preserve the authored extent and its attachment edge.
            boolean listPanel=NativeArt.normal(w.text).endsWith("/plist.pcx");
            if(NativeArt.normal(w.text).endsWith("/pinfo.pcx")) {
              ReplayMenuLayout160.drawDetailsPanel163(c,p.image,bounds,remastered.rightAnchor(w.id));
            } else {
              boolean hd=RemasteredArt.enabled()&&RemasteredArt.drawMenuPanel(c,p.image,
                  bounds.left,bounds.top,bounds.width(),
                  listPanel||remastered.rightAnchor(w.id),NativeArt.PIXELS);
              if(!hd)c.drawBitmap(p.image,null,bounds,NativeArt.PIXELS);
            }
          } else RemasteredArt.draw(c, p.image, w.x + shift(w), w.y, NativeArt.PIXELS);
        } else if (logicalConnectionPanel) {
          float x = w.x + shift(w);
          // Explicit bounds also disable Android's implicit bitmap-density
          // scaling. Draw raw Classic art so an inactive HD cache cannot win.
          c.drawBitmap(p.image, null, new RectF(x, w.y, x + 340, w.y + 234), NativeArt.PIXELS);
        } else if (scaledPanels.contains(w.id))
          RemasteredArt.draw(c, p.image, null, new RectF(w.x + shift(w), w.y,
              w.x + shift(w) + w.w, w.y + w.h), NativeArt.PIXELS);
        else if (!RemasteredArt.drawMenuPanel(c,p.image,w.x+shift(w),w.y,remastered.anchorWidth(w.id,w.w),remastered.rightAnchor(w.id),NativeArt.PIXELS))
          RemasteredArt.draw(c, p.image, w.x + shift(w), w.y, NativeArt.PIXELS);
        c.restore();
      }
    }
  }

  private void recordConnectionPanel155(Canvas c, NativeArt.Widget w, NativeArt.PCX p, boolean logical) {
    if (!connectionPanelDiagnostics155.isEmpty()) return;
    Bitmap replacement = RemasteredArt.replacement(p.image);
    connectionPanelDiagnostics155 = "Connection panel: RECT " + w.id + "; asset=" + w.text
        + "; pixels=" + p.width + "x" + p.height
        + "; density=" + p.image.getDensity() + "/" + c.getDensity()
        + "; mode=" + (RemasteredArt.enabled() ? (RemasteredArt.carbot141() ? "Carbot" : "Remastered") : "Classic")
        + "; replacement=" + (replacement == null ? "none" : replacement.getWidth() + "x" + replacement.getHeight())
        + "; draw=" + (logical ? "Classic 340x234 explicit bounds" : "HD authored bounds") + "\n";
  }

  void drawTutorialButton(Canvas c) {
    NativeArt.Widget button=layout.get(65523);
    NativeArt.PCX background=panels.get(65523);
    if (button!=null && background!=null && labelVisible(19))
      RemasteredArt.draw(c,background.image,button.x+shift(button),button.y+shiftY(button),NativeArt.PIXELS);
  }

  void label(Canvas c, int id, String override, boolean enabled) {
    NativeArt.Widget w = layout.get(id);
    labelCaption(c,id,MenuLabels.forWidget(name,id,w,override),enabled);
  }

  /** Draw a resolved button caption without restoring an intentionally removed mnemonic. */
  void labelCaption(Canvas c, int id, String text, boolean enabled) {
    NativeArt.Widget w = layout.get(id);
    if (!labelVisible(id)) return;
    if (!enabled) text = NativeArt.clean(text);
    NativeArt.Font font = labelFont(w);
    int width = Math.max(1, (w.rw > 0 ? w.rw : w.w) - w.tx), height = Math.max(1, (w.rh > 0 ? w.rh : w.h) - w.ty);
    int align = (w.flags & 0x200000) != 0 ? 1 : (w.flags & 0x400000) != 0 ? 2 : 0;
    int layoutWidth = labelWidth(font, text, width, height);
    float y = labelTop153(w, text);
    c.save();
    c.translate(labelX(w, width) + shift(w), y + shiftY(w));
    c.scale(width / (float)layoutWidth, 1);
    font.draw(c, text, 0, 0, layoutWidth, align,
        enabled ? hot == id ? 4 : w.type == 14 ? 3 : 2 : 5, 0);
    c.restore();
  }

  float labelTop153(NativeArt.Widget w, String text) {
    NativeArt.Font font = labelFont(w);
    int width = Math.max(1, (w.rw > 0 ? w.rw : w.w) - w.tx);
    int height = Math.max(1, (w.rh > 0 ? w.rh : w.h) - w.ty);
    int textHeight = font.lines(text, labelWidth(font, text, width, height)).size() * font.height;
    float y = w.y + w.ty + ((w.flags & 0x4000000) != 0 ? height - textHeight
        : (w.flags & 0x2000000) != 0 ? (height - textHeight) / 2f : 0);
    if (RemasteredArt.enabled() && name.equals("gluexpcmpgn") && (w.id == 6 || w.id == 8)) y += 4;
    return y;
  }

  private int connectionBarHeight202 = -1;

  int connectionRowHeight202(NativeArt.Font font) {
    if (connectionBarHeight202 < 0) {
      // The transparent list still takes its minimum row height from dialog bar 77.
      byte[] sheet = art.read("glue/" + paletteName + "/dlg.grp");
      int frame = 77, at = 6 + 8 * frame;
      connectionBarHeight202 = sheet != null && sheet.length >= at + 8 && NativeArt.u16(sheet, 0) > frame
          ? sheet[at + 3] & 255 : 0;
    }
    return Math.max(1, Math.max(font.height - 3, connectionBarHeight202));
  }

  NativeArt.Font labelFont(NativeArt.Widget w) {
    if ((w.flags & 0x4000) != 0)
      return name.equals("glumain") && RemasteredArt.enabled() ? mainButton : button;
    return (w.flags & 0x800) != 0 || w.type == 14 ? large : (w.flags & 0x400) != 0 ? small : tiny;
  }

  float labelX(NativeArt.Widget w, int width) {
    if (w.id == 6 && name.equals("gluexpcmpgn") && RemasteredArt.enabled()) {
      // The Classic Protoss text box is offset from its HD pedestal. Center
      // on the authored pedestal without moving the character or hit target.
      for (Layer layer : layers) if (layer.widget.id == w.id && layer.spec.name.endsWith("/disk.smk")) {
        float center = layer.movie.menuCenterX();
        if (Float.isFinite(center)) return w.x + center - width / 2f;
      }
    }
    if (w.id == 13 && name.startsWith("glurdy") && RemasteredArt.enabled()) {
      String source = name.equals("glurdyp") ? "/glow.smk" : "/start.smk";
      for (Layer layer : layers) if (layer.widget.id == w.id && layer.spec.name.endsWith(source)) {
        float center = layer.movie.menuCenterX();
        if (Float.isFinite(center)) return w.x + center - width / 2f;
      }
    }
    return w.x + w.tx;
  }

  // Keep the complete translation in fixed classic button artwork. Only narrow
  // text that would otherwise wrap beyond the button; ordinary labels retain
  // the original bitmap font's exact metrics and explicit line breaks.
  static int labelWidth(NativeArt.Font font, String text, int width, int height) {
    if (font.lines(text,width).size()*font.height<=height) return width;
    int widest=width;
    for(String line:PortText.text(text).split("\n"))widest=Math.max(widest,font.measure(line));
    return widest;
  }

  void scrollbar(Canvas c,float x,float y,int height,float value) {
    // Integer rectangles keep the reference's stepped outline crisp at every
    // menu scale. The hollow controls leave the original artwork visible.
    int left=Math.round(x),top=Math.round(y),bottom=top+height;
    scrollbarPaint.setColor(0xffc00024);
    c.drawRect(left+1,top+17,left+2,bottom-16,scrollbarPaint);
    c.drawRect(left+14,top+17,left+15,bottom-16,scrollbarPaint);
    c.drawRect(left+1,top+17,left+15,top+18,scrollbarPaint);
    c.drawRect(left+1,bottom-17,left+15,bottom-16,scrollbarPaint);
    scrollbarPaint.setColor(0xffff0033);
    for(int row=0;row<13;row++) {
      int spread=row/2;
      c.drawRect(left+7-spread,top+1+row,left+9-spread,top+2+row,scrollbarPaint);
      c.drawRect(left+7+spread,top+1+row,left+9+spread,top+2+row,scrollbarPaint);
      c.drawRect(left+7-spread,bottom-2-row,left+9-spread,bottom-1-row,scrollbarPaint);
      c.drawRect(left+7+spread,bottom-2-row,left+9+spread,bottom-1-row,scrollbarPaint);
    }
    c.drawRect(left+1,top+13,left+15,top+14,scrollbarPaint);
    c.drawRect(left+1,bottom-14,left+15,bottom-13,scrollbarPaint);
    // Retain the input handlers' exact center/travel, including their wider
    // invisible grab targets; only the one-pixel red silhouette changes.
    int cy=Math.round(y+23+Math.max(0,Math.min(1,value))*(height-46));
    c.drawRect(left+5,cy-6,left+12,cy-5,scrollbarPaint);
    c.drawRect(left+5,cy+6,left+12,cy+7,scrollbarPaint);
    for(int row=-5;row<=5;row++) {
      int inset=Math.abs(row)==5?2:Math.abs(row)==4?1:0;
      c.drawRect(left+2+inset,cy+row,left+3+inset,cy+row+1,scrollbarPaint);
      c.drawRect(left+14-inset,cy+row,left+15-inset,cy+row+1,scrollbarPaint);
    }
  }

  Bitmap selectFrame(int width, int height) {
    String key = width + ":" + height + ":" + NativeArt.PIXELS.isFilterBitmap();
    if (selectors.containsKey(key)) return selectors.get(key);
    byte[] data = art.read("glue/palnl/dlg.grp");
    Bitmap result = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
    Canvas c = RemasteredArt.panelCanvas(result);
    Bitmap left = NativeArt.grp(data, 53, background.palette, true, false),
        middle = NativeArt.grp(data, 54, background.palette, true, false),
        right = NativeArt.grp(data, 55, background.palette, true, false),
        arrow = NativeArt.grp(data, 50, background.palette, true, false);
    if (middle != null) for (int x = 16; x < width - 16; x += 16) RemasteredArt.draw(c, middle, x, (height - 16) / 2f, NativeArt.PIXELS);
    if (left != null) RemasteredArt.draw(c, left, 0, (height - 16) / 2f, NativeArt.PIXELS);
    if (right != null) RemasteredArt.draw(c, right, width - 16, (height - 16) / 2f, NativeArt.PIXELS);
    if (arrow != null) RemasteredArt.draw(c, arrow, width - 16, (height - 7) / 2f, NativeArt.PIXELS);
    RemasteredArt.finishPanel(result);
    selectors.put(key, result);
    return result;
  }

  Bitmap panel(int width, int height, boolean button) {
    String key = "panel:" + width + ":" + height + ":" + button + ":" + NativeArt.PIXELS.isFilterBitmap();
    if (selectors.containsKey(key)) return selectors.get(key);
    Bitmap result = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
    Canvas c = RemasteredArt.panelCanvas(result);
    byte[] data = art.read("glue/" + paletteName + (button ? "/dlg.grp" : "/tile.grp"));
    Bitmap[] tiles = new Bitmap[button ? 3 : 9];
    for (int i = 0; i < tiles.length; i++) tiles[i] = NativeArt.grp(data, (button ? 103 : 0) + i, background.palette, button, false);
    int edgeX = Math.min(8, width / 2), edgeY = Math.min(8, height / 2);
    for (int row = 0; row < (button ? 1 : 3); row++) {
      int top = button || row == 0 ? 0 : row == 1 ? edgeY : height - edgeY;
      int bottom = button || row == 2 ? height : row == 0 ? edgeY : height - edgeY;
      for (int col = 0; col < 3; col++) {
        int left = col == 0 ? 0 : col == 1 ? edgeX : width - edgeX;
        int right = col == 2 ? width : col == 0 ? edgeX : width - edgeX;
        Bitmap tile = tiles[row * 3 + col];
        if (tile == null) continue;
        for (int y = top; y < bottom; y += button ? height : 8)
          for (int x = left; x < right; x += 8)
            RemasteredArt.draw(c, tile, null, new RectF(x, y, Math.min(right, x + 8),
                button ? bottom : Math.min(bottom, y + 8)), NativeArt.PIXELS);
      }
    }
    RemasteredArt.finishPanel(result);
    selectors.put(key, result);
    return result;
  }

  public void close() {
    for (Layer l : layers) if (l.movie != null) l.movie.close();
    layers.clear();
    hdLayers.clear();
  }
}
