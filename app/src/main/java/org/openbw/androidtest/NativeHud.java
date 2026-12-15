package org.openbw.androidtest;

import android.graphics.*;
import java.util.*;
import org.json.*;

final class NativeHud implements AutoCloseable {
  static final int WORLD_BOTTOM = 376;
  float resourceScale = 1, commandScale = 1, descriptionScale = 1;
  float resourceRightInset;
  boolean largeGroupIcons;
  final NativeArt art;
  NativeScenarioText scenarioText;
  final int race;
  final NativeArt.PCX console, tint, portraitOverlay, progressEmpty, progressFull;
  private final ProductionProgress152 productionProgress152 = new ProductionProgress152();
  final int[] palette;
  final NativeArt.Font small, tiny, large, errorShadow;
  final NativeArt.Font menuSmall, menuTiny, menuLarge;
  private Bitmap selectionCursor140;
  private Rect selectionCursorCrop140;
  private boolean selectionCursorChecked140, selectionCursorOwned140;
  private Bitmap consoleBitmap137;
  private final Paint consolePaint137 = new Paint();
  private int consoleWidth137 = -1;
  private boolean consoleExpanded137;
  boolean compactConsole137;
  final byte[] commandGrp, framesGrp, dialogGrp, portraitData;
  final String[] names, portraitNames;
  final StockText143 stockText143;
  final JSONObject maps;
  final NativeArt.Dialog production, commandLayout;
  final Map<String, Bitmap> icons = new HashMap<String, Bitmap>();
  final Map<Integer, Bitmap> frames = new HashMap<Integer, Bitmap>();
  final Map<String, Bitmap> panels = new HashMap<String, Bitmap>();
  final Bitmap[] resources = new Bitmap[3], supplyIcons = new Bitmap[3];
  final Bitmap[] dialogButtons = new Bitmap[5];
  final Bitmap[] diplomacyButtons153 = new Bitmap[3];
  int transmissionType = -1;
  boolean transmissionTalk = false;
  final List<Hit> hits = new ArrayList<Hit>();
  int page = 0;
  String previous = "";
  Bitmap wire;
  final Bitmap[] wireTiles = new Bitmap[12], cargoTiles = new Bitmap[8];
  private final int[] cargoPixels = new int[64 * 64];
  private final HudCache165.Rows cardRows165 = new HudCache165.Rows(),
      wireRows165 = new HudCache165.Rows(), detailRows165 = new HudCache165.Rows(),
      cargoRows165 = new HudCache165.Rows();
  private final HudCache165.Fields resourceFields165 = new HudCache165.Fields(),
      productionFields165 = new HudCache165.Fields();
  private final HudCache165.Tiles wireCache165 = new HudCache165.Tiles(12);
  private int cacheFrame165 = -1;
  private long cacheArtRevision165 = -1;
  private int cacheLifecycle165 = -1;

  void invalidateCpuCaches165() {
    wireCache165.clear();
    small.clearTextCaches165(); tiny.clearTextCaches165(); large.clearTextCaches165(); errorShadow.clearTextCaches165();
    cacheFrame165 = -1;
  }

  private void prepareCpuCaches165() {
    int frame = NativeBridge.value(8, 0);
    long revision = RemasteredArt.revision165();
    int lifecycle = NativeBridge.value(68, 0);
    if (frame < cacheFrame165 || revision != cacheArtRevision165 || lifecycle != cacheLifecycle165)
      invalidateCpuCaches165();
    cacheFrame165 = frame; cacheArtRevision165 = revision; cacheLifecycle165 = lifecycle;
  }

  private void prepareWire165(Bitmap bitmap, int index, String row, boolean dynamicArt) {
    // Native wires() includes type, stable ID, shield/damage bands and the stored
    // part randomizer. Rendering does not consume RNG. EUD can rewrite the GRP
    // and palette independently, so its wires deliberately keep the live path.
    if (dynamicArt || !wireCache165.matches(index, bitmap, row)) {
      NativeBridge.wire(bitmap, index);
      RemasteredArt.dirtyWire165(bitmap);
      wireCache165.remember(index, bitmap, row);
    }
  }
  final NativePortrait portrait;
  boolean paused;
  boolean readOnly159,showReadOnlyCommands159;
  boolean gridHotkeys;
  boolean diplomacyVisible151;
  RectF pressedCommand;
  RectF pressedButton;
  float extra;
  RectF minimap = new RectF();
  final RectF resourceBounds113 = new RectF();
  final Bitmap minimapBitmap = Bitmap.createBitmap(128, 128, Bitmap.Config.ARGB_8888);

  static final class Hit {
    RectF rect;
    String[] fields;
    int slot = -1;
    int cancel = -1;
    int selectUnit = -1;
    int centerUnit = -1;
    int unload = -1;
    boolean more = false;
    boolean terrainToggle = false;
    boolean diplomacy151 = false;
    boolean localCancel191 = false;
    String help;
  }

  NativeHud(NativeArt art, int race, JSONObject maps) {
    this(art, race, maps, null);
  }

  NativeHud(NativeArt art, int race, JSONObject maps, NativePortrait retainedPortrait) {
    this.art = art;
    consolePaint137.setFilterBitmap(true);
    // A screen owns its decoded images; release the previous screen's cache.
    // HD replacements use weak classic-image keys and a bounded texture cache.
    art.clearImages();
    this.race = race;
    this.maps = maps;
    String letter = new String[] {"z", "t", "p"}[race];
    console = art.pcx("game/" + letter + "console.pcx", true, -1);
    portraitOverlay = art.pcx("game/" + letter + "conover.pcx", true, -1);
    progressEmpty = art.pcx("game/" + letter + "pbrempt.pcx", false, -1);
    progressFull = art.pcx("game/" + letter + "pbrfull.pcx", true, -1);
    commandLayout = new NativeArt.Dialog(art.read("rez/statbtn" + letter + ".bin"));
    tint = art.pcx("unit/cmdbtns/ticon.pcx", false, -1);
    palette = console.palette.clone();
    String era =
        new String[] {
              "badlands", "platform", "install", "ashworld", "jungle", "desert", "ice", "twilight"
            }
            [NativeBridge.value(13, 0) & 7];
    byte[] wpe = art.read("tileset/" + era + ".wpe");
    if (wpe != null && wpe.length >= 1024)
      for (int i = 0; i < 256; i++)
        palette[i] = Color.rgb(wpe[i * 4] & 255, wpe[i * 4 + 1] & 255, wpe[i * 4 + 2] & 255);
    NativeArt.PCX colors = art.pcx("game/tfontgam.pcx", false, -1);
    small = art.font("10", colors, palette, 0).presentation(false);
    errorShadow = small.withShadedColor(0xff000000);
    tiny = art.font("8", colors, palette, 0).presentation(false);
    large = art.font("16", colors, palette, 1).presentation(false);
    // These fonts also own world messages, resources, timers and tooltips.
    // Presentation falls back to the original font when Classic is selected.
    menuSmall = small;
    menuTiny = tiny;
    menuLarge = large;
    commandGrp = art.read("unit/cmdbtns/cmdicons.grp");
    framesGrp = art.read("unit/cmdbtns/" + letter + "cmdbtns.grp");
    dialogGrp = art.read("dlgs/" + new String[] {"zerg", "terran", "protoss"}[race] + ".grp");
    for (int i = 0; i < 5; i++)
      dialogButtons[i] = RemasteredArt.decorateGroup(NativeArt.grp(dialogGrp, i, palette, true, false), "hd2/game/consoles/" + new String[]{"zerg","terran","protoss"}[race] + "/dlg.dds.grp", i, 0);
    loadDiplomacyButtons153();
    production = new NativeArt.Dialog(art.read("rez/statdata.bin"));
    names = NativeArt.tbl(art.read("rez/stat_txt.tbl"));
    stockText143 = new StockText143(names);
    portraitData = art.read("arr/portdata.dat");
    portraitNames = NativeArt.tbl(art.read("arr/portdata.tbl"));
    portrait = retainedPortrait != null ? retainedPortrait
        : new NativePortrait(art, portraitData, portraitNames, NativeBridge.value(45, race));
    if (retainedPortrait != null) portrait.refreshGraphics(art);
    byte[] grp = art.read("game/icons.grp");
    int[] ids = {0, 1 + race, 4 + race};
    for (int i = 0; i < 3; i++) {
      resources[i] = RemasteredArt.decorateGroup(NativeArt.grp(grp, ids[i], palette, true, false), "hd2/game/icons.dds.grp", ids[i], 0);
      supplyIcons[i] = RemasteredArt.decorateGroup(NativeArt.grp(grp, 4 + i, palette, true, false), "hd2/game/icons.dds.grp", 4 + i, 0);
    }
    // The original conover image owns the entire portrait rim. Clearing just
    // one palette index leaves stale console pixels over the moving portrait.
    int[] px = new int[60 * 56];
    console.image.getPixels(px, 0, 60, 413, 410, 60, 56);
    for (int y = 0; y < 56; y++)
      for (int x = 0; x < 60; x++)
        px[y * 60 + x] = 0;
    Bitmap mutable = console.image.copy(Bitmap.Config.ARGB_8888, true);
    mutable.setPixels(px, 0, 60, 413, 410, 60, 56);
    console.image = mutable;
    RemasteredArt.console(console, race);
  }

