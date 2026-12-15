package org.openbw.androidtest;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.attribute.FileTime;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.HashMap;
import java.util.Map;
import java.util.Set;
import java.util.TreeSet;

/** Synthetic DAT/TBL data exercises the importer’s exact unit ID to filename mapping. */
final class Issue24UnitDialogue {
  private static int checks;
  private static void check(boolean condition, String message) {
    checks++;
    if (!condition) throw new AssertionError(message);
  }

  private static void word(byte[] data, int offset, int value) {
    data[offset] = (byte) value;
    data[offset + 1] = (byte) (value >> 8);
  }

  private static byte[] tbl(String[] names) throws Exception {
    int head = (names.length + 1) * 2;
    byte[] offsets = new byte[head];
    word(offsets, 0, names.length);
    ByteArrayOutputStream values = new ByteArrayOutputStream();
    for (int i = 0; i < names.length; i++) {
      word(offsets, 2 + 2 * i, head + values.size());
      values.write(names[i].getBytes(StandardCharsets.US_ASCII)); values.write(0);
    }
    ByteArrayOutputStream table = new ByteArrayOutputStream();
    table.write(offsets); table.write(values.toByteArray()); return table.toByteArray();
  }

  private static void entry(byte[] sounds, int id, int string, boolean portraitVoice) {
    word(sounds, id * 4, string);
    sounds[1144 * 5 + id] = (byte) (portraitVoice ? 34 : 1);
  }

  private static void put(Map<String,File> core, Path dir, String key, byte[] value) throws Exception {
    Path p = dir.resolve(key);
    Files.createDirectories(p.getParent());
    Files.write(p, value); core.put(key, p.toFile());
  }

  private static final String MARINE = "sound/terran/marine/tmawht03.wav";
  private static final String SCV = "sound/terran/scv/tscyes02.wav";
  private static final String EFFECT = "sound/bullet/impact.wav";

  private static void stageClip(Map<String,File> core, Path classic, Path pack, String name,
                                String tag, int sample) throws Exception {
    byte[] wav = LanguageMatrix1913Test.wave(sample);
    put(core, classic, name, wav);
    LanguageMatrix1913Test.write(pack.resolve("locales/" + tag + "/assets/" + name), wav);
  }

  private static void index(Map<String,File> core, Path dir) throws Exception {
    Path game = dir.resolve("game"), pack = dir.resolve("pack"), classic = dir.resolve("classic");
    String what = "sound/terran/marine/tmawht00.wav", yes = "sound/terran/marine/tmayes00.wav";
    stageClip(core, classic, pack, what, "enus", 10);
    stageClip(core, classic, pack, yes, "dede", 11);
    stageClip(core, classic, pack, MARINE, "enus", 70);
    stageClip(core, classic, pack, SCV, "dede", 73);
    stageClip(core, classic, pack, EFFECT, "dede", 90);
    // The same Marine recording exists in two overlays. Only the actual CASC import
    // choice, checked against the core bytes, can identify which overlay supplied it.
    LanguageMatrix1913Test.write(pack.resolve("locales/dede/assets/" + MARINE), LanguageMatrix1913Test.wave(70));
    // The TSV also contains a stale/wrong claim for the SCV and an ordinary
    // effect. Neither can cause a wrong-language assignment.
    LanguageMatrix1913Test.text(pack.resolve("classic/stardroid-unit-voice-sources.tsv"),
        MARINE + "\tenus\n" + SCV + "\tenus\n" + EFFECT + "\tdede\n");
    LanguageMatrix1913Test.write(pack.resolve("locales/enus/assets/" + SCV), LanguageMatrix1913Test.wave(80));
    byte[] captions = LanguageMatrix1913Test.table("Terran Marine Firebat Ghost", GameLanguage.WESTERN);
    put(core, classic, "rez/stat_txt.tbl", captions);
    Set<String> roster = UnitDialogue218.paths(core);
    LocaleAvailability150.recordConvertedVoices(pack.toFile(), game.toFile(), core, roster);
    Path mpq = game.resolve("mpq/STARDAT.MPQ");
    InstallationArchive140.write(mpq.toFile(), core, null);
    NativeBridge.tables.put(mpq.toFile().getPath(), captions);
    LocaleAvailability150.bindConvertedVoices(game.toFile());
    Path later = dir.resolve("new-pack");
    LanguageMatrix1913Test.write(later.resolve("locales/dede/assets/" + MARINE), LanguageMatrix1913Test.wave(88));
    LanguageMatrix1913Test.write(later.resolve("locales/enus/assets/" + SCV), LanguageMatrix1913Test.wave(55));
    GameLocales149.Selection s = GameLocales149.inspectFresh150(game.toFile(), later.toFile());
    requirePaths(s, "en", what, MARINE);
    requirePaths(s, "de", yes, SCV);

    // Replacing the core with the same size/mtime and same three marker
    // samples must invalidate non-marker playback preferences from its receipt.
    FileTime oldTime = Files.getLastModifiedTime(mpq);
    Files.delete(mpq);
    put(core, classic, MARINE, LanguageMatrix1913Test.wave(108));
    InstallationArchive140.write(mpq.toFile(), core, null);
    Files.setLastModifiedTime(mpq, oldTime);
    s = GameLocales149.inspectFresh150(game.toFile(), later.toFile());
    requirePaths(s, "en", what);
    requirePaths(s, "de", yes);
  }

