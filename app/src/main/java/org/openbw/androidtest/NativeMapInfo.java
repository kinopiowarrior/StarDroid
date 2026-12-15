package org.openbw.androidtest;

import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.charset.*;
import java.util.*;

/** Bounded CHK metadata shared by import validation, previews and UMS setup.
 * Player numbers remain map slot numbers; empty slots are never compacted.
 * Section data stays in the original archive. Metadata inspection does not rewrite a map.
 */
final class NativeMapInfo {
  static final int MAX_SCENARIO = 64 * 1024 * 1024;
  static final int MAX_SECTIONS = 262144;
  final int width, height, tileset, version, starts, triggerCount, placedUnitCount;
  final int expansionRequirement116;
  final String title, description, eudWarning, unsupportedFeatures;
  final int[] owners = new int[12], races = new int[12], forces = new int[8];
  final int[] forceFlags = new int[4];
  final String[] forceNames = new String[4];
  final boolean[] startLocationPlayers = new boolean[8];
  final boolean meleeCompatible, hasCustomUnits, hasCustomUnitSettings, hasCustomTriggers;
  /** Matches the current native engine's pre-load memory-trigger admission. */
  final boolean usesEud;
  /** False for opaque/protected or extended input; absence of a signature then proves nothing. */
  final boolean eudDetectionComplete;
  /** Only preview sections are copied, avoiding a second copy of large trigger/string payloads. */
  final Map<String, byte[]> sections;

  static final class Section {
    final int offset, length;
    Section(int offset, int length) { this.offset = offset; this.length = length; }
  }
  static final class Scan {
    final LinkedHashMap<String, Section> last = new LinkedHashMap<String, Section>();
    // String loaders ignore copies shorter than their count header. Retain
    // the last admitted copy independently of the raw section inventory.
    Section strings, wideStrings;
    boolean eudDetectionComplete = true;
    final ArrayList<Section> triggers = new ArrayList<Section>();
    final ArrayList<Section> briefings = new ArrayList<Section>();
    final ArrayList<Section> units = new ArrayList<Section>();
    final ArrayList<Section> terrain = new ArrayList<Section>();
    final ArrayList<Section> things = new ArrayList<Section>();
  }
  static boolean passiveExtendedOwner(int type, boolean invincible, boolean disabled) {
    return (type >= 215 && type <= 227 && invincible)
        || ((type == 116 || type == 125) && (invincible || disabled));
  }
  static int u16(byte[] data, int p) { return (data[p] & 255) | (data[p + 1] & 255) << 8; }
  static long u32(byte[] data, int p) { return (long)u16(data, p) | (long)u16(data, p + 2) << 16; }
  private static IOException bad(String detail) { return new IOException(detail); }

  static Scan scan(byte[] data) throws IOException {
    if (data == null) throw bad("No scenario in this map.");
    if (data.length > MAX_SCENARIO) throw bad("Map scenario exceeds 64 MB.");
    Scan result = new Scan();
    BitSet visited = new BitSet();
    int count = 0;
    long recordBytes = 0;
    int p = 0;
    for (; p + 8 <= data.length;) {
      if (visited.get(p)) { result.eudDetectionComplete = false; break; }
      if (++count > MAX_SECTIONS) throw bad("Map has too many sections.");
      visited.set(p);
      String tag = new String(data, p, 4, StandardCharsets.US_ASCII);
      int length = (int)u32(data, p + 4), body = p + 8;
      long next = (long)body + length;
      // Some protected CHKs use signed section sizes as bounded seek instructions.
      // Protected maps can finish with an intentionally oversized marker (for
      // example the uBeR trailer). Match the engine: keep earlier complete sections.
      if (next < 0 || next > data.length) { result.eudDetectionComplete = false; break; }
      if (length < 0) result.eudDetectionComplete = false;
      if (length >= 0) {
        Section section = new Section(body, length);
        result.last.put(tag, section);
        if (tag.equals("STR ") && length >= 2) result.strings = section;
        if (tag.equals("STRx") && length >= 4) result.wideStrings = section;
        if (tag.equals("TRIG")) result.triggers.add(section);
        if (tag.equals("MBRF")) result.briefings.add(section);
        if (tag.equals("UNIT")) result.units.add(section);
        if (tag.equals("THG2")) result.things.add(section);
        if (tag.equals("MTXM")) result.terrain.add(section);
        int record = tag.equals("UNIT") ? 36 : tag.equals("THG2") ? 10 :
            (tag.equals("TRIG") || tag.equals("MBRF")) ? 2400 : 0;
        if (record != 0 && length % record != 0) throw bad("Truncated map records: " + tag);
        if (record != 0 && (recordBytes += length) > 2L * MAX_SCENARIO)
          throw bad("Map records exceed safe processing limits.");
      }
      p = (int)next;
    }
    if (p != data.length) result.eudDetectionComplete = false;
    // The game ignores an incomplete trailing section header. Required DIM validation
    // below still rejects empty files and random short data.
    return result;
  }
  static boolean useWideStrings(Scan scan, int version) {
    return scan.wideStrings != null
        && (scan.strings == null || version == 64 || version == 206);
  }
  static NativeMapInfo parse(byte[] data) throws IOException {
    return parse(data, Charset.forName("windows-1252"));
  }
  static NativeMapInfo parse(byte[] data, Charset legacyCharset) throws IOException {
    return new NativeMapInfo(data, legacyCharset == null ? Charset.forName("windows-1252") : legacyCharset);
  }