  static int number(String[] a, int i, int fallback) {
    try {
      return Integer.parseInt(a[i]);
    } catch (Exception e) {
      return fallback;
    }
  }

  Bitmap frame(int id) {
    if (!frames.containsKey(id))
      frames.put(id, RemasteredArt.decorateGroup(NativeArt.grp(framesGrp, id, palette, false, false), "hd2/game/consoles/" + new String[]{"zerg","terran","protoss"}[race] + "/cmdbtns.dds.grp", id, 0));
    return frames.get(id);
  }

  Bitmap icon(int id, int ramp) {
    if (id < 0) return null;
    String key = id + ":" + ramp;
    if (icons.containsKey(key)) return icons.get(key);
    int[] colors = tint.palette.clone();
    for (int i = 0; i < 16; i++) colors[i] = tint.palette[tint.pixels[ramp * 16 + i] & 255];
    Bitmap b = NativeArt.grp(commandGrp, id, colors, false, true);
    // The original ticon ramp retains enabled/disabled/selected command colors.
    int color = colors[1] | 0xff000000;
    RemasteredArt.decorateGroup(b, "hd2/unit/cmdicons/cmdicons.dds.grp", id, color);
    icons.put(key, b);
    return b;
  }

  void image(Canvas c, Bitmap b, float x, float y) {
    if (b != null) RemasteredArt.draw(c, b, x, y,
        RemasteredArt.replacement(b) != null ? consolePaint137 : NativeArt.PIXELS);
  }

  Bitmap panel(int width, int height, boolean button, boolean enabled) {
    String key = width + ":" + height + ":" + button + ":" + enabled + ":" + NativeArt.PIXELS.isFilterBitmap();
    Bitmap old = panels.get(key);
    if (old != null) return old;
    Bitmap bitmap = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
    Canvas canvas = RemasteredArt.panelCanvas(bitmap);
    if (button) {
      int start = enabled ? 115 : 112;
      Bitmap[] tiles = new Bitmap[3];
      for (int i = 0; i < 3; i++)
        tiles[i] = NativeArt.grp(dialogGrp, start + i, palette, true, false);
      float cap = Math.min(8, width / 2f);
      if (tiles[0] != null)
        RemasteredArt.draw(canvas, tiles[0], null, new RectF(0, 0, cap, height), NativeArt.PIXELS);
      for (float x = cap; x < width - cap; x += 8)
        if (tiles[1] != null)
          RemasteredArt.draw(canvas, tiles[1], null,
              new RectF(x, 0, Math.min(width - cap, x + 8), height), NativeArt.PIXELS);
      if (tiles[2] != null)
        RemasteredArt.draw(canvas, tiles[2], null, new RectF(width - cap, 0, width, height), NativeArt.PIXELS);
    } else {
      Paint glass = new Paint();
      glass.setColor(0xb01a2c72);
      canvas.drawRoundRect(new RectF(0, 0, width, height), 2, 2, glass);
      glass.setStyle(Paint.Style.STROKE);
      glass.setColor(0xb03d42b1);
      canvas.drawRoundRect(new RectF(.5f, .5f, width - .5f, height - .5f), 2, 2, glass);
    }
    RemasteredArt.finishPanel(bitmap);
    panels.put(key, bitmap);
    return bitmap;
  }

  private boolean prepareConsole137(int width) {
    if (!RemasteredArt.enabled() || RemasteredArt.replacement(console.image) == null) {
      releaseConsole137();
      return false;
    }
    if (consoleBitmap137 == null || consoleWidth137 != width || consoleExpanded137 != largeGroupIcons) {
      Bitmap next = RemasteredArt.console137(width, race, largeGroupIcons);
      releaseConsole137();
      consoleBitmap137 = next;
      consoleWidth137 = width; consoleExpanded137 = largeGroupIcons;
    }
    return consoleBitmap137 != null;
  }

  private void releaseConsole137() {
    // This composite belongs only to this HUD's render worker; shared imported
    // textures and the base console replacement remain owned by RemasteredArt.
    if (consoleBitmap137 != null) consoleBitmap137.recycle();
    consoleBitmap137 = null; consoleWidth137 = -1;
  }

  float infoOffset136(float fraction) {
    // The right-hand information column clears the thick Zerg side rim too.
    return extra * (compactConsole137 ? .5f : fraction)
        - (consoleBitmap137 != null && fraction > .5f ? 6 : 0);
  }

  RectF informationBounds137() {
    float shift = compactConsole137 ? extra / 2 : 0;
    return consoleBitmap137 != null
        ? new RectF(162 + shift, 388, 392 + (compactConsole137 ? shift : extra), 477)
        : new RectF(160, 388, 400 + extra, 478);
  }