  private static void requirePaths(GameLocales149.Selection selection, String language, String... expected) {
    Set<String> actual = new TreeSet<>(Arrays.asList(selection.preferredCoreUnitFiles(language)));
    check(new TreeSet<>(Arrays.asList(expected)).equals(actual), "Wrong " + language + " converted clip set: " + actual);
  }

  static int run(Path dir) throws Exception {
    checks = 0;
    byte[] units = new byte[19876], sounds = new byte[1144 * 9];
    // Radioed Marine responses and SCV voice clips, plus a building, a UI sound,
    // an unrelated weapon effect and an unsafe TBL row.
    String[] names = {"Terran\\MARINE\\TMaWht03.WAV", "Terran/SCV/tscyes02.wav",
        "Terran/SCV/tscwht01.wav", "misc/button.wav", "bullet/impact.wav",
        "terran/bldg/tccwht00.wav", "../escape.wav", "terran/marine/tmardy00.wav"};
    entry(sounds, 50, 1, true); entry(sounds, 70, 2, true); entry(sounds, 71, 3, true);
    entry(sounds, 90, 4, false); entry(sounds, 91, 5, true); entry(sounds, 52, 6, true);
    entry(sounds, 42, 7, true); entry(sounds, 33, 8, true);
    word(units, 9312, 33);
    word(units, 9524, 50); word(units, 9980, 50);
    word(units, 10436, 90); word(units, 10648, 90);
    word(units, 10860 + 7 * 2, 71); word(units, 11072 + 7 * 2, 70);
    word(units, 9524 + 91 * 2, 42); word(units, 9980 + 91 * 2, 42);
    word(units, 9524 + 106 * 2, 52); word(units, 9980 + 106 * 2, 52);
    Map<String,File> core = new HashMap<>();
    put(core, dir, "arr/units.dat", units); put(core, dir, "arr/sfxdata.dat", sounds);
    byte[] table = tbl(names);
    put(core, dir, "arr/sfxdata.tbl", table);
    Set<String> expected = new TreeSet<>(Arrays.asList("sound/terran/marine/tmawht03.wav",
        "sound/terran/scv/tscyes02.wav", "sound/terran/scv/tscwht01.wav",
        "sound/terran/marine/tmardy00.wav"));
    check(UnitDialogue218.paths(core).equals(expected), "Dialogue range mapping mismatch");
    index(new HashMap<>(core), dir.resolve("installed"));
    // Out-of-bounds filename index must not wrap around into the beginning of TBL.
    sounds[4 * 33 + 3] = (byte) 0xff; put(core, dir, "arr/sfxdata.dat", sounds);
    expected.remove("sound/terran/marine/tmardy00.wav");
    check(UnitDialogue218.paths(core).equals(expected), "DWORD filename index wrapped");
    word(units, 10860 + 7 * 2, 1144); put(core, dir, "arr/units.dat", units);
    expected.remove("sound/terran/scv/tscyes02.wav"); expected.remove("sound/terran/scv/tscwht01.wav");
    check(UnitDialogue218.paths(core).equals(expected), "Invalid response range accepted");
    word(table, 2, 2); put(core, dir, "arr/sfxdata.tbl", table);
    check(UnitDialogue218.paths(core).isEmpty(), "Header bytes accepted as a path");
    put(core, dir, "arr/units.dat", Arrays.copyOf(units, 6000));
    check(UnitDialogue218.paths(core).isEmpty(), "Truncated DAT accepted");
    return checks;
  }

  /** Optional roster dump for comparison with the caller's installed PC tables. */
  public static void main(String[] args) {
    if (args.length != 3) throw new IllegalArgumentException("Pass units.dat, sfxdata.dat and sfxdata.tbl");
    Map<String,File> core = new HashMap<>();
    for (String name : args) {
      File file = new File(name);
      core.put("arr/" + file.getName(), file);
    }
    for (String path : new TreeSet<>(UnitDialogue218.paths(core))) System.out.println(path);
  }
}