  private NativeMapInfo(byte[] data, Charset charset) throws IOException {
    Scan scan = scan(data);
    Map<String, Section> last = scan.last;
    Section dim = last.get("DIM ");
    if (dim == null || dim.length != 4) throw bad("Missing map dimensions.");
    width = u16(data, dim.offset); height = u16(data, dim.offset + 2);
    if (width < 1 || height < 1 || width > 256 || height > 256) throw bad("Unsupported map size.");
    Section era = last.get("ERA "), ver = last.get("VER ");
    if (era != null && era.length < 2) throw bad("Missing map tileset.");
    if (ver != null && ver.length < 2) throw bad("Missing map version.");
    tileset = era == null ? 0 : u16(data, era.offset) & 7;
    version = ver == null ? 0 : u16(data, ver.offset);
    expansionRequirement116 = MapExpansion116.classify(data);
    Arrays.fill(races, 5); Arrays.fill(forces, -1);
    copyPlayers(data, last.get("OWNR"), owners, "player types");
    copyPlayers(data, last.get("SIDE"), races, "player races");

    Section unit = last.get("UNIT");
    int countStarts = 0;
    if (unit != null) for (int p = unit.offset; p < unit.offset + unit.length; p += 36) {
      if (u16(data, p + 8) == 214) {
        int player = data[p + 16] & 255;
        if (player < 8 && !startLocationPlayers[player]) { startLocationPlayers[player] = true; countStarts++; }
      }
    }
    starts = countStarts; meleeCompatible = starts > 0;
    if (!last.containsKey("OWNR")) for (int i = 0; i < 8; i++) if (startLocationPlayers[i]) owners[i] = 6;

    boolean customUnits = false;
    int placedUnits = 0, passiveExtendedOwners = 0, unsupportedExtendedOwners = 0;
    for (Section units : scan.units) for (int p = units.offset; p < units.offset + units.length; p += 36) {
      int type = u16(data, p + 8), owner = data[p + 16] & 255;
      if (type == 214) continue;
      // UNIT copies append. Count authored placements, not editor starts or
      // protection padding. Actual live counts also depend on occupied slots,
      // unit footprints, terrain, turrets and initial hangar contents.
      boolean inBounds = u16(data, p + 4) < width * 32 && u16(data, p + 6) < height * 32;
      boolean passive = passiveExtendedOwner(type, (u16(data,p+12) & u16(data,p+26) & 16) != 0, false)
          && !((u16(data,p+14) & 2) != 0 && (data[p+17] & 255) == 0)
          && (u16(data,p+12) & u16(data,p+26) & 8) == 0;
      if (type < 228 && (owner < 12 || passive) && inBounds) placedUnits++;
      if (owner >= 12 && type != 65535) {
        if (passive) passiveExtendedOwners++; else unsupportedExtendedOwners++;
      }
      // Melee retains only neutral resource fields, geysers and critters.
      boolean natural = (type >= 176 && type <= 178) || type == 188 || type == 89 || type == 90 || (type >= 93 && type <= 96);
      if (owner != 11 || !natural) customUnits = true;
    }
    for (Section things : scan.things) for (int p=things.offset;p<things.offset+things.length;p+=10) {
      int type=u16(data,p), owner=data[p+6]&255, flags=u16(data,p+8);
      if(owner<12 || u16(data,p+2)>=width*32 || u16(data,p+4)>=height*32
          || ((flags&0x1000)!=0 && type==65535) || ((flags&0x1000)==0 && (type==214 || type==203 || type==204 || type==205 || type==206))) continue;
      if((flags&0x1000)!=0 || passiveExtendedOwner(type,false,(flags&0x8000)!=0)) passiveExtendedOwners++;
      else unsupportedExtendedOwners++;
    }
    placedUnitCount = placedUnits;
    hasCustomUnits = customUnits;
    hasCustomUnitSettings = customSettings(data, last);
    int totalTriggers = 0; boolean customTriggers = false, eud = usesEudMemory113(data, scan), unknown = false;
    for (Section triggers : scan.triggers) {
      totalTriggers += triggers.length / 2400;
      for (int p = triggers.offset; p < triggers.offset + triggers.length; p += 2400) {
        boolean enabled = false;
        for (int i = 0; i < 27; i++) enabled |= data[p + 2372 + i] != 0;
        if (!enabled || (u32(data, p + 2368) & 8) != 0) continue;
        if (!defaultMeleeTrigger(data, p)) customTriggers = true;
        for (int i = 0; i < 16; i++) {
          int c = p + i * 20, type = data[c + 15] & 255;
          if (type == 0) break;
          if ((data[c + 17] & 2) != 0) continue;
          if (type > 23) unknown = true;
        }
        for (int i = 0; i < 64; i++) {
          int a = p + 320 + i * 32, type = data[a + 26] & 255;
          if ((data[a + 28] & 2) != 0) continue;
          if (type == 0) break;
          if (type > 59) unknown = true;
        }
      }
    }
    triggerCount = totalTriggers; hasCustomTriggers = customTriggers;
    usesEud = eud;
    // Detect legacy map text once; EUD retains Korean when the bytes are ambiguous.
    charset = GameLanguage.scenarioCharset116(data, scan, usesEud, charset);
    boolean wide = useWideStrings(scan, version);
    Section strings = wide ? scan.wideStrings : scan.strings;
    Section properties = last.get("SPRP");
    title = properties != null && properties.length >= 4 ? string(data, strings, wide, u16(data, properties.offset), charset, 256) : "";
    // The scrollable map dialog can display a full classic STR description.
    // Keep extended STRx input bounded without the old four-kilobyte cutoff.
    description = properties != null && properties.length >= 4 ? string(data, strings, wide, u16(data, properties.offset + 2), charset, 65536) : "";
    Section force = last.get("FORC");
    if (force != null && force.length > 0) {
      for (int i = 0; i < 8; i++) {
        int f = i < force.length ? data[force.offset + i] & 255 : 0;
        forces[i] = f < 4 ? f : -1;
      }
      for (int i = 0; i < 4; i++) {
        int at = 8 + i * 2;
        int id = byteAt(data, force, at) | byteAt(data, force, at + 1) << 8;
        forceNames[i] = string(data, strings, wide, id, charset, 256);
        forceFlags[i] = byteAt(data, force, 16 + i) & 15;
      }
    }
    for (int i = 0; i < 4; i++) if (forceNames[i] == null || forceNames[i].isEmpty()) forceNames[i] = "Team " + (i + 1);

    eudDetectionComplete = scan.eudDetectionComplete && !unknown
        && passiveExtendedOwners == 0 && unsupportedExtendedOwners == 0;
    eudWarning = eud ? "This map uses EUD memory triggers. Compatibility is checked while running; some extensions remain unsupported." : "";
    String compatibility = unknown ? "This map contains extended trigger types that may not be supported." : "";
    if (placedUnitCount > 3400) {
      if (!compatibility.isEmpty()) compatibility += "\n\n";
      compatibility += "This map places " + placedUnitCount + " units across all player slots. " +
          "The UMS limit is 3,400 units at once, so some units or scripted spawns may be missing. " +
          "Closing player slots may reduce the starting count.";
    }
    if (passiveExtendedOwners > 0 && !eud) {
      if (!compatibility.isEmpty()) compatibility += "\n\n";
      compatibility += passiveExtendedOwners + " passive objects use nonstandard owners. " +
          "They display with neutral colors; extended-owner memory effects are not emulated.";
    }
    if (unsupportedExtendedOwners > 0 && !eud) {
      if (!compatibility.isEmpty()) compatibility += "\n\n";
      compatibility += "This map also uses nonstandard owners on active units. " +
          "Their memory effects are not supported, so the map cannot start.";
    }
    // The blocking EUD explanation takes precedence over secondary advisories.
    unsupportedFeatures = eud ? "" : compatibility;
    LinkedHashMap<String, byte[]> preview = new LinkedHashMap<String, byte[]>();
    for (String tag : new String[]{"DIM ", "ERA ", "UNIT"}) {
      Section s = last.get(tag);
      if (s != null) {
        // A preview does not need millions of duplicate placed units from a protected file.
        int length = tag.equals("UNIT") ? Math.min(s.length, 36 * 10000) : s.length;
        preview.put(tag, Arrays.copyOfRange(data, s.offset, s.offset + length));
      }
    }
    if (!scan.terrain.isEmpty()) {
      // Like the engine, repeated or short terrain chunks overwrite only the
      // supplied prefix; an odd trailing byte changes just that tile's low byte.
      byte[] terrain = new byte[width * height * 2];
      for (Section s : scan.terrain) System.arraycopy(data, s.offset, terrain, 0, Math.min(s.length, terrain.length));
      preview.put("MTXM", terrain);
    }
    sections = Collections.unmodifiableMap(preview);
  }