  void draw(Canvas c, Bitmap world, int width, float zoom, double now) {
    prepareCpuCaches165();
    extra = width - 640;
    hits.clear();
    int type = NativeBridge.value(1, 0);
    String wiresText = NativeBridge.text(3);
    int identity = NativeBridge.value(40, 0);
    int readyType = NativeBridge.value(30, 0);
    int shownType = transmissionType >= 0 ? transmissionType : readyType >= 0 ? readyType : type;
    portrait.selection(transmissionType >= 0 ? -2 - transmissionType : readyType >= 0 ? -232 - readyType : identity);
    boolean talk = NativeBridge.value(12, 0) != 0;
    if (transmissionType >= 0)
      portrait.target(shownType, transmissionTalk, NativeBridge.value(223, shownType));
    else if (readyType >= 0) portrait.target(shownType,true,NativeBridge.value(63,shownType));
    else portrait.target(type, talk, NativeBridge.value(63, type));
    // Empty portraits must be black too: the console contains a transparent
    // video opening, so otherwise live terrain leaks through its corner pixels.
    boolean hdPortrait = RemasteredArt.replacement(console.image) != null;
    ConsoleSkin211 skin = hdPortrait ? RemasteredArt.consoleSkin : null;
    boolean cartoon = hdPortrait && skin == null && RemasteredArt.carbot141();
    float portraitX = (skin != null ? skin.videoLeft() / 2f : hdPortrait ? PortraitLayout134.videoLeft(race, cartoon) / 2f : 413) + extra;
    float portraitY = skin != null ? skin.videoTop() / 2f : hdPortrait ? PortraitLayout134.videoTop(cartoon) / 2f : 410;
    float portraitWidth = hdPortrait ? PortraitLayout134.VIDEO_WIDTH / 2f : 60;
    float portraitHeight = hdPortrait ? PortraitLayout134.videoHeight(cartoon) / 2f : 56;
    Paint backdrop = new Paint(); backdrop.setColor(Color.rgb(8,8,8));
    c.drawRect(portraitX, portraitY, portraitX + portraitWidth, portraitY + portraitHeight, backdrop);
    // The unit monitor runs on the presentation clock even while the match is paused.
    portrait.draw(c, portraitX, portraitY, portraitWidth, portraitHeight, now, false, false);
    boolean hdConsole137 = prepareConsole137(width);
    compactConsole137 = hdConsole137 && !largeGroupIcons;
    if (hdConsole137) c.drawBitmap(consoleBitmap137, null, new RectF(0, 0, width, 480), consolePaint137);
    else if (extra == 0) RemasteredArt.draw(c, console.image, 0, 0, NativeArt.PIXELS);
    else {
      RemasteredArt.draw(c, 
          console.image, new Rect(0, 300, 216, 480), new RectF(0, 300, 216, 480), NativeArt.PIXELS);
      // Match the mirrored extensions in the previous interface, without stretching
      // the console across the whole added width.
      for (float offset = 0; offset < extra; ) {
        float pair = Math.min(128, extra - offset), half = pair / 2;
        RemasteredArt.draw(c, console.image, new Rect(216, 300, 280, 480),
            new RectF(216 + offset, 300, 216 + offset + half, 480), NativeArt.PIXELS);
        c.save();
        c.translate(216 + offset + pair, 0);
        c.scale(-1, 1);
        RemasteredArt.draw(c, console.image, new Rect(216, 300, 280, 480),
            new RectF(0, 300, half, 480), NativeArt.PIXELS);
        c.restore();
        offset += pair;
      }
      RemasteredArt.draw(c, 
          console.image,
          new Rect(216, 300, 640, 480),
          new RectF(216 + extra, 300, 640 + extra, 480),
          NativeArt.PIXELS);
    }
    // The HD console already contains its correctly registered portrait rim.
    if (!hdPortrait) image(c, portraitOverlay.image, 413 + extra, 410);
    // Transmissions and ready announcements can show somebody other than the
    // selected unit. Only make the selected unit's own portrait a camera target.
    if (identity > 0 && transmissionType < 0 && readyType < 0) {
      Hit portraitTarget = portraitHit(identity, extra);
      if (hdPortrait) portraitTarget.rect = new RectF(portraitX, portraitY,
          portraitX + portraitWidth, portraitY + portraitHeight);
      hits.add(portraitTarget);
    }
    int mw = Math.max(1, NativeBridge.value(9, 0)),
        mh = Math.max(1, NativeBridge.value(10, 0));
    int largest = Math.max(mw, mh);
    float miniScale = largest == 96 ? 1f : largest == 192 ? .5f : 128f / largest;
    int miniWidth = Math.max(1, Math.round(mw * miniScale)),
        miniHeight = Math.max(1, Math.round(mh * miniScale));
    // The dedicated HUD raster and its hit rectangle keep native resolution,
    // independent of the zoomed world framebuffer.
    int miniLeft = 6 + (128 - miniWidth) / 2,
        miniTop = 347 + (128 - miniHeight) / 2;
    minimap.set(miniLeft, miniTop, miniLeft + miniWidth, miniTop + miniHeight);
    NativeBridge.minimap(minimapBitmap);
    RemasteredArt.draw(c, minimapBitmap, 6, 347, NativeArt.PIXELS);
    RectF menuBox = menuRect141(width);
    boolean menuDown = pressedButton != null && pressedButton.contains((menuBox.left + menuBox.right) / 2, 397);
    Bitmap menu = dialogButtons[menuDown ? 1 : 0];
    image(c, menu, menuBox.left, 387);
    small.draw(c, "MENU", menuBox.left, (menuDown ? 392 : 391) + (cartoon ? 2 : 0), 65, 1, menuDown ? 2 : 3, 0);
    Bitmap terrain = dialogButtons[NativeBridge.value(14, 0) != 0 ? 4 : 3];
    boolean terrainDown = pressedCommand != null && pressedCommand.contains(36, 333);
    image(c, terrain, 6, terrainDown ? 324 : 323);
    hits.add(terrainHit(NativeBridge.value(14, 0) != 0));
    drawDiplomacyButton153(c);
    drawResources(c, width);
    String card = NativeBridge.text(0), details = NativeBridge.text(4);
    cardRows165.read(card); wireRows165.read(wiresText); detailRows165.read(details);
    String[] lines = cardRows165.lines,
        title = cardRows165.fields[0], wires = wireRows165.lines;
    int count = wiresText.isEmpty() ? 0 : wires.length;
    String status = NativeBridge.text(2);
    String cargo = count == 1 && status.isEmpty() ? NativeBridge.text(14) : "";
    // Cargo owns the space below the carrying unit's name. Decide this before
    // drawing rank/effect/secondary rows so passengers never cover that text.
    boolean showingCargo158 = count == 1 && status.isEmpty() && !cargo.isEmpty();
    float info = 138, nameX = 240 + infoOffset136(.6f);
    float lifeRight157 = 0;
    if (count > 0) {
      int box = NativeBridge.value(6, 0);
      boolean dynamicArt165 = NativeBridge.value(41, 0) != 0;
      for (int i = 0; i < count; i++) {
        if (wireTiles[i] == null || wireTiles[i].getWidth() != box)
          wireTiles[i] = Bitmap.createBitmap(box, box, Bitmap.Config.ARGB_8888);
        wire = wireTiles[i];
        prepareWire165(wire, i, wires[i], dynamicArt165);
        String kind = box == 64 ? "wirefram" : "grpwire";
        RemasteredArt.wire(wire, art.read("unit/wirefram/" + kind + ".grp"), number(wireRows165.fields[i], 5, -1), kind);
        Bitmap border = count > 1 ? frame(number(wireRows165.fields[i], 6, 13)) : null;
        int cell = largeGroupIcons && border != null ? Math.max(box, Math.max(border.getWidth(), border.getHeight())) : box;
        RectF bounds = selectionIconRect125(i, count, cell);
        c.save();c.translate(bounds.left, bounds.top);c.scale(bounds.width() / cell, bounds.height() / cell);
        image(c, border, 0, 0);
        image(c, wire, 0, 0);
        c.restore();
        Hit hit = new Hit();
        hit.rect = bounds;
        hit.selectUnit = number(wireRows165.fields[i], 0, -1);
        hits.add(hit);
      }
      if (count == 1) {
        singleLine137(c, small, unitName(number(wireRows165.fields[0],5,type), title[0]), nameX, 388, 152, 2);
        String[] values = detailRows165.fields[0];
        String life = title.length > 1 ? title[1].replace("HP ", "") : "";
        int color = healthColor(life);
        if (!life.isEmpty()) life = Character.toString((char) color) + life;
        if (!life.isEmpty() && !details.isEmpty() && number(values, 1, -1) >= 0)
          life = "\u0002" + values[1] + "/" + values[2] + " " + life;
        // Center the combined shield/HP readout without wrapping it at 80px.
        tiny.draw(c, life, 200 + infoOffset136(.4f), 452, 0, 1, color, 0);
        lifeRight157 = 200 + infoOffset136(.4f) + tiny.measure(life) / 2f;
        if (!showingCargo158) {
          String second = title.length > 2 ? title[2] : "";
          boolean resourceAmount = second.startsWith("Gas") || second.startsWith("Minerals");
          if (!details.isEmpty() && !resourceAmount)
            second = number(values, 3, -1) >= 0 ? "\u0010" + values[3] + "/" + values[4] : "";
          if (resourceAmount) {
            second = resourceAmount224(second);
            small.draw(c, second, nameX, 434, 152, 1, 2, 0);
          } else tiny.draw(c, second, 160 + infoOffset136(.4f), 464, 80, 1, 2, 0);
          if (!showsHangarQueue(type, status)) {
            int statusHit136 = hits.size();
            drawUnitStatus(c, title.length > 3 ? title[3] : "",
                !details.isEmpty() && number(values, 6, 0) != 0, nameX);
            if (hits.size() > statusHit136 && title.length > 4 && !title[4].isEmpty()) {
              Hit statusHelp = hits.get(hits.size() - 1);
              String effects = NativeArt.clean(stockText143.resolve(title[4]));
              if (!statusHelp.help.contains(effects)) statusHelp.help += "\n" + effects;
            }
          }
        }
      }
    }
    if (count == 1 && !status.isEmpty()) drawProduction(c, status, info + infoOffset136(.6f), 388);
    else if (showingCargo158) drawCargo(c, cargo, extra);
    else if (count == 1) drawDetails(c, details, lifeRight157);
    if(!readOnly159||showReadOnlyCommands159)drawCommands(c, lines, type, title[0], width);
  }

  // Carriers, Reavers and their heroes replace the rank/effect line while building ammunition.
  static boolean showsHangarQueue(int type, String production) {
    return !production.isEmpty() && (type == 72 || type == 82 || type == 83 || type == 81);
  }

  void drawUnitStatus(Canvas c, String status, boolean detector, float x) {
    String label = stockText143.resolve(status);
    // A status such as Parasite Detected replaces the rank/detector row, as in
    // the original console. Detection remains available in the tooltip.
    if (detector && label.isEmpty()) label = "\u0003" + string(830, "Detector");
    if (label.isEmpty()) return;
    // Effects and the detector label share one bounded row, above kills/supply.
    // Long effect lists stay readable through the existing inspection tooltip.
    NativeArt.Font font = small.measure(label) <= 152 ? small : tiny;
    String shown = label;
    if (font.measure(shown) > 152) {
      while (!shown.isEmpty() && font.measure(shown + "...") > 152)
        shown = shown.substring(0, shown.offsetByCodePoints(shown.length(), -1));
      shown += "...";
    }
    c.save(); c.clipRect(x, 402, x + 152, 417);
    font.draw(c, shown, x, 403, 152, 1, 2, 0);
    c.restore();
    Hit hit = new Hit(); hit.rect = new RectF(x, 402, x + 152, 417);
    hit.help = NativeArt.clean(label);
    String detectorHelp = NativeArt.clean(string(830, "Detector"));
    if (detector && !hit.help.equals(detectorHelp))
      hit.help += (hit.help.isEmpty() ? "" : "\n") + detectorHelp;
    hits.add(hit);
  }

