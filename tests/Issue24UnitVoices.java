package org.openbw.androidtest;

import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.Arrays;
import java.util.Map;
import java.util.TreeMap;
import java.util.TreeSet;

/** Locale sample IDs identify the originating fixture. No game speech is distributed. */
public final class Issue24UnitVoices {
  private static final String[] MARKERS = {"tmawht00", "tmayes00", "tmapss00"};
  private static int checks;

  private static void check(boolean pass, String description) {
    checks++;
    if (!pass) throw new AssertionError(description);
  }

  private static String logical(int marker) {
    return "sound/terran/marine/" + MARKERS[marker] + ".wav";
  }

  private static void write(Path path, byte[] data) throws Exception {
    Files.createDirectories(path.getParent());
    Files.write(path, data);
  }

  private static void preferences(Path pack, String text, String speech) throws Exception {
    String json = "{\"schema\":149,\"preferredText\":\"" + text +
        "\",\"preferredAudio\":\"" + speech + "\"}";
    write(pack.resolve("locale-info149.json"), json.getBytes(StandardCharsets.UTF_8));
  }

  private static void clip(Path pack, String tag, int marker, int sample) throws Exception {
    String[] variants = {"", "sd/", "hd2/"};
    Path path = pack.resolve("locales/" + tag + "/assets/" + variants[marker] + logical(marker));
    write(path, LanguageMatrix1913Test.wave(sample));
  }

  private static void clips(Path pack, String tag, int firstSample, int count) throws Exception {
    for (int i = 0; i < count; i++) clip(pack, tag, i, firstSample + i);
  }

  private static void convert(Path game, Path pack, String archive, String text,
                              int firstSample, boolean record) throws Exception {
    convert(game, pack, archive, text, new int[]{firstSample, firstSample + 1, firstSample + 2}, record);
  }

  private static void convert(Path game, Path pack, String archive, String text,
                              int[] samples, boolean record) throws Exception {
    convert(game, pack, archive, text, samples, record, false);
  }

  private static void convert(Path game, Path pack, String archive, String text,
                              int[] samples, boolean record, boolean compressed) throws Exception {
    Path classic = Files.createTempDirectory(game.getParent(), "decoded-classic-");
    Map<String, File> entries = new TreeMap<>();
    byte[] captions = LanguageMatrix1913Test.table(text, GameLanguage.WESTERN);
    Path table = classic.resolve("rez/stat_txt.tbl");
    write(table, captions);
    entries.put("rez/stat_txt.tbl", table.toFile());
    for (int i = 0; i < MARKERS.length; i++) {
      if (samples[i] < 0) continue;
      Path file = classic.resolve(logical(i));
      write(file, LanguageMatrix1913Test.wave(samples[i]));
      entries.put(logical(i), file.toFile());
    }
    Path mpq = game.resolve("mpq").resolve(archive);
    Files.createDirectories(mpq.getParent());
    if (record) LocaleAvailability150.recordConvertedVoices(pack.toFile(), game.toFile(), entries, UnitDialogue218.paths(entries));
    InstallationArchive140.write(mpq.toFile(), entries, null, compressed);
    // The host bridge supplies exactly the table used in this MPQ. Production code
    // decrypts the hash and block tables and inspects the actual recording bytes.
    NativeBridge.tables.put(mpq.toFile().getPath(), captions);
    if (record) LocaleAvailability150.bindConvertedVoices(game.toFile());
  }

  private static GameLocales149.Selection inventory(Path game, Path pack) {
    return GameLocales149.inspectFresh150(game.toFile(), pack == null ? null : pack.toFile());
  }

  private static void units(GameLocales149.Selection data, String language, int count,
                            String description) {
    int actual = data.capabilities150(language).unitVoiceFiles;
    check(actual == count, description + " (" + language + " expected " + count + ", got " + actual + ")");
  }