  static boolean usesEudMemory113(byte[] data, Scan scan) {
    for (Section triggers : scan.triggers) for (int p = triggers.offset; p < triggers.offset + triggers.length; p += 2400) {
      boolean enabled = false;
      for (int i = 0; i < 27; i++) enabled |= data[p + 2372 + i] != 0;
      if (!enabled || (u32(data, p + 2368) & 8) != 0) continue;
      for (int i = 0; i < 16; i++) {
        int c = p + i * 20, type = data[c + 15] & 255;
        if (type == 0) break;
        if ((data[c + 17] & 2) != 0) continue;
        if (type == 15 && (u32(data, c + 4) > 26 || extendedUnit(u16(data, c + 12)) || u16(data, c + 18) == 0x4353)) return true;
      }
      for (int i = 0; i < 64; i++) {
        int a = p + 320 + i * 32, type = data[a + 26] & 255;
        if ((data[a + 28] & 2) != 0) continue;
        if (type == 0) break;
        if (type == 45 && (u32(data, a + 16) > 26 || extendedUnit(u16(data, a + 24)) || u16(data, a + 30) == 0x4353)) return true;
      }
    }
    return false;
  }

  /** Keep the options available when protected input cannot be classified confidently. */
  boolean showEudOptions107() { return usesEud || !eudDetectionComplete; }