  void singleLine137(Canvas c, NativeArt.Font font, String text, float x, float y, int width, int color) {
    // Translated unit/building names must fit the same single console row in
    // both modes; wrapping Classic text spills into the status/supply fields.
    int measured = Math.max(1, font.measure(text));
    float scale = Math.min(1, width / (float)measured);
    c.save(); c.clipRect(x, y, x + width, y + font.height);
    c.translate(x + (width - measured * scale) / 2, y + font.height * (1 - scale) / 2);
    c.scale(scale, scale); font.draw(c, text, 0, 0, 0, 0, color, 0); c.restore();
  }

  void drawCargo(Canvas c, String cargo, float extra) {
    cargoRows165.read(cargo.trim());
    String[] rows = cargoRows165.lines;
    int capacity = number(cargoRows165.fields[0], 6, 8);
    byte[] grp = art.read("unit/wirefram/tranwire.grp");
    boolean mapCanEditArt = NativeBridge.value(41, 0) != 0;
    // statdata.bin owns the original cargo positions. Place 4-space units first,
    // then tall 2-space units, then single cells, in original transport order.
    int four = capacity < 7 ? 20 : 18, two = capacity < 7 ? 22 : 21, one = capacity < 7 ? 27 : 25;
    for (int space : new int[] {4, 2, 1}) for (int i = 0; i < Math.min(8, rows.length); i++) {
      String[] data = cargoRows165.fields[i];
      if (number(data, 4, 1) != space) continue;
      NativeArt.Widget w = production.get(space == 4 ? four : space == 2 ? two : one);
      four += space / 4; two += space / 2; one += space;
      if (w == null) continue;
      float x = 138 + infoOffset136(.6f) + w.x, y = 388 + w.y;
      if (cargoTiles[i] == null) cargoTiles[i] = Bitmap.createBitmap(64, 64, Bitmap.Config.ARGB_8888);
      // Cargo text omits shield and fixed-point damage bands. Keep the native
      // draw live; the HD recolor still reuses its scratch data when unchanged.
      NativeBridge.cargoWire(cargoTiles[i], i);
      RemasteredArt.dirtyWire165(cargoTiles[i]);
      int unitType = number(data, 1, -1);
      RemasteredArt.wire(cargoTiles[i], grp, unitType, "tranwire");
      RectF slot = new RectF(x, y, x + w.w, y + w.h);
      Bitmap border = frame(number(data, 5, 13));
      Bitmap hdBorder = border == null ? null : RemasteredArt.replacement(border);
      c.save();
      c.clipRect(slot);
      // Classic hero frames may include opaque padding outside the actual widget.
      // The HD art is a replacement for the widget, not for that padded canvas.
      if (hdBorder != null) c.drawBitmap(hdBorder, null, slot, consolePaint137);
      else if (border != null) c.drawBitmap(border, x, y, NativeArt.PIXELS);
      RemasteredArt.drawPassenger(c, cargoTiles[i], grp, unitType, slot, mapCanEditArt,
          cargoPixels, hdBorder != null || RemasteredArt.replacement(cargoTiles[i]) != null
              ? consolePaint137 : NativeArt.PIXELS);
      c.restore();
      Hit hit = new Hit(); hit.rect = slot;
      hit.unload = readOnly159?-1:number(data, 0, -1);
      hit.help = NativeArt.clean(unitName(number(data, 1, -1), "Passenger")) + " — " + space
          + (space == 1 ? " cargo space" : " cargo spaces") + (readOnly159?"":"\nTap to unload.");
      hits.add(hit);
    }
  }

  private GameMessageLayout113 commandErrorLayout113(String message, int width) {
    float bottom=Math.min(WORLD_BOTTOM-12,480-126*commandScale-8);
    float space=Math.min(width-80,460*descriptionScale);
    return GameMessageLayout113.fit(small,message,(width-space)/2,8,
        (width+space)/2,bottom,descriptionScale);
  }

  float commandErrorTop(String message, int width) {
    return commandErrorLayout113(message,width).top;
  }

  void commandError(Canvas c, String message, int width) {
    GameMessageLayout113 layout=commandErrorLayout113(message,width);
    c.save();c.clipRect(8,8,width-8,WORLD_BOTTOM);
    c.translate(layout.left,layout.top);c.scale(layout.scale,layout.scale);
    errorShadow.draw(c,message,1,1,layout.width,1,2,layout.lineHeight);
    small.draw(c,message,0,0,layout.width,1,2,layout.lineHeight);
    c.restore();
  }

  private String resourceAmount224(String raw) {
    boolean gas = raw.startsWith("Gas");
    String amount = raw.substring(gas ? 3 : "Minerals".length()).trim();
    return gas && amount.equals("0") ? string(797, "Depleted")
        : string(gas ? 796 : 795, gas ? "Vespene Gas:" : "Minerals:") + " " + amount;
  }

  private int resourceOwner224 = -1;
  private long minerals224, gas224;

  static long nextResourceAmount224(long shown, long target) {
    long delta = target - shown;
    return shown + delta / 16 + Long.signum(delta);
  }

  void drawResources(Canvas c, int width) {
    String raw = NativeBridge.text(1);
    if (raw.isEmpty()) {
      resourceBounds113.setEmpty();
      resourceOwner224 = -1;
      return;
    }
    String[] resource = resourceFields165.read(raw);
    int owner = number(resource, 11, race);
    long balance = Long.parseLong(resource[0]), gasBalance = Long.parseLong(resource[1]);
    minerals224 = owner == resourceOwner224 ? nextResourceAmount224(minerals224, balance) : balance;
    gas224 = owner == resourceOwner224 ? nextResourceAmount224(gas224, gasBalance) : gasBalance;
    resourceOwner224 = owner;
    String minerals = Long.toString(minerals224), gas = Long.toString(gas224);
    int supplyMask = number(resource, 4, 1 << race);
    int mineralsWidth = Math.max(68, 18 + small.measure(minerals));
    int gasWidth = Math.max(68, 18 + small.measure(gas));
    int supplyWidth = 68;
    for (int sr = 0; sr < 3; sr++) if ((supplyMask & (1 << sr)) != 0)
      supplyWidth = Math.max(supplyWidth, 18 + small.measure(supplyLabel(resource, sr)));
    int stripWidth = mineralsWidth + gasWidth + (supplyMask == 0 ? 0 : supplyWidth);
    float left = width - stripWidth * resourceScale - resourceRightInset
        + NativeBridge.value(52, 0) * resourceScale;
    float top = 2 + NativeBridge.value(53, 0) * resourceScale;
    c.save();
    c.translate(left, top);
    c.scale(resourceScale, resourceScale);
    image(c, resources[0], 0, 0);
    small.draw(c, minerals, 16, 0, 0, 0, 7, 0);
    image(c, resources[1], mineralsWidth, 0);
    small.draw(c, gas, mineralsWidth + 16, 0, 0, 0, 7, 0);
    int supplyX = mineralsWidth + gasWidth, rows = 0;
    for (int sr = 0; sr < 3; sr++) {
      if ((supplyMask & (1 << sr)) == 0) continue;
      int used = number(resource, 5 + sr * 2, number(resource, 2, 0));
      int available = number(resource, 6 + sr * 2, number(resource, 3, 0));
      float y = rows++ * 18;
      image(c, supplyIcons[sr], supplyX, y);
      small.draw(c, used + "/" + available, supplyX + 16, y, 0, 0, used > available ? 6 : 7, 0);
    }
    resourceBounds113.set(left, top, left + stripWidth * resourceScale,
        top + Math.max(18, rows * 18) * resourceScale);
    c.restore();
  }

  private static String supplyLabel(String[] resource, int sr) {
    return number(resource, 5 + sr * 2, number(resource, 2, 0)) + "/"
        + number(resource, 6 + sr * 2, number(resource, 3, 0));
  }

  /** The same console pieces used by draw(), including their transparent cutouts. */
  boolean blocksWorld113(float x, float y, int width) {
    if (x < 0 || x >= width || y < 0 || y >= WORLD_BOTTOM) return true;
    if (resourceBounds113.contains(x, y)) return true;
    if (x >= width - 144 * commandScale && y >= 480 - 126 * commandScale) return true;
    // The entire minimap raster is a UI surface, including the letterbox on non-square maps.
    if (x >= 6 && x < 134 && y >= 347 && y < 475) return true;
    return consoleBlocks113(x,y,width);
  }

