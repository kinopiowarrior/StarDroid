package org.openbw.androidtest;

import java.io.File;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.util.LinkedHashMap;
import java.util.Locale;
import java.util.Map;
import java.util.Objects;
import java.util.Set;
import java.util.LinkedHashSet;

/** Original CASC movies, independent of the selected HD presentation and budgets. */
final class ClassicMovies140 {
  private static File root;
  private static final Map<String, Info> metadata = new LinkedHashMap<>();

  static synchronized void configure(File pack) {
    File next = pack == null ? null : new File(pack, "classic-webm");
    if (Objects.equals(root, next)) return;
    Hd2Movie.closeClassicResources140();
    metadata.clear(); root = next;
  }

  static synchronized File file(String logicalPath) {
    if (root == null || logicalPath == null) return null;
    String path = logicalPath.replace('\\', '/').toLowerCase(Locale.ROOT).replaceFirst("\\.smk$", ".webm");
    if (!(path.startsWith("glue/") || path.startsWith("portrait/") || path.startsWith("smk/")) || !path.endsWith(".webm")
        || path.indexOf(':') >= 0 || path.indexOf('\0') >= 0) return null;
    for (String component : path.split("/", -1))
      if (component.isEmpty() || component.equals(".") || component.equals("..")) return null;
    if (path.equals("glue/mainmenu/multion.webm")) {
      // Retail's shared SD path can hold a 600x440 HD movie. The localized SD
      // overlay is drawn at (19,11) on a 283x178 Classic Multiplayer button.
      String current = GameLocales149.tag(GameLocales149.textCode());
      Set<String> locales = new LinkedHashSet<>();
      locales.add(current);
      if (current.equals("esmx")) locales.add("eses");
      if (current.equals("eses")) locales.add("esmx");
      locales.add("enus");
      for (String locale : locales) {
        File overlay = LocaleAvailability150.file(root.getParentFile(),
            "locales/" + locale + "/assets/sd/" + path);
        if (fitsMultiplayerButton(overlay)) return overlay;
      }
      File shared = new File(root, path);
      return fitsMultiplayerButton(shared) ? shared : null;
    }
    if(path.startsWith("smk/")) {
      for(File localized:GameLocales149.mediaFiles(path))try {infoCinematic149(localized);return localized;}
      catch(IllegalArgumentException invalid){ /* Try the next language/variant. */ }
    }
    File result = new File(root, path);
    return result.isFile() ? result : null;
  }

  private static boolean fitsMultiplayerButton(File file) {
    if (file == null || !file.isFile()) return false;
    try {
      Info dimensions = info(file);
      return dimensions.width <= 264 && dimensions.height <= 167;
    } catch (IllegalArgumentException invalid) {
      return false;
    }
  }

  /** Installed-content summary: inspect only catalog files, without activating a pack. */
  static Set<String> installedCinematics(File pack) {
    Set<String> result = new LinkedHashSet<>();
    if (pack == null) return result;
    for (String name : CinematicCatalog.names()) {
      String path = name.replace('\\', '/').toLowerCase(Locale.ROOT);
      File file = new File(pack, "classic-webm/" + path.replaceFirst("\\.smk$", ".webm"));
      if (file.isFile() && file.length() > 0) result.add(path);
    }
    return result;
  }

  static final class Info {
    int width, height, duration;
    private long scale = 1000000;
    private double ticks;
  }

  static synchronized Info info(File file) {
    return info(file,false);
  }
  static synchronized Info infoCinematic149(File file) {return info(file,true);}
  private static Info info(File file,boolean cinematic) {
    String key = file.getAbsolutePath() + ':' + file.length() + ':' + file.lastModified()+':'+cinematic;
    Info cached = metadata.get(key);
    if (cached != null) return cached;
    Info result = new Info();
    try (RandomAccessFile input = new RandomAccessFile(file, "r")) {
      // Info and Tracks precede video clusters in the imported assets. Bound
      // this metadata read; opening a menu must never read/decode a whole clip.
      int count = (int)Math.min(input.length(), 256 * 1024);
      byte[] prefix = new byte[count]; input.readFully(prefix);
      scan(prefix, 0, count, 0, result);
      double ms = result.ticks * result.scale / 1000000.0;
      if (result.width < 1 || result.height < 1 || result.width > (cinematic?4096:1024) || result.height > (cinematic?2160:768)
          || !Double.isFinite(ms) || ms < 1 || ms > 601000)
        throw new IOException("Invalid original movie dimensions or duration");
      result.duration = (int)Math.ceil(ms);
    } catch (IOException error) { throw new IllegalArgumentException("Invalid original WebM", error); }
    if (metadata.size() >= 64) metadata.remove(metadata.keySet().iterator().next());
    metadata.put(key, result); return result;
  }

  private static long vint(byte[] data, int[] cursor, int end, boolean id) throws IOException {
    if (cursor[0] >= end) throw new IOException("Truncated WebM header");
    int first = data[cursor[0]++] & 255, mask = 128, count = 1;
    while (count <= 8 && (first & mask) == 0) { mask >>>= 1; ++count; }
    if (count > (id ? 4 : 8) || count - 1 > end - cursor[0]) throw new IOException("Invalid WebM integer");
    long value = id ? first : first & (mask - 1);
    for (int i = 1; i < count; ++i) value = (value << 8) | (data[cursor[0]++] & 255);
    return !id && value == (1L << (count * 7)) - 1 ? -1 : value;
  }

  private static long integer(byte[] data, int from, int to) throws IOException {
    if (to - from > 8) throw new IOException("Invalid WebM number");
    long value = 0;
    for (int i = from; i < to; ++i) value = (value << 8) | (data[i] & 255);
    return value;
  }

  private static void scan(byte[] data, int start, int end, int depth, Info out) throws IOException {
    if (depth > 6) throw new IOException("Invalid WebM nesting");
    int[] cursor = {start};
    while (cursor[0] < end) {
      long id = vint(data, cursor, end, true), size = vint(data, cursor, end, false);
      int from = cursor[0];
      boolean container = id == 0x18538067L || id == 0x1549a966L || id == 0x1654ae6bL || id == 0xae || id == 0xe0;
      if (id == 0x1f43b675L) return; // No frame payload belongs in the metadata parser.
      if (size < 0 || size > end - from) {
        if (id != 0x18538067L) return;
        size = end - from;
      }
      int to = from + (int)size; cursor[0] = to;
      if (container) scan(data, from, to, depth + 1, out);
      else if (id == 0x2ad7b1L) out.scale = integer(data, from, to);
      else if (id == 0x4489) {
        long raw = integer(data, from, to);
        if (size == 4) out.ticks = Float.intBitsToFloat((int)raw);
        else if (size == 8) out.ticks = Double.longBitsToDouble(raw);
      } else if (id == 0xb0) out.width = (int)integer(data, from, to);
      else if (id == 0xba) out.height = (int)integer(data, from, to);
    }
  }
}