  private static void preferredCore(GameLocales149.Selection data, String language, int... actualMarkers) {
    String[] actual = data.preferredCoreUnitFiles(language);
    TreeSet<String> expected = new TreeSet<>();
    for (int marker : actualMarkers) expected.add(logical(marker));
    check(actual.length == expected.size() && expected.equals(new TreeSet<>(Arrays.asList(actual))),
        "Only proven " + language + " core samples may precede fallback overlays: wanted " +
        expected + ", got " + Arrays.toString(actual));
  }

  private static void legacy(Path root) throws Exception {
    Path game = root.resolve("legacy-game");
    Path german = root.resolve("legacy-de");
    preferences(german, "enus", "dede");
    clips(german, "dede", 30, 3);
    convert(game, german, "STARDAT.MPQ", "Terran Marine Firebat Ghost", 30, false);
    GameLocales149.Selection data = inventory(game, german);
    check(data.resolveText("en").equals("en"), "English game text still resolves separately");
    units(data, "en", 0, "Matching German recordings do not grant English unit voices");
    units(data, "de", 3, "Tagged German recordings supply all three unit voice markers");
    preferredCore(data, "de", 0, 1, 2);
    check(Arrays.asList(data.missing150("en", false)).contains("Unit voices"),
        "The English voice selection reports the missing recordings");

    clips(german, "enus", 90, 1);
    data = inventory(game, german);
    units(data, "en", 1, "A partial English reimport supplies only its own voice");
    preferredCore(data, "en");
    check(Arrays.asList(data.missing150("en", false)).contains("Unit voices"),
        "A partial English pack preserves the missing-content warning");

    Path ambiguous = root.resolve("shared-samples");
    preferences(ambiguous, "enus", "dede");
    clips(ambiguous, "dede", 30, 3);
    clips(ambiguous, "frfr", 30, 3);
    units(inventory(game, ambiguous), "en", 3,
        "Identical samples in two tagged locales cannot establish a legacy archive language");
    preferredCore(inventory(game, ambiguous), "en");

    Path stalePack = root.resolve("different-generation");
    preferences(stalePack, "enus", "dede");
    clips(stalePack, "dede", 80, 3);
    units(inventory(game, stalePack), "en", 3,
        "Nonmatching clips with a German preference do not relabel a legacy core");
    preferredCore(inventory(game, stalePack), "en");
    units(inventory(game, null), "en", 3, "Opaque legacy MPQ without tagged evidence keeps original behavior");
  }

  private static void recorded(Path root) throws Exception {
    Path game = root.resolve("recorded-game");
    Path first = root.resolve("recorded-pack");
    preferences(first, "enus", "dede");
    clips(first, "dede", 34, 3);
    convert(game, first, "STARDAT.MPQ", "Terran Marine Firebat Ghost", 34, true);
    GameLocales149.Selection data = inventory(game, null);
    units(data, "en", 0, "The conversion receipt survives removal of the graphics pack");
    units(data, "de", 3, "The retained converted core owns its German recordings");
    preferredCore(data, "de", 0, 1, 2);
    check(data.resolveText("en").equals("en"), "Recording provenance preserves independently selected text");
    check(data.resolveMedia("de").equals("de"), "Recorded German voices remain selectable without a loose pack");

    Path replacement = root.resolve("replacement-pack");
    preferences(replacement, "enus", "enus");
    clips(replacement, "enus", 60, 1);
    data = inventory(game, replacement);
    units(data, "de", 3, "A later graphics-only import leaves retained German recordings available");
    units(data, "en", 1, "New pack preferences cannot turn the retained German recording into English");
    preferredCore(data, "en");
    preferredCore(data, "de", 0, 1, 2);

    // Simulate independently importing an English core later while the old
    // provenance file remains. Two archives with the same path are not identical.
    Files.delete(game.resolve("mpq/STARDAT.MPQ"));
    convert(game, replacement, "STARDAT.MPQ", "Terran Marine Firebat Ghost", 90, false);
    data = inventory(game, null);
    units(data, "en", 3, "Replacing the MPQ invalidates the old receipt for its recordings");
    units(data, "de", 0, "Stale German provenance is rejected after replacement");
    preferredCore(data, "en");
  }