  private boolean consoleBlocks113(float x,float y,int width) {
    float extension = width - 640, sourceX = x;
    if (consoleBitmap137 != null && consoleWidth137 == width) {
      int px = Math.max(0, Math.min(consoleBitmap137.getWidth() - 1, (int)(x * 2)));
      int py = Math.max(0, Math.min(consoleBitmap137.getHeight() - 1, (int)(y * 2)));
      return (consoleBitmap137.getPixel(px, py) >>> 24) != 0;
    } else     if (extension > 0) {
      if (y < 300) return false;
      if (x >= 216 + extension) sourceX = x - extension;
      else if (x >= 216) {
        float offset = x - 216, start = (float)Math.floor(offset / 128) * 128;
        float pair = Math.min(128, extension - start), half = pair / 2, within = offset - start;
        sourceX = 216 + Math.min(63.99f, (within < half ? within : pair - within) * 64 / half);
      }
    }
    int px = Math.max(0, Math.min(console.image.getWidth() - 1, (int)sourceX));
    return (console.image.getPixel(px, (int)y) >>> 24) != 0;
  }

  private int occlusionWidth113 = -1;
  private boolean occlusionCompact136;
  private final List<RectF> consoleOcclusion113 = new ArrayList<>();
  List<RectF> selectionOcclusion113(int width) {
    if(occlusionWidth113!=width || occlusionCompact136!=compactConsole137) {
      consoleOcclusion113.clear();occlusionWidth113=width;occlusionCompact136=compactConsole137;
      consoleOcclusion113.add(new RectF(0,WORLD_BOTTOM,width,480));
      int start=0,previous=WORLD_BOTTOM;
      // Collapse equal-height columns into strips. The area below the console
      // rim is UI too, including decorative holes and non-square minimap bars.
      for(int x=0;x<=width;x++) {
        int top=WORLD_BOTTOM;
        if(x<width)for(int y=300;y<WORLD_BOTTOM;y++)if(consoleBlocks113(x+.5f,y+.5f,width)){top=y;break;}
        if(top!=previous||x==width) {
          if(previous<WORLD_BOTTOM)consoleOcclusion113.add(new RectF(start,previous,x,WORLD_BOTTOM));
          start=x;previous=top;
        }
      }
    }
    List<RectF> result=new ArrayList<>(consoleOcclusion113);
    result.add(resourceBounds113);
    result.add(new RectF(width-144*commandScale,480-126*commandScale,width,480));
    result.add(new RectF(6,347,134,475));
    for(Hit hit:hits)result.add(hit.rect);
    return result;
  }

  float messageBottom125(float left, float right, int width) {
    float bottom = WORLD_BOTTOM;
    for (RectF obstacle : selectionOcclusion113(width))
      if (obstacle.bottom >= WORLD_BOTTOM && obstacle.left < right && obstacle.right > left)
        bottom = Math.min(bottom, obstacle.top);
    return bottom - 8;
  }

  RectF selectionIconRect125(int index, int count, int box) {
    if (count == 1) {
      float x = 168 + infoOffset136(.4f);
      return new RectF(x, 388, x + box, 388 + box);
    }
    if (largeGroupIcons) {
      // All selected units share one row. These inner bounds clear the curved
      // Zerg sides and the other races' trim in both Classic and HD consoles.
      // On narrow screens reduce tile size; widescreen space increases spacing
      // after the larger icon size is reached, without changing unit indices.
      float left = 168, right = 378 + extra, top = 398, bottom = 466;
      float size = Math.min(box * 1.6f,
          Math.min(bottom - top, (right - left - 2 * (count - 1)) / count));
      float step = (right - left - size) / (count - 1);
      float x = left + index * step, y = (top + bottom - size) / 2;
      return new RectF(x, y, x + size, y + size);
    }
    int columns = (count + 1) / 2;
    float gap = compactConsole137 ? 3 : Math.min(18, 3 + extra * .04f);
    float groupWidth = columns * 33 + (columns - 1) * gap;
    float start = compactConsole137 ? 168 + extra / 2 + (213 - groupWidth) / 2
        : extra > 0 ? 168 + (213 + extra - groupWidth) / 2 : 168;
    float x = start + index % columns * (33 + gap), y = 396 + index / columns * 37;
    return new RectF(x, y, x + box, y + box);
  }

  void commandModeButton(Canvas c, RectF rect, boolean attack) {
    drawTouchIcon210(c, rect, attack ? 3 : 2);
  }

  static Rect cursorPixels140(Bitmap cursor) {
    if (cursor == null) return null;
    int width = cursor.getWidth(), height = cursor.getHeight();
    int left = width, top = height, right = 0, bottom = 0;
    int[] row = new int[width];
    for (int y = 0; y < height; y++) {
      cursor.getPixels(row, 0, width, 0, y, width, 1);
      for (int x = 0; x < width; x++) if ((row[x] >>> 24) != 0) {
        left = Math.min(left, x); top = Math.min(top, y);
        right = Math.max(right, x + 1); bottom = Math.max(bottom, y + 1);
      }
    }
    return left < right && top < bottom ? new Rect(left, top, right, bottom) : null;
  }

  static RectF selectionCursorRect140(RectF button, Rect source) {
    float scale = Math.min(button.width(), button.height()) * (30f / 44f)
        / Math.max(source.width(), source.height());
    float width = source.width() * scale, height = source.height() * scale;
    return new RectF((button.left + button.right - width) / 2,
        (button.top + button.bottom - height) / 2,
        (button.left + button.right + width) / 2,
        (button.top + button.bottom + height) / 2);
  }

  private void loadSelectionCursor140() {
    if (selectionCursorChecked140) return;
    selectionCursorChecked140 = true;
    if (RemasteredArt.enabled())
      selectionCursor140 = RemasteredArt.group("hd2/cursor/arrow.dds.grp", 0);
    if (selectionCursor140 == null) {
      byte[] colors = art.read("tileset/badlands.wpe");
      if (colors == null || colors.length < 1024) return;
      int[] cursorPalette = new int[256];
      for (int i = 0; i < cursorPalette.length; i++)
        cursorPalette[i] = Color.rgb(colors[i * 4] & 255, colors[i * 4 + 1] & 255, colors[i * 4 + 2] & 255);
      selectionCursor140 = NativeArt.grp(art.read("cursor/arrow.grp"), 0, cursorPalette, false, false);
      selectionCursorOwned140 = selectionCursor140 != null;
    }
    selectionCursorCrop140 = cursorPixels140(selectionCursor140);
  }

  void selectionButton(Canvas c, RectF rect, boolean armed) {
    drawTouchIcon210(c, rect, armed ? 1 : 0);
  }

  private final Bitmap[] touchIcons210 = new Bitmap[4];
  private final Paint touchInk210 = new Paint();
  private long touchArtRevision210 = -1;

  private void drawTouchIcon210(Canvas canvas, RectF rect, int state) {
    long revision = RemasteredArt.revision165();
    if (revision != touchArtRevision210) {
      Arrays.fill(touchIcons210, null);
      touchArtRevision210 = revision;
    }
    if (touchIcons210[state] == null) touchIcons210[state] = makeTouchIcon210(state);
    touchInk210.setFilterBitmap(true);
    canvas.drawBitmap(touchIcons210[state], null, rect, touchInk210);
  }

  private Bitmap makeTouchIcon210(int state) {
    final int size = 96, radius = 13;
    Bitmap result = Bitmap.createBitmap(size, size, Bitmap.Config.ARGB_8888);
    Canvas c = new Canvas(result);
    RectF rect = new RectF(0, 0, size, size);
    Paint ink = new Paint();
    ink.setFilterBitmap(true);
    c.drawColor(0xe0000000);
    RemasteredArt.draw(c, frame(0), null, rect, ink);
    if (state < 2) {
      loadSelectionCursor140();
      if (selectionCursorCrop140 != null)
        c.drawBitmap(selectionCursor140, selectionCursorCrop140,
            selectionCursorRect140(rect, selectionCursorCrop140), ink);
      if (state == 1) {
        ink.setAntiAlias(true);
        ink.setStyle(Paint.Style.STROKE);
        ink.setStrokeWidth(2);
        ink.setColor(0xfff8e67a);
        c.drawRoundRect(new RectF(3, 3, size - 3, size - 3), radius - 3, radius - 3, ink);
      }
    } else {
      Bitmap glyph = icon(state == 3 ? 230 : 228, 0);
      if (glyph != null)
        RemasteredArt.draw(c, glyph, null, new RectF(9, 9, size - 9, size - 9), ink);
    }
    // Trim only the square corners of the imported frame. Fractional alpha
    // keeps the contour smooth with both the Canvas and GLES presenters.
    int[] pixels = new int[size * size];
    result.getPixels(pixels, 0, size, 0, 0, size, size);
    for (int y = 0; y < size; y++) {
      for (int x = 0; x < size; x++) {
        float dx = Math.max(0, radius - Math.min(x + .5f, size - x - .5f));
        float dy = Math.max(0, radius - Math.min(y + .5f, size - y - .5f));
        if (dx == 0 || dy == 0) continue;
        int index = y * size + x;
        float coverage = Math.min(1, Math.max(0, radius + .5f - (float)Math.hypot(dx, dy)));
        int alpha = Math.round((pixels[index] >>> 24) * coverage);
        pixels[index] = (pixels[index] & 0xffffff) | (alpha << 24);
      }
    }
    result.setPixels(pixels, 0, size, 0, 0, size, size);
    return result;
  }

