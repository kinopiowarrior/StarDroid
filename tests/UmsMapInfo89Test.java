package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.*;
import java.nio.file.*;
import java.security.*;
import java.util.*;

public final class UmsMapInfo89Test {
  static int checks;
  static void check(boolean b, String why) { checks++; if (!b) throw new AssertionError(why); }
  interface Operation { void run() throws Exception; }
  static void rejects(Operation operation, String why) throws Exception {
    try { operation.run(); throw new AssertionError(why); } catch (IOException expected) { checks++; }
  }
  static void put16(byte[] a, int p, int v) { a[p] = (byte)v; a[p + 1] = (byte)(v >> 8); }
  static void put32(byte[] a, int p, long v) { put16(a, p, (int)v); put16(a, p + 2, (int)(v >> 16)); }
  static byte[] section(String tag, byte[] bytes) throws Exception {
    ByteArrayOutputStream out = new ByteArrayOutputStream(); out.write(tag.getBytes(StandardCharsets.US_ASCII));
    byte[] size = new byte[4]; put32(size, 0, bytes.length); out.write(size); out.write(bytes); return out.toByteArray();
  }
  static byte[] join(byte[]... parts) throws Exception {
    ByteArrayOutputStream out = new ByteArrayOutputStream(); for (byte[] part : parts) out.write(part); return out.toByteArray();
  }
  static byte[] dimensions(int width, int height) throws Exception { byte[] bytes = new byte[4]; put16(bytes, 0, width); put16(bytes, 2, height); return section("DIM ", bytes); }
  static byte[] start(int player) { byte[] bytes = new byte[36]; put16(bytes, 8, 214); bytes[16] = (byte)player; return bytes; }
  static byte[] table(boolean wide, Charset charset, String... strings) throws Exception {
    int word = wide ? 4 : 2, size = (strings.length + 1) * word; ArrayList<byte[]> values = new ArrayList<byte[]>();
    for (String s : strings) { byte[] v = s.getBytes(charset); values.add(v); size += v.length + 1; }
    byte[] out = new byte[size]; if (wide) put32(out, 0, strings.length); else put16(out, 0, strings.length);
    int offset = (strings.length + 1) * word;
    for (int i = 0; i < strings.length; i++) { if (wide) put32(out, (i + 1) * word, offset); else put16(out, (i + 1) * word, offset); byte[] v = values.get(i); System.arraycopy(v, 0, out, offset, v.length); offset += v.length + 1; }
    return section(wide ? "STRx" : "STR ", out);
  }
  static byte[] trigger(int condition, int action) {
    byte[] t = new byte[2400]; t[15] = (byte)condition; t[320 + 26] = (byte)action; t[2372] = 1; return t;
  }
  static String sha(byte[] data) throws Exception {
    StringBuilder out = new StringBuilder(); for (byte b : MessageDigest.getInstance("SHA-256").digest(data)) out.append(String.format(Locale.ROOT, "%02x", b & 255)); return out.toString();
  }
  public static void main(String[] args) throws Exception {
    Charset western = Charset.forName("windows-1252");
    byte[] dim = dimensions(64, 96), owners = new byte[12], races = new byte[12];
    owners[2] = 6; owners[5] = 2; owners[6] = 5; owners[7] = 1; owners[9] = 3; owners[11] = 7;
    races[2] = 5; races[5] = 6; races[6] = 1; races[7] = 2;
    byte[] players = join(section("OWNR", owners), section("SIDE", races));
    byte[] zeroStart = join(dim, players, section("UNIT", new byte[0]));
    NativeMapCheck.validate(zeroStart); NativeMapInfo info = NativeMapInfo.parse(zeroStart);
    check(info.starts == 0 && !info.meleeCompatible && info.umsRecommended(), "No-start UMS rejected or treated as melee");
    check(info.width == 64 && info.height == 96 && info.humanSlots() == 2 && info.firstHumanSlot() == 2, "Sparse player slots changed");
    check(info.isHumanSlot(2) && info.isHumanSlot(5) && !info.isHumanSlot(0), "Human slot types incorrect");
    check(info.isComputerSlot(6) && info.isComputerSlot(7) && !info.isComputerSlot(9), "Computer or rescue slot types incorrect");
    check(info.isRaceSelectable(2) && !info.isRaceSelectable(5), "Random/fixed races are editable");
    rejects(() -> NativeMapCheck.validateMelee(zeroStart), "No-start map allowed as melee");
    byte[] positions = section("UNIT", join(start(2), start(5), start(5), start(11)));
    info = NativeMapInfo.parse(join(dim, players, positions));
    check(info.starts == 2 && info.hasStartLocation(2) && info.hasStartLocation(5) && !info.hasStartLocation(0), "Start slots compacted/duplicated");
    check(info.meleeCompatible && !info.umsRecommended(), "Plain start map incorrectly needs UMS");
    info = NativeMapInfo.parse(join(dim, players, positions, section("UNIT", start(6))));
    check(info.starts == 1 && info.hasStartLocation(6) && !info.hasStartLocation(2), "Repeated UNIT start metadata not last-wins");

    byte[] prop = new byte[4]; put16(prop, 0, 1); put16(prop, 2, 2);
    byte[] force = new byte[20]; force[2] = 2; force[5] = 2; force[6] = (byte)255; put16(force, 12, 3); force[18] = 14;
    byte[] text = table(false, western, "\u0004Défense", "Build towers.\nSurvive!", "Team Alpha");
    info = NativeMapInfo.parse(join(dim, players, text, section("SPRP", prop), section("FORC", force)));
    check(info.title.equals("Défense") && info.description.equals("Build towers.\nSurvive!"), "Classic string/control-code decoding failed");
    check(info.forces[2] == 2 && info.forces[5] == 2 && info.forces[6] == -1 && info.forceNames[2].equals("Team Alpha") && info.forceFlags[2] == 14, "Force metadata changed");
    info = NativeMapInfo.parse(join(dim, players, section("FORC", new byte[]{1})));
    check(info.forces[0] == 1 && info.forces[7] == 0 && info.forceFlags[3] == 0, "Short FORC was not zero-padded");
    info = NativeMapInfo.parse(join(dim, table(false, StandardCharsets.UTF_8, "Tower • Defense — World", "Русский 中文"), section("SPRP", prop)));
    check(info.title.equals("Tower • Defense — World") && info.description.equals("Русский 中文"), "UTF-8 map text corrupted");
    info = NativeMapInfo.parse(join(dim, table(false, Charset.forName("windows-1251"), "Защита", "Волна"), section("SPRP", prop)), Charset.forName("windows-1251"));
    check(info.title.equals("Защита"), "Legacy Russian charset ignored");
    byte[] v206 = section("VER ", new byte[]{(byte)206, 0}), v205 = section("VER ", new byte[]{(byte)205, 0});
    byte[] tables = join(text, table(true, StandardCharsets.UTF_8, "Remastered", "Long strings"), section("SPRP", prop));
    check(NativeMapInfo.parse(join(dim, v206, tables)).title.equals("Remastered"), "STRx did not override STR for 206");
    check(NativeMapInfo.parse(join(dim, v205, tables)).title.equals("Défense"), "Classic 205 unexpectedly replaced STR");
    byte[] hugeCount = new byte[8]; put32(hugeCount, 0, 0xffffffffL); put32(hugeCount, 4, 7);
    NativeMapInfo.parse(join(dim, v206, section("STRx", hugeCount), section("SPRP", prop))); checks++;
    byte[] badOffset = new byte[]{1, 0, (byte)255, (byte)255};
    check(NativeMapInfo.parse(join(dim, section("STR ", badOffset), section("SPRP", prop))).title.isEmpty(), "Invalid string offset not bounded");
    byte[] unterminated = new byte[]{1, 0, 4, 0, 'O', 'K'};
    check(NativeMapInfo.parse(join(dim, section("STR ", unterminated), section("SPRP", prop))).title.equals("OK"), "Unterminated string read past section");

    byte[] miner = new byte[36]; put16(miner, 8, 176); miner[16] = 11;
    check(!NativeMapInfo.parse(join(dim, positions, section("UNIT", join(start(0), miner)))).hasCustomUnits, "Neutral minerals mark melee custom");
    miner[16] = 0;
    check(NativeMapInfo.parse(join(dim, section("UNIT", miner))).hasCustomUnits, "Non-neutral map unit missed");
    miner[16] = 11; put16(miner, 8, 94);
    check(!NativeMapInfo.parse(join(dim, section("UNIT", miner))).hasCustomUnits, "Neutral Kakaru marked custom");
    put16(miner, 8, 91);
    check(NativeMapInfo.parse(join(dim, section("UNIT", miner))).hasCustomUnits, "Cargo ship incorrectly classified as a melee critter");
    byte[] setting = new byte[4168]; Arrays.fill(setting, 0, 228, (byte)1);
    check(!NativeMapInfo.parse(join(dim, section("UNIx", setting))).hasCustomUnitSettings, "Default unit settings marked custom");
    setting[17] = 0;
    check(NativeMapInfo.parse(join(dim, section("UNIx", setting))).hasCustomUnitSettings, "Custom unit stats missed");
    byte[] tech = new byte[396]; Arrays.fill(tech, 0, 44, (byte)1); tech[12] = 0;
    check(NativeMapInfo.parse(join(dim, section("TECx", tech))).hasCustomUnitSettings, "Custom technology costs missed");

    byte[] defaults = trigger(22, 26); put32(defaults, 320 + 16, 13); put32(defaults, 320 + 20, 50); defaults[320 + 27] = 7;
    check(!NativeMapInfo.parse(join(dim, section("TRIG", defaults))).hasCustomTriggers, "Default melee minerals trigger marked custom");
    byte[] victory = trigger(14, 1); put32(victory, 4, 13); victory[14] = 10;
    byte[] defeat = trigger(2, 2); put32(defeat, 4, 13); put16(defeat, 12, 231); defeat[14] = 10;
    check(!NativeMapInfo.parse(join(dim, section("TRIG", join(defaults, victory, defeat)))).hasCustomTriggers, "StarEdit melee defaults marked custom");
    byte[] wave = trigger(22, 44);
    info = NativeMapInfo.parse(join(dim, section("TRIG", wave), section("TRIG", victory)));
    check(info.triggerCount == 2 && info.hasCustomTriggers, "Repeated TRIG sections lost");
    check(NativeMapInfo.scan(join(dim, section("MBRF", wave), section("MBRF", victory))).briefings.size() == 2, "Repeated briefing sections lost");
    check(info.eudWarning.isEmpty(), "Standard create-unit trigger incorrectly marked EUD");
    byte[] deaths = trigger(15, 45); put32(deaths, 4, 13); put32(deaths, 320 + 16, 13);
    check(NativeMapInfo.parse(join(dim, section("TRIG", deaths))).eudWarning.isEmpty(), "Ordinary death counters marked EUD");
    put32(deaths, 4, 0x10000000);
    check(!NativeMapInfo.parse(join(dim, section("TRIG", deaths))).eudWarning.isEmpty(), "Extended player memory condition missed");
    put32(deaths, 4, 13); put16(deaths, 320 + 30, 0x4353);
    check(!NativeMapInfo.parse(join(dim, section("TRIG", deaths))).eudWarning.isEmpty(), "EUDX action mask at offset30 missed");
    deaths[320 + 28] = 2;
    check(NativeMapInfo.parse(join(dim, section("TRIG", deaths))).eudWarning.isEmpty(), "Disabled EUD action warned");
    deaths[320 + 28] = 0; put32(deaths, 2368, 8);
    info = NativeMapInfo.parse(join(dim, section("TRIG", deaths)));
    check(info.eudWarning.isEmpty() && !info.hasCustomTriggers, "Permanently disabled trigger warned or affected recommendation");
    for (int action : new int[]{58, 59}) {
      NativeMapInfo hidden = NativeMapInfo.parse(join(dim, section("TRIG", trigger(22, action))));
      check(hidden.unsupportedFeatures.isEmpty() && hidden.eudWarning.isEmpty(), "Legacy debug-mode action incorrectly marked extended");
    }
    check(!NativeMapInfo.parse(join(dim, section("TRIG", trigger(22, 60)))).unsupportedFeatures.isEmpty(), "Unknown action60 was admitted as classic");
    byte[] extended = trigger(24, 58);
    check(!NativeMapInfo.parse(join(dim, section("TRIG", extended))).unsupportedFeatures.isEmpty(), "Unknown trigger types missed");
    extended[2372] = 0;
    check(NativeMapInfo.parse(join(dim, section("TRIG", extended))).unsupportedFeatures.isEmpty(), "Unowned trigger payload warned");

    byte[] seek = join(dim, section("JUMP", new byte[4]), section("SKIP", new byte[0]));
    put32(seek, 16, 4); // A normal positive skip remains bounded.
    NativeMapInfo.parse(seek); checks++;
    // Protected seek cycles terminate without reparsing or losing earlier sections.
    byte[] cycle = join(dim, section("JUMP", new byte[0])); put32(cycle, 16, -20);
    check(NativeMapInfo.parse(cycle).width == 64, "Cyclic protected seek did not stop");
    byte[] outOfBounds = join(dim, section("JUMP", new byte[0])); put32(outOfBounds, 16, Integer.MAX_VALUE);
    check(NativeMapInfo.parse(outOfBounds).width == 64, "Protected oversized trailer discarded valid metadata");
    NativeMapInfo.parse(join(dim, new byte[]{1, 2, 3})); checks++;
    rejects(() -> NativeMapInfo.parse(new byte[3]), "Random short file accepted");
    rejects(() -> NativeMapInfo.parse(join(dim, section("UNIT", new byte[35]))), "Truncated UNIT record accepted");
    rejects(() -> NativeMapInfo.parse(join(dim, section("TRIG", new byte[2399]))), "Truncated trigger record accepted");
    rejects(() -> NativeMapInfo.parse(join(dim, section("OWNR", new byte[11]))), "Truncated owners accepted");
    rejects(() -> NativeMapInfo.parse(dimensions(257, 64)), "Oversized dimensions accepted");
    byte[] terrain = new byte[8]; Arrays.fill(terrain, (byte)17);
    info = NativeMapInfo.parse(join(dimensions(2, 2), section("MTXM", terrain), section("MTXM", new byte[]{33})));
    check(Arrays.equals(info.sections.get("MTXM"), new byte[]{33,17,17,17,17,17,17,17}), "Repeated/odd terrain prefix lost prior tile bytes");
    check(NativeMapInfo.parse(join(dimensions(2,2), section("MTXM", new byte[0]))).sections.get("MTXM").length == 8, "Short terrain not zero-filled");

    Path temp = Files.createTempDirectory("ums-maps89-");
    try {
      File cache = Files.createDirectory(temp.resolve("cache")).toFile(), files = Files.createDirectory(temp.resolve("files")).toFile();
      byte[] originalArchive = join("MPQ\u001a".getBytes(StandardCharsets.US_ASCII), dim, "embedded.wav\0RIFF-original-sound-data".getBytes(StandardCharsets.US_ASCII));
      String digest = sha(originalArchive);
      File installed = NativeMaps.installBundled(new ByteArrayInputStream(originalArchive), "Fixture.scx", digest, originalArchive.length, files, cache);
      check(Arrays.equals(Files.readAllBytes(installed.toPath()), originalArchive), "Bundled MPQ/embedded sound bytes changed");
      File second = NativeMaps.installBundled(new ByteArrayInputStream(originalArchive), "Fixture.scx", digest, originalArchive.length, files, cache);
      check(second.equals(installed) && NativeMaps.list(files).size() == 2, "Bundled import duplicates collection");
      check(NativeMaps.label(installed).equals("Fixture"), "Bundled map label missing");
      rejects(() -> NativeMaps.installBundled(new ByteArrayInputStream(originalArchive), "Other.scx", digest.replace('a', 'b').replace('c', 'd'), originalArchive.length + 1, files, cache), "Truncated bundled asset accepted");
      rejects(() -> NativeMaps.installBundled(new ByteArrayInputStream(originalArchive), "Other.scx", "0000000000000000000000000000000000000000000000000000000000000000", originalArchive.length, files, cache), "Wrong bundled checksum accepted");
      rejects(() -> NativeMaps.installBundled(new ByteArrayInputStream(originalArchive), "../escape.scx", digest, originalArchive.length, files, cache), "Unsafe bundled filename accepted");
      check(cache.list().length == 0, "Bundled temporary files leaked");
    } finally { try (java.util.stream.Stream<Path> paths = Files.walk(temp)) { paths.sorted(Comparator.reverseOrder()).forEach(p -> { try { Files.delete(p); } catch (IOException e) { throw new UncheckedIOException(e); } }); } }

    int corpus = 0;
    for (String arg : args) {
      Path directory = Paths.get(arg);
      try (java.util.stream.Stream<Path> paths = Files.list(directory)) {
        for (Path p : (Iterable<Path>)paths.filter(x -> x.toString().endsWith(".chk"))::iterator) {
          NativeMapInfo map = NativeMapInfo.parse(Files.readAllBytes(p));
          check(map.width >= 1 && map.humanSlots() > 0, "Corpus map metadata failed: " + p);
          check(map.umsRecommended(), "Corpus UMS not recommended: " + p);
          System.out.println("MAP " + p.getFileName() + " | " + map.title + " | human=" + map.humanSlots() + " starts=" + map.starts + " triggers=" + map.triggerCount + " | " + map.eudWarning);
          corpus++;
        }
      }
    }
    System.out.println("PASS " + checks + " checks; " + corpus + " real UMS maps; CHK bounds, sparse slots, force/race metadata, UTF-8/legacy/STRx, custom settings, standard/EUD triggers, bundled archive preservation.");
  }
}