  private static void menuAndPicker(Path root) throws Exception {
    Path game = root.resolve("menu-game"), pack = root.resolve("menu-pack");
    File cache = Files.createDirectories(root.resolve("cache")).toFile();
    preferences(pack, "enus", "dede");
    clips(pack, "dede", 60, 3);
    convert(game, pack, "STARDAT.MPQ", "Terran Marine Firebat Ghost", 60, false);
    GameLocales149.Selection data = GameLocales149.inspectForMenu210(game.toFile(), pack.toFile(), cache);
    units(data, "en", 0, "Menu shortcut and full inventory agree about foreign voice markers");

    data = GameLocales149.refreshCampaignVoices207(game.toFile(), pack.toFile(), cache);
    Issue24VoicePicker picker = new Issue24VoicePicker(data);
    picker.select("en");
    check("Language not installed".equals(picker.shown.title), "Absent English audio triggers installation guidance");
    check(picker.preference.equals("de"), "Unavailable English voices cannot change the preference");

    write(pack.resolve("locales/enus/assets/rez/estt01_hd.txt"),
        "English mission introduction\n</PAGE>\n".getBytes(StandardCharsets.UTF_8));
    data = GameLocales149.refreshCampaignVoices207(game.toFile(), pack.toFile(), cache);
    check(data.capabilities150("en").hasAnyMedia(), "A story clip permits partial English media selection");
    units(data, "en", 0, "An English mission introduction supplies no unit voices");
    picker = new Issue24VoicePicker(data);
    picker.select("en");
    check("Some language files are missing".equals(picker.shown.title), "Partial English triggers warning");
    check(picker.shown.message.contains("Unit voices"), "Warning names missing unit voices");
    check("Cancel".equals(picker.shown.negativeLabel) && picker.shown.negative == null &&
        picker.preference.equals("de"), "Dismissing the warning preserves the selected language");
    check("Use available data".equals(picker.shown.positiveLabel), "Fallback requires an explicit action");
    picker.shown.positive.onClick(picker.shown, -1);
    check(picker.preference.equals("en") && picker.shown == null, "Explicit acceptance permits partial audio");

    clips(pack, "enus", 90, 3);
    data = GameLocales149.refreshCampaignVoices207(game.toFile(), pack.toFile(), cache);
    units(data, "en", 3, "Importing all three English recordings clears missing voice status");
    picker = new Issue24VoicePicker(data);
    picker.select("en");
    check(picker.preference.equals("en") && picker.shown == null, "Complete English voice data opens without a prompt");
    GameLocales149.configure(game.toFile(), pack.toFile(), "en", "en");
    for (int i = 0; i < MARKERS.length; i++) {
      File selected = GameLocales149.mediaFile(logical(i));
      check(selected != null && Arrays.equals(Files.readAllBytes(selected.toPath()), LanguageMatrix1913Test.wave(90 + i)),
          "Selected English data belongs to the English source for marker " + i);
    }
    GameLocales149.clear();
  }

  private static void complementaryMarkers(Path root) throws Exception {
    Path game = root.resolve("split-game"), first = root.resolve("split-original");
    preferences(first, "frfr", "enus");
    clips(first, "enus", 20, 2);
    clip(first, "dede", 2, 70);
    convert(game, first, "STARDAT.MPQ", "Fantôme Vautour Croiseur", new int[]{20, 21, 70}, true);
    Path later = root.resolve("split-new");
    preferences(later, "frfr", "enus");
    clip(later, "enus", 2, 80);
    GameLocales149.Selection data = inventory(game, later);
    units(data, "en", 3, "Two retained English markers and a complementary loose marker cover all three");
    units(data, "de", 1, "Mixed-language core retains attribution of its remaining German marker");
    preferredCore(data, "en", 0, 1);
    preferredCore(data, "de", 2);
    check(!Arrays.asList(data.missing150("en", false)).contains("Unit voices"),
        "Complementary English sources satisfy the voice check");
  }