  static int healthColor(String life) {
    try {
      String[] hp = life.split("/");
      long percent = Long.parseLong(hp[0]) * 100 / Math.max(1, Integer.parseInt(hp[1]));
      return percent > 66 ? 7 : percent >= 34 ? 3 : 6;
    } catch (Exception ignored) {
      return 7;
    }
  }

  String string(int index, String fallback) {
    return stockText143.string(index, fallback);
  }

  String unitName(int type, String fallback) {
    if (scenarioText != null && type >= 0 && type < 228) {
      // Read the engine's effective UNIS/UNIx index. Decode map bytes in their
      // own string table, not as the installed stat_txt language.
      String custom = scenarioText.text(NativeBridge.value(34, type));
      if (!custom.isEmpty()) return custom.replace('\t', ' ').replace('\n', ' ').replace('\r', ' ').replace('\f', ' ');
    }
    return string(type, fallback);
  }

  String requirement(String[] command) {
    if (command.length > 7 && !command[7].isEmpty())
      return number(command, 18, -1) >= 0 ? command[7] : stockText143.resolve(command[7]);
    // Some Zerg morph cards omit their requirement label. This is display
    // metadata only; availability and orders remain controlled by the engine.
    JSONObject units = maps.optJSONObject("requirementUnits");
    int id = units == null || command.length < 4 ? -1 : units.optInt(command[3], -1);
    if (id >= 0) return NativeArt.clean(string(id, "Technology"));
    JSONObject tech = maps.optJSONObject("requirementTech");
    return tech == null || command.length < 4 ? "" : tech.optString(command[3], "");
  }

  RectF detailIconRect157(int index, int count, float lifeRight) {
    float x = 242 + infoOffset136(.6f), size = 36, step = 39;
    if (RemasteredArt.replacement(console.image) != null) {
      // HD shield/HP text is wider than the original bitmap font. Shift the
      // entire detail row right, keeping its frames and number badges together.
      x = Math.max(x + 12, lifeRight + 4);
      float right = informationBounds137().right;
      // Corrupt/custom readouts must not reverse or empty the hit rectangles.
      x = Math.min(x, right - count * 18);
      float available = right - x;
      // Four frames may need the original gaps removed. Only exceptionally
      // wide health values reduce this row, never the shared HUD fonts.
      size = Math.min(size, Math.max(1, available) / count);
      if (count > 1) step = Math.min(step, (available - size) / (count - 1));
    }
    return new RectF(x + index * step, 439, x + index * step + size, 439 + size);
  }

  void drawDetails(Canvas c, String raw, float lifeRight) {
    if (raw.isEmpty()) return;
    detailRows165.read(raw);
    String[] lines = detailRows165.lines, data = detailRows165.fields[0];
    boolean building = number(data, 5, 0) != 0,
        supply = number(data, 7, 0) > 0 && number(data, 11, 0) == 0;
    if (supply) {
      int supplyRace = number(data, 10, race);
      int[] ids = {820 + supplyRace, 814 + supplyRace, 817 + supplyRace, 823 + supplyRace};
      String[] labels = {"Used:", "Provided:", "Total:", "Max:"};
      int[] values = {number(data, 8, 0), number(data, 7, 0), number(data, 9, 0), number(data, 12, 200)};
      for (int i = 0; i < 4; i++)
        tiny.draw(c, string(ids[i], labels[i]) + " " + values[i], 281 + infoOffset136(.6f), 418 + i * 14, 111, 1, 2, 0);
    }
    boolean showKills = number(data, 13, raw.contains("\nweapon\t") || raw.contains("\nammo\t") ? 1 : 0) != 0;
    if (!building && !supply && showKills)
      small.draw(c, string(763, "Kills:") + " " + data[0], 240 + infoOffset136(.6f), 418, 152, 1, 2, 0);
    ArrayList<String[]> rows = new ArrayList<String[]>();
    for (int i = 1; i < lines.length; i++) {
      String[] a = detailRows165.fields[i];
      if (building && a[0].equals("armor")) continue;
      if (supply && !a[0].equals("shield") && !a[0].equals("armor")) continue;
      rows.add(a);
    }
    Collections.sort(rows, (a, b) -> order(a[0]) - order(b[0]));
    int count = Math.min(4, rows.size());
    int i = 0;
    for (String[] a : rows) {
      if (i == 4) break;
      RectF bounds = detailIconRect157(i, count, lifeRight);
      c.save(); c.translate(bounds.left, bounds.top);
      c.scale(bounds.width() / 36, bounds.height() / 36);
      image(c, icon(number(a, 1, -1), 5), 0, 1);
      image(c, frame(12), 0, 0);
      tiny.draw(c, a[2], 22, 27, 12, 2, 2, 0);
      c.restore();
      Hit hit = new Hit();
      hit.rect = bounds;
      String label = a[0].equals("ammo") ? number(a, 1, 0) == 85 ? "Scarabs" : "Interceptors"
          : string(number(a, 6, 0) - 1, a[0].equals("weapon") ? "Damage" : "Armor");
      String amount = a[3] + (number(a, 4, 0) != 0 ? "+" + a[4] : "")
          + (number(a, 5, 1) > 1 ? " (×" + a[5] + ")" : "");
      hit.help = label + (a[0].equals("ammo") ? ": " + a[2] : "") + "\n"
          + (a[0].equals("weapon") || a[0].equals("ammo") ? "Damage: " : "Armor: ") + amount
          + (a[0].equals("ammo") ? "" : "\nUpgrade level: " + a[2]);
      if (a[0].equals("count"))
        hit.help = unitName(number(a, 1, -1), number(a, 1, -1) == 13 ? "Spider Mines" : "Nuclear Missile") + ": " + a[2];
      hits.add(hit);
      i++;
    }
  }

  static int order(String s) {
    return s.equals("armor") ? 0 : s.equals("shield") ? 1 : s.equals("weapon") ? 2 : 3;
  }

  void drawProduction(Canvas c, String text, float x, float y) {
    String[] fields = productionFields165.read(text);
    int kind = NativeBridge.value(3, 0), target = NativeBridge.value(4, 0);
    boolean merging = kind == 5, morph = kind == 4 || merging;
    boolean eggOrAddon=kind==6 || (kind==4 && target>=0);
    boolean research=kind==2 || kind==3;
    int label=eggOrAddon ? 65496 : research ? 65501 : morph ? 65506 : 65521;
    int bar=eggOrAddon ? 16 : research ? 14 : morph ? 13 : 7;
    NativeArt.Widget l = production.get(label), b = production.get(bar);
    int type = NativeBridge.value(1, 0), unitRace = NativeBridge.value(5, 0);
    if (unitRace < 0 || unitRace > 2) unitRace = race;
    int labelBase=kind==6 ? 786 : kind==2 ? 767 : kind==3 ? 764 : merging ? 789
        : eggOrAddon ? 770 : morph ? 798 : type==160 || type==167 ? 770 : 773;
    String fallback=merging ? "Summoning" : kind==2 ? "Researching" : kind==3 ? "Upgrading"
        : eggOrAddon && kind!=6 ? "Morphing" : "Building";
    String title=string(labelBase+unitRace,fallback);
    if (l != null) singleLine137(c, small, title, x + l.x, y + l.y, l.w, 2);
    if (b != null) {
      productionProgress152.draw(c, progressEmpty.image, progressFull.image,
          x + b.x, y + b.y, number(fields, 0, 0),
          RemasteredArt.replacement(progressEmpty.image) != null ? consolePaint137 : NativeArt.PIXELS);
    }
    int n = morph ? (target >= 0 ? 1 : 0) : kind == 1 ? 5 : 1;
    for (int i = 0; i < n; i++) {
      NativeArt.Widget w = production.get(eggOrAddon ? 17 : research ? 15 : i + 2);
      if (w == null) continue;
      image(c, frame(i == 0 || i == 4 ? 2 : 4), x + w.x, y + w.y);
      int id = i == 0 ? NativeBridge.value(2, 0) : NativeBridge.value(4, i);
      if (id >= 0) {
        image(c, icon(id, 0), x + w.x, y + w.y + 1);
        if (kind == 1) tiny.draw(c, Integer.toString(i + 1), x + w.x + 2, y + w.y + 2, 0, 0, i == 0 ? 3 : 2, 0);
        Hit hit = new Hit();
        hit.rect = new RectF(x + w.x, y + w.y, x + w.x + w.w, y + w.y + w.h);
        hit.cancel = readOnly159?-1:i;
        hits.add(hit);
      } else if (kind == 1) {
        Bitmap number = frame(i + 6);
        if (number != null) image(c, number, x + w.x + 18 - number.getWidth() / 2f,
            y + w.y + 18 - number.getHeight() / 2f);
      }
    }
    if (kind == 1) {
      NativeArt.Widget connector = production.get(8);
      if (connector != null) {
        c.save();
        c.clipRect(x + connector.x, y + connector.y, x + connector.x + connector.w, y + connector.y + connector.h);
        image(c, frame(11), x + connector.x, y + connector.y);
        c.restore();
      }
    }
  }

