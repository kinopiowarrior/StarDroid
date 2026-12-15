package org.openbw.androidtest;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.util.BitSet;
import java.util.Collections;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.TreeSet;

/** Read the mobile units' acknowledgement and ready sounds from the installed stock DAT/TBL tables. */
final class UnitDialogue218 {
  private static final int UNITS_BYTES = 19876, SOUND_COUNT = 1144, MOBILE_UNITS = 106;

  // Byte offsets in OpenBW data_loading::load_units_dat. The two WHAT arrays
  // have 228 entries on disk; the other arrays have just the 106 mobile rows.
  private static final int READY = 9312, WHAT_FIRST = 9524, WHAT_LAST = 9980;
  private static final int ANNOYED_FIRST = 10436, ANNOYED_LAST = 10648;
  private static final int YES_FIRST = 10860, YES_LAST = 11072;

  static Set<String> paths(Map<String, File> core) {
    try {
      byte[] units = read(core.get("arr/units.dat"), UNITS_BYTES);
      byte[] sounds = read(core.get("arr/sfxdata.dat"), SOUND_COUNT * 9);
      byte[] names = read(core.get("arr/sfxdata.tbl"), 128 * 1024);
      if (units.length != UNITS_BYTES || sounds.length != SOUND_COUNT * 9 || names.length < 2)
        return Collections.emptySet();
      int nameCount = uint16(names, 0);
      if (nameCount == 0 || nameCount > (names.length - 2) / 2) return Collections.emptySet();

      BitSet ids = new BitSet(SOUND_COUNT);
      for (int unit = 0; unit < MOBILE_UNITS; unit++) {
        addRange(ids, units, unit, READY, READY);
        addRange(ids, units, unit, WHAT_FIRST, WHAT_LAST);
        addRange(ids, units, unit, ANNOYED_FIRST, ANNOYED_LAST);
        addRange(ids, units, unit, YES_FIRST, YES_LAST);
      }
      Set<String> result = new TreeSet<>();
      for (int id = ids.nextSetBit(1); id >= 0; id = ids.nextSetBit(id + 1)) {
        // In sfxdata.dat the filename u32 array and priority u8 array precede
        // the flags. This is the flag tested by openbw_portrait_talking.
        if ((sounds[5 * SOUND_COUNT + id] & 2) == 0) continue;
        long index = NativeData.u32(sounds, id * 4);
        if (index < 1 || index > nameCount) continue;
        int offset = uint16(names, (int) index * 2);
        if (offset < 2 + 2 * nameCount || offset >= names.length) continue;
        String path = filename(names, offset);
        if (path != null) result.add(path);
      }
      return result;
    } catch (IOException | SecurityException unavailable) {
      return Collections.emptySet();
    }
  }

  private static byte[] read(File file, int maximum) throws IOException {
    if (file == null || !Files.isRegularFile(file.toPath(), LinkOption.NOFOLLOW_LINKS) ||
        file.length() > maximum) throw new IOException("Missing or oversized sound table");
    return NativeData.read(Files.newInputStream(file.toPath(), LinkOption.NOFOLLOW_LINKS), maximum);
  }

  private static int uint16(byte[] bytes, int at) {
    return (bytes[at] & 255) | ((bytes[at + 1] & 255) << 8);
  }

  private static void addRange(BitSet ids, byte[] units, int unit, int firstColumn, int lastColumn) {
    int first = uint16(units, firstColumn + 2 * unit);
    int last = uint16(units, lastColumn + 2 * unit);
    if (first > 0 && first < SOUND_COUNT && last > 0 && last < SOUND_COUNT)
      ids.set(Math.min(first, last), Math.max(first, last) + 1); // The stock Ultralisk range descends.
  }

  private static String filename(byte[] names, int offset) {
    int end = offset;
    while (end < names.length && end - offset < 1024 && names[end] != 0) {
      int c = names[end++] & 255;
      if (c < 32 || c > 126 || c == ':') return null;
    }
    if (end == names.length || names[end] != 0) return null;
    String path = new String(names, offset, end - offset, StandardCharsets.US_ASCII)
        .replace('\\', '/').toLowerCase(Locale.ROOT);
    if (!path.endsWith(".wav") && !path.endsWith(".ogg")) return null;
    for (String part : path.split("/", -1))
      if (part.isEmpty() || part.equals(".") || part.equals("..")) return null;
    return "sound/" + path;
  }

  private UnitDialogue218() {}
}