  private static void onePreferredCoreMarker(Path root) throws Exception {
    Path game = root.resolve("one-english-game"), first = root.resolve("one-english-original");
    preferences(first, "enus", "dede");
    clips(first, "dede", 50, 2);
    clip(first, "enus", 2, 90);
    convert(game, first, "STARDAT.MPQ", "Terran Marine Firebat Ghost", new int[]{50, 51, 90}, true);
    Path later = root.resolve("one-english-later");
    preferences(later, "enus", "enus");
    clips(later, "dede", 70, 3);
    GameLocales149.Selection data = inventory(game, later);
    preferredCore(data, "en", 2);
    preferredCore(data, "de", 0, 1);
  }

  private static void patchPriority(Path root) throws Exception {
    Path game = root.resolve("layered-game"), first = root.resolve("layered-original");
    preferences(first, "enus", "enus");
    clips(first, "enus", 65, 3);
    convert(game, first, "STARDAT.MPQ", "Terran Marine Firebat Ghost", 65, true);
    Path later = root.resolve("layered-new");
    preferences(later, "enus", "dede");
    clip(later, "dede", 0, 99);
    convert(game, later, "patch_rt.mpq", "Terran Marine Firebat Ghost", new int[]{99,-1,-1}, false);
    GameLocales149.Selection data = inventory(game, later);
    units(data, "en", 2, "An overridden marker in StarDat cannot count toward effective English audio");
    units(data, "de", 1, "The higher-priority patch supplies the effective German marker");
    preferredCore(data, "en", 1, 2);
    preferredCore(data, "de", 0);
  }

  private static void opaqueArchive(Path root) throws Exception {
    Path game = root.resolve("opaque-game"), pack = root.resolve("opaque-pack");
    preferences(pack, "enus", "dede");
    clips(pack, "dede", 37, 3);
    // Compressed archives have a different layout from the normal converter's
    // uncompressed cores. Their indexed marker payloads do not prove a locale.
    convert(game, pack, "STARDAT.MPQ", "Terran Marine Firebat Ghost", new int[]{37,38,39}, false, true);
    GameLocales149.Selection data = inventory(game, pack);
    units(data, "en", 3, "A differently packed MPQ preserves its old text-based attribution");
    units(data, "de", 3, "Tagged loose German clips remain available with an opaque archive");
    preferredCore(data, "en");
    preferredCore(data, "de");
  }

  private static void reverseLanguages(Path root) throws Exception {
    Path game = root.resolve("reverse-game");
    Path pack = root.resolve("reverse-pack");
    preferences(pack, "dede", "enus");
    clips(pack, "enus", 76, 3);
    convert(game, pack, "STARDAT.MPQ", "Feuerfresser Kreuzer Drohne", 76, true);
    GameLocales149.Selection data = inventory(game, null);
    units(data, "en", 3, "English voice data paired with German text remains English");
    units(data, "de", 0, "German text cannot grant German speech");
    preferredCore(data, "en", 0, 1, 2);
    check(data.resolveText("de").equals("de"), "German text remains selectable");
  }

  public static void main(String[] args) throws Exception {
    Path root = Paths.get(args[0]);
    checks += Issue24UnitDialogue.run(root.resolve("dialogue-definitions"));
    legacy(root);
    recorded(root);
    complementaryMarkers(root);
    onePreferredCoreMarker(root);
    patchPriority(root);
    opaqueArchive(root);
    reverseLanguages(root);
    menuAndPicker(root);
    checks += Issue24Transaction.run(root.resolve("voice-transactions"));
    System.out.println("PASS " + checks + " converted and legacy unit-voice assertions");
  }
}