  /** One layout model for rendering and fresh keyboard dispatch, including submenus and pages. */
  private List<Hit> commandBindings(String[] lines, int type, String title) {
    String signature = cardRows165.tail(lines);
    if (!previous.equals(signature)) {
      page = 0;
      previous = signature;
    }
    List<String[]> commands = new ArrayList<String[]>();
    boolean worker = type == 7 || type == 41 || type == 64;
    for (int i = 1; i < lines.length; i++) {
      String[] f = cardRows165.fields(lines, i);
      if (f.length < 3) continue;
      int authoredSlot = number(f, 18, -1);
      if (worker && (authoredSlot < 0 || authoredSlot >= 9)
          && (f[1].equals("Patrol") || f[1].startsWith("Hold"))) continue;
      commands.add(f);
    }
    boolean build = title.equals("Build") || title.equals("Advanced Build");
    String[] localCancel191 = null;
    if ((build || NativeBridge.value(0, 0) == 2)
        && commands.stream().noneMatch(a -> a[0].equals("\u001b"))) {
      localCancel191 = new String[] {"\u001b", "Cancel", "1", "-1"};
      commands.add(localCancel191);
    }
    int pages = commands.size() > 9 ? (commands.size() + 7) / 8 : 1;
    boolean[] used = new boolean[9];
    if (pages > 1) {
      int from = (page % pages) * 8;
      commands = commands.subList(from, Math.min(from + 8, commands.size()));
      used[8] = true;
    }
    int[] positions = new int[commands.size()];
    Arrays.fill(positions, -1);
    for (int i = 0; i < commands.size(); i++) {
      String[] f = commands.get(i);
      int slot = -1;
      if (pages == 1) {
        int authoredSlot = number(f, 18, -1);
        if (authoredSlot >= 0 && authoredSlot < 9) slot = authoredSlot;
        else if (f[0].equals("\u001b")) slot = 8;
        else if (build) slot = map("buildSlots", Integer.toString(number(f, 3, -1)));
        else if (number(f, 11, -1) >= 0) slot = map("upgradeSlots", f[11]);
        else if (number(f, 12, -1) >= 0) slot = map("researchSlots", f[12]);
        else {
          slot = map("slots", f[1]);
          if (f[1].equals("Set Rally Point") && (type == 131 || type == 132 || type == 133)) slot = 1;
          if (slot < 0) {
            JSONObject t =
                maps.optJSONObject("trainingSlots").optJSONObject(Integer.toString(type));
            if (t != null) slot = t.optInt(Integer.toString(number(f, 3, -1)), -1);
          }
          slot = CommandSlots.override(type, f[1], slot);
        }
      }
      if (slot >= 0 && slot < 9 && !used[slot]) {
        positions[i] = slot;
        used[slot] = true;
      }
    }
    for (int i = 0; i < positions.length; i++)
      if (positions[i] < 0)
        for (int j = 0; j < 9; j++)
          if (!used[j]) {
            positions[i] = j;
            used[j] = true;
            break;
          }
    List<Hit> bindings = new ArrayList<Hit>();
    for (int i = 0; i < commands.size(); i++) {
      if (positions[i] < 0) continue;
      Hit hit = new Hit(); hit.slot = positions[i]; hit.fields = commands.get(i);
      hit.localCancel191 = hit.fields == localCancel191;
      bindings.add(hit);
    }
    if (pages > 1) { Hit more = new Hit(); more.slot = 8; more.more = true; bindings.add(more); }
    return bindings;
  }

  List<Hit> currentCommands(String card, int type) {
    if (card == null || card.isEmpty()) return Collections.emptyList();
    cardRows165.read(card);
    String[] lines = cardRows165.lines;
    String title = cardRows165.fields[0][0];
    return commandBindings(lines, type, title);
  }

  Hit commandHitForSlot(int slot, String card, int type) {
    if (slot < 0 || slot >= 9) return null;
    for (Hit hit : currentCommands(card, type)) if (hit.slot == slot) return hit;
    return null;
  }

  String hotkey(Hit hit) {
    if (hit.slot < 0 || hit.slot >= 9) return "";
    if (gridHotkeys) return Character.toString("QWEASDZXC".charAt(hit.slot));
    return CommandHint.originalHotkey(hit.fields);
  }

  void drawCommandFace(Canvas c, Hit hit, float x, float y) {
    if (hit.more) {
      image(c, frame(0), x, y);
      tiny.draw(c, "More", x, y + 10, 36, 1, 3, 0);
      return;
    }
    String[] f = hit.fields;
    image(c, frame(0), x, y);
    int id = number(f, 10, number(f, 3, -1));
    if (id < 0) id = map("orderIcons", f[1]);
    int builderRace = NativeBridge.value(5, 0); if (builderRace < 0 || builderRace > 2) builderRace = race;
    if (f[1].equals("Build")) id = new int[] {257, 234, 272}[builderRace];
    if (f[1].equals("Advanced")) id = new int[] {258, 235, 273}[builderRace];
    Bitmap icon = icon(id, f[2].equals("0") ? 1 : number(f, 9, 0) == 1 ? 2 : 0);
    if (icon != null) image(c, icon, x, y);
    else tiny.draw(c, f[1], x + 2, y + 8, 34, 1, 3, 0);
  }

  void drawCommands(Canvas c, String[] lines, int type, String title, int width) {
    c.save(); c.translate(width, 480); c.scale(commandScale, commandScale); c.translate(-width, -480);
    int firstCommandHit = hits.size();
    for (Hit hit : commandBindings(lines, type, title)) {
      RectF button = commandRect(hit.slot, width);
      if (hit.more) {
        drawCommandFace(c, hit, button.left, button.top);
        hit.rect = new RectF(button.left, button.top, button.left + 40, button.top + 38);
        hits.add(hit); continue;
      }
      String[] f = hit.fields;
      float x = button.left, y = button.top;
      drawCommandFace(c, hit, x, y);
      hit.rect = new RectF(x, y, x + 36, y + 34);
      if (pressedCommand != null && pressedCommand.contains(width + (x + 18 - width) * commandScale,
          480 + (y + 18 - 480) * commandScale)) {
        Paint highlight = new Paint();
        highlight.setStyle(Paint.Style.STROKE);
        highlight.setStrokeWidth(1);
        highlight.setColor(f[2].equals("0") ? 0xff747b8a : 0xffeee5a2);
        c.drawRect(x + 1, y + 1, x + 35, y + 35, highlight);
      }
      hits.add(hit);
    }
    c.restore();
    for (int i = firstCommandHit; i < hits.size(); i++) {
      RectF r = hits.get(i).rect;
      r.set(width + (r.left - width) * commandScale, 480 + (r.top - 480) * commandScale,
          width + (r.right - width) * commandScale, 480 + (r.bottom - 480) * commandScale);
    }
  }

  String commandUnitLabel(String[] fields) {
    String label = fields.length > 1 ? fields[1] : "";
    // EUD button strings belong to the map, even if they resemble stock text.
    if (number(fields, 18, -1) >= 0) return label;
    int unit = number(fields, 3, -1);
    if (unit < 0 || unit >= 228) return stockText143.resolve(label);
    // A unit icon also identifies several actions. Their labels describe the
    // action, rather than simply naming the unit, and must retain that wording.
    switch (label) {
      case "Select Larva": case "Build Nydus Exit":
      case "Build Interceptor": case "Build Scarab":
      case "Merge Heroes": case "Merge Archon": case "Dark Archon":
        return label;
      default: return unitName(unit, label);
    }
  }