  private static void copyPlayers(byte[] data, Section section, int[] result, String label) throws IOException {
    if (section == null) return;
    if (section.length < 12) throw bad("Truncated map " + label + ".");
    for (int i = 0; i < 12; i++) result[i] = data[section.offset + i] & 255;
  }
  private static int byteAt(byte[] data, Section s, int offset) { return offset < s.length ? data[s.offset + offset] & 255 : 0; }
  private static boolean extendedUnit(int unit) { return unit == 228 || unit > 232; }
  private static String string(byte[] data, Section s, boolean wide, int id, Charset charset, int limit) {
    int word = wide ? 4 : 2;
    if (s == null || id <= 0 || s.length < word) return "";
    long count = wide ? u32(data, s.offset) : u16(data, s.offset);
    count = Math.min(count, (s.length - word) / word);
    if (id > count) return "";
    int index = s.offset + id * word;
    long offset = wide ? u32(data, index) : u16(data, index);
    if (offset >= s.length) return "";
    int p = s.offset + (int)offset, end = p, stop = Math.min(s.offset + s.length, p + limit * 4);
    while (end < stop && data[end] != 0) end++;
    String text;
    try {
      text = StandardCharsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT)
          .onUnmappableCharacter(CodingErrorAction.REPORT).decode(ByteBuffer.wrap(data, p, end - p)).toString();
    } catch (CharacterCodingException legacy) { text = new String(data, p, end - p, charset); }
    StringBuilder clean = new StringBuilder();
    for (int i = 0; i < text.length() && clean.length() < limit;) {
      int c = text.codePointAt(i); i += Character.charCount(c);
      if (c == '\n' || c == '\t' || c >= 32 && c != 127) {
        if (clean.length() + Character.charCount(c) > limit) break;
        clean.appendCodePoint(c);
      }
    }
    return clean.toString().trim();
  }
  private static boolean customSettings(byte[] data, Map<String, Section> sections) {
    for (String tag : new String[]{"UNIS", "UNIx", "UPGS", "UPGx", "TECS", "TECx"}) {
      Section s = sections.get(tag);
      int count = tag.startsWith("UNI") ? 228 : tag.equals("UPGS") ? 46 : tag.equals("UPGx") ? 61 : tag.equals("TECS") ? 24 : 44;
      if (s != null) for (int i = 0; i < Math.min(count, s.length); i++) if (data[s.offset + i] == 0) return true;
    }
    // Availability tables end in the per-player "use global defaults" flags.
    for (String tag : new String[]{"PUNI", "UPGR", "PUPx", "PTEC", "PTEx"}) {
      Section s = sections.get(tag); if (s == null) continue;
      int units = tag.equals("PUNI") ? 228 : tag.equals("UPGR") ? 46 : tag.equals("PUPx") ? 61 : tag.equals("PTEC") ? 24 : 44;
      int expected = tag.equals("PUNI") ? 5700 : tag.equals("UPGR") ? 1748 : tag.equals("PUPx") ? 2318 : tag.equals("PTEC") ? 912 : 1672;
      if (s.length >= expected) for (int i = expected - units * 12; i < expected; i++) if (data[s.offset + i] == 0) return true;
    }
    return false;
  }
  private static boolean defaultMeleeTrigger(byte[] data, int p) {
    // Original Blizzard maps use elapsed-time zero, command-any-unit defeat
    // and command-foes victory. Later StarEdit versions use Always, Buildings
    // and Opponents. Both are ordinary melee defaults, regardless of filename.
    int c=-1,a=-1;
    for(int i=0;i<16;i++) {
      int at=p+i*20,type=data[at+15]&255;if(type==0)break;
      if((data[at+17]&2)!=0)continue;
      if(c!=-1)return false;c=at;
    }
    for(int i=0;i<64;i++) {
      int at=p+320+i*32,type=data[at+26]&255;
      if((data[at+28]&2)!=0)continue;
      if(type==0)break;
      if(type==47)continue; // Editor comments do not change gameplay.
      if(a!=-1)return false;a=at;
    }
    if(a<0)return true; // Empty/comment-only/disabled actions have no effect.
    if(c<0)return false;
    int condition=data[c+15]&255,action=data[a+26]&255,comparison=data[c+14]&255;
    boolean zero=u32(data,c+8)==0&&(comparison==1||comparison==10);
    if(action==26&&(condition==22||condition==12&&zero))
      return (u32(data,p+2368)&4)==0&&u32(data,a+16)==13&&u32(data,a+20)==50
          &&u16(data,a+24)==0&&(data[a+27]&255)==7;
    int unit=u16(data,c+12);boolean ordinaryUnits=unit==229||unit==231;
    if(condition==2&&zero&&ordinaryUnits)
      return action==2&&u32(data,c+4)==13||action==1&&u32(data,c+4)==26;
    return condition==14&&action==1&&zero&&u32(data,c+4)==13;
  }
  boolean isHumanSlot(int player) { return player >= 0 && player < 8 && (owners[player] == 2 || owners[player] == 6); }
  boolean isComputerSlot(int player) { return player >= 0 && player < 8 && (owners[player] == 1 || owners[player] == 5); }
  boolean isRaceSelectable(int player) { return player >= 0 && player < 8 && races[player] == 5; }
  boolean hasStartLocation(int player) { return player >= 0 && player < 8 && startLocationPlayers[player]; }
  int humanSlots() { int count = 0; for (int i = 0; i < 8; i++) if (isHumanSlot(i)) count++; return count; }
  int firstHumanSlot() { for (int i = 0; i < 8; i++) if (isHumanSlot(i)) return i; return -1; }
  boolean umsRecommended() { return usesEud || !meleeCompatible || hasCustomUnits || hasCustomUnitSettings || hasCustomTriggers; }
}