  String hint(Hit hit) {
    if (hit.centerUnit > 0) return "Center on unit\nMoves the camera to this unit.";
    if (hit.unload >= 0) return hit.help == null ? "Unload passenger" : hit.help;
    if (hit.fields != null) {
      String[] fields = hit.fields.clone();
      if (fields.length > 1) fields[1] = commandUnitLabel(fields);
      return CommandHint.describe(fields, requirement(fields), hotkey(hit));
    }
    if (hit.help != null) return hit.help;
    if (hit.cancel >= 0) return "Cancel production\nCancels this item in the production queue.";
    if (hit.more) return "More commands" + (hotkey(hit).isEmpty() ? "" : " [\u0003" + hotkey(hit) + "\u0002]") + "\nShows the next page of commands.";
    if (hit.selectUnit >= 0) return "Select unit\nSelects this unit from the group.";
    return "";
  }

  static Hit portraitHit(int unit, float extra) {
    Hit hit = new Hit();
    hit.rect = new RectF(413 + extra, 410, 473 + extra, 466);
    hit.centerUnit = unit;
    return hit;
  }

  private void loadDiplomacyButtons153() {
    String path = "hd2/game/consoles/" + new String[]{"zerg", "terran", "protoss"}[race] + "/dlg.dds.grp";
    // 2 is the disabled Menu background, without a diplomacy symbol. The
    // original handshake button has its own disabled/normal/pressed frames.
    for (int i = 0; i < diplomacyButtons153.length; i++) {
      int frame = 83 + i;
      diplomacyButtons153[i] = RemasteredArt.decorateGroup(
          NativeArt.grp(dialogGrp, frame, palette, true, false), path, frame, 0);
    }
  }

  private void drawDiplomacyButton153(Canvas canvas) {
    if (!diplomacyVisible151) return;
    boolean down = pressedCommand != null && pressedCommand.contains(103, 333);
    // The authored pressed frame includes its own one-pixel inset.
    image(canvas, diplomacyButtons153[down ? 2 : 1], 73, 323);
    hits.add(diplomacyHit151());
  }

  static Hit diplomacyHit151() {
    Hit hit = new Hit();hit.rect = new RectF(73, 322, 134, 344);hit.diplomacy151 = true;
    hit.help = PortText.text("Diplomacy") + " [\u0003Alt+A\u0002]\n"
        + PortText.text("Set alliances, shared vision and allied victory.");
    return hit;
  }

  static Hit terrainHit(boolean shown) {
    Hit hit = new Hit();
    hit.rect = new RectF(6, 322, 67, 344);
    hit.terrainToggle = true;
    hit.help = PortText.text(shown ? "Hide minimap terrain" : "Show minimap terrain")
        + " [\u0003Tab\u0002]\n"
        + PortText.text(shown ? "Hides terrain on the minimap. Unit markers remain visible."
            : "Shows terrain on the minimap.");
    return hit;
  }

  void tooltip(Canvas canvas, String text, int width) {
    tooltip(canvas, text, width, race);
  }

  void tooltip(Canvas canvas, String text, int width, int supplyRace) {
    tooltip(canvas, text, width, supplyRace, Float.POSITIVE_INFINITY);
  }

  void tooltip(Canvas canvas, String text, int width, int supplyRace, float bottomLimit) {
    int boxWidth=260,lineHeight=Math.max(15,small.height+3);
    List<String> rows=new ArrayList<String>();
    for(String row:text.replace("\r\n","\n").replace('\r','\n').split("\n",-1)) {
      // Translate the title separately so localization cannot erase the key color.
      int keyAt = row.lastIndexOf(" [\u0003");
      if (keyAt >= 0 && row.endsWith("\u0002]")) row = PortText.text(row.substring(0, keyAt)) + row.substring(keyAt);
      if(row.matches("[0-9].* (minerals|Vespene Gas|supply|energy).*")) {
        String current="";int used=0;
        for(String item:row.split(" · ")) {
          boolean resource=item.endsWith("minerals")||item.endsWith("Vespene Gas")||item.endsWith("supply");
          String label=resource?item.substring(0,item.indexOf(' ')):item;int n=small.measure(label)+(resource?17:0)+14;
          if(used>0&&used+n>boxWidth-16){rows.add("\u0000"+current);current="";used=0;}
          current+=(current.isEmpty()?"":" · ")+item;used+=n;
        }
        rows.add("\u0000"+current);
      }else rows.addAll(small.lines(row,boxWidth-16));
    }
    int height=rows.size()*lineHeight+14;
    float bottom=Math.min(Math.min(346,480-126*commandScale-8),Math.max(16,bottomLimit));
    float scale=Math.min(descriptionScale,Math.min((width-16f)/boxWidth,(bottom-8f)/height));
    float left=width-boxWidth*scale-8,top=bottom-height*scale;
    Paint ink=new Paint();canvas.save();canvas.translate(left,top);canvas.scale(scale,scale);
    ink.setColor(0xf5081010);canvas.drawRect(0,0,boxWidth,height,ink);
    ink.setStyle(Paint.Style.STROKE);ink.setStrokeWidth(1);
    ink.setColor(race == 0 ? 0xffe43c3c : race == 2 ? 0xfff0cc48 : 0xff4088ff);
    canvas.drawRect(.5f,.5f,boxWidth-.5f,height-.5f,ink);
    ink.setColor(race == 0 ? 0xff581818 : race == 2 ? 0xff584814 : 0xff183458);
    canvas.drawRect(1.5f,1.5f,boxWidth-1.5f,height-1.5f,ink);canvas.clipRect(4,4,boxWidth-4,height-4);
    float y=7;
    for(String row:rows){
      if(row.startsWith("\u0000")){float x=8;for(String item:row.substring(1).split(" · ")){
        int resource=item.endsWith("minerals")?0:item.endsWith("Vespene Gas")?1:item.endsWith("supply")?2:-1;
        String label=resource>=0?item.substring(0,item.indexOf(' ')):item;
        if(resource>=0){Bitmap glyph=resource==2?supplyIcons[Math.max(0,Math.min(2,supplyRace))]:resources[resource];image(canvas,glyph,x,y-2);x+=17;}
        small.draw(canvas,label,x,y,0,0,2,0);x+=small.measure(label)+14;
      }}else small.draw(canvas,row,8,y,0,0,2,0);
      y+=lineHeight;
    }
    canvas.restore();
  }

  RectF menuRect141(int width) {
    int offset = RemasteredArt.consoleSkin == null && RemasteredArt.carbot141() && RemasteredArt.replacement(console.image) != null ? 8 : 0;
    return new RectF(width - 230 + offset, 387, width - 164 + offset, 408);
  }

  RectF commandRect(int slot, int width) {
    NativeArt.Widget w = commandLayout.get(slot + 1);
    float x = width - 144 + w.x, y = 354 + w.y;
    if (RemasteredArt.replacement(console.image) != null) {
      // Register the 72x70 HD button against each race's baked console cells.
      // First cells in console_right.dds: Zerg (664,94), Terran (658,104).
      // With the console crops these are logical (508,359) and (499,357).
      // Keep the authored widget spacing (and any map edits) relative to them.
      if (RemasteredArt.consoleSkin != null) {
        NativeArt.Widget first = commandLayout.get(1);
        if (first != null) {
          x = width - 140 + w.x - first.x;
          y = 357 + w.y - first.y;
        }
      } else if (RemasteredArt.carbot141()) {
        // All Cartooned races share cells at DDS (664,88), spaced 92x80.
        x += race == 0 ? 8 : 3;
        y += race == 0 ? -3 : 0;
      } else {
        x += race == 0 ? 8 : race == 1 ? -6 : 0;
        y += race == 0 ? -2 : race == 1 ? -1 : 0;
      }
    }
    return new RectF(x, y, x + w.w, y + w.h);
  }

  int map(String key, String value) {
    JSONObject o = maps.optJSONObject(key);
    return o == null ? -1 : o.optInt(value, -1);
  }

  Hit hit(float x, float y) {
    // Cargo is drawn over the status row. A visible passenger always owns its
    // tap/hover area instead of the Detector/effect tooltip underneath it.
    for (Hit h : hits) if (h.unload >= 0 && h.rect.contains(x, y)) return h;
    for (Hit h : hits) if (h.rect.contains(x, y)) return h;
    return null;
  }

  public void close() {
    releaseConsole137();
    portrait.close();
    minimapBitmap.recycle();
    if (selectionCursorOwned140 && selectionCursor140 != null) selectionCursor140.recycle();
    for (Bitmap tile : cargoTiles) if (tile != null) tile.recycle();
    for (Bitmap tile : wireTiles) if (tile != null) tile.recycle();
  }
}
