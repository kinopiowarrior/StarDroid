package org.openbw.androidtest;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

final class Issue24Transaction {
  private static final String[] MPQS = {"STARDAT.MPQ", "BROODAT.MPQ", "patch_rt.mpq"};
  private static final String RECEIPT = "mpq/" + LocaleAvailability150.UNIT_VOICE_RECEIPT;
  private static final String MARKER = "sound/terran/marine/tmawht00.wav";
  private static final String LINE = "sound/protoss/zealot/pzewht01.wav";
  private static final class PowerCut extends Error {}
  private static int checks;

  private static void check(boolean value, String message) {
    if (!value) throw new AssertionError(message);
    checks++;
  }

  private static Map<String,File> clips(Path pack, String tag, int id) throws Exception {
    Map<String,File> core = new TreeMap<>();
    for (String name : Arrays.asList(MARKER, LINE)) {
      Path file = pack.resolve("locales/" + tag + "/assets/" + name);
      LanguageMatrix1913Test.write(file, LanguageMatrix1913Test.wave(id++));
      core.put(name, file.toFile());
    }
    return core;
  }

  private static byte[] stage(ContentImportTransaction tx, Path game, Path pack, Map<String,File> clips)
      throws Exception {
    Path staged = tx.output().toPath(), folder = Files.createDirectories(staged.resolve("mpq"));
    LocaleAvailability150.recordConvertedVoices(pack.toFile(), tx.output(), clips, Collections.singleton(LINE));
    Path primary = folder.resolve(MPQS[0]);
    InstallationArchive140.write(primary.toFile(), clips, null);
    for (String name : MPQS) {
      if (!name.equals(MPQS[0])) Files.createLink(folder.resolve(name), primary);
      byte[] captions = LanguageMatrix1913Test.table("Terran Marine Firebat Ghost", GameLanguage.WESTERN);
      NativeBridge.tables.put(game.resolve("mpq/" + name).toString(), captions);
    }
    check(!new String(Files.readAllBytes(staged.resolve(RECEIPT)), StandardCharsets.US_ASCII).contains("@core"),
        "The staged receipt may only bind to the installed archives after moves");
    return Files.readAllBytes(primary);
  }

  private static void allArchives(Path root, byte[] expected) throws IOException {
    for (String name : MPQS) check(Arrays.equals(expected, Files.readAllBytes(root.resolve("mpq/" + name))),
        "Unexpected installed or recovered archive " + name);
  }

  private static boolean hasLine(Path root, Path pack, String locale) {
    GameLocales149.Selection data = GameLocales149.inspectFresh150(root.toFile(), pack.toFile());
    return Arrays.asList(data.preferredCoreUnitFiles(locale)).contains(LINE);
  }

  static int run(Path root) throws Exception {
    Files.createDirectories(root);
    Path english = root.resolve("english"), german = root.resolve("german");
    Map<String, File> enClips = clips(english,"enus",17), deClips = clips(german,"dede",44);
    Path untouched = root.resolve("mpq/unrelated-data.txt");
    LanguageMatrix1913Test.write(untouched, new byte[]{39});
    byte[] original;
    try (ContentImportTransaction tx = ContentImportTransaction.begin(root.toFile())) {
      original = stage(tx, root, english, enClips);
      tx.commitWithFinalizer(installed -> {
        allArchives(installed.toPath(),original);
        LocaleAvailability150.bindConvertedVoices(installed);
      });
    }
    byte[] oldReceipt = Files.readAllBytes(root.resolve(RECEIPT));
    check(new String(oldReceipt, StandardCharsets.US_ASCII).contains("@core"),"Receipt lacked its installed identity");
    check(hasLine(root,german,"en"),"A newly committed English core did not override a later German clip");

    for (boolean interruption : new boolean[]{false,true}) {
      boolean failed = false;
      try (ContentImportTransaction tx = ContentImportTransaction.begin(root.toFile())) {
        byte[] newBytes = stage(tx,root,german,deClips);
        check(!Arrays.equals(original,newBytes),"Source generations must be distinguishable");
        tx.commitWithFinalizer(installed -> {
          allArchives(installed.toPath(),newBytes);
          LocaleAvailability150.bindConvertedVoices(installed);
          if (interruption) throw new PowerCut();
          throw new IOException("Test failure after binding new voices");
        });
      } catch (IOException e) {
        if (interruption || !"Test failure after binding new voices".equals(e.getMessage())) throw e;
        failed=true;
      } catch (PowerCut e) {
        if (!interruption) throw e;
        check(Files.isRegularFile(root.resolve("content-import.pending/journal")),"Interrupted transaction lost its journal");
        ContentImportTransaction.recover(root.toFile());
        failed=true;
      }
      check(failed,"Failed transaction was committed");
      allArchives(root,original);
      check(Arrays.equals(oldReceipt, Files.readAllBytes(root.resolve(RECEIPT))),"Previous receipt bytes lost on rollback");
      check(!hasLine(root,german,"de"),"Old MPQs received the failed import's German voice attribution");
      check(Arrays.equals(new byte[]{39},Files.readAllBytes(untouched)),"Recovery altered unrelated content");
    }
    try (ContentImportTransaction tx = ContentImportTransaction.begin(root.toFile())) {
      stage(tx,root,german,deClips);
      tx.commitWithFinalizer(LocaleAvailability150::bindConvertedVoices);
    }
    check(hasLine(root,english,"de"),"Successful replacement did not prove the new German voice");
    check(!hasLine(root,english,"en"),"Successful replacement retained the old English voice attribution");
    return checks;
  }

  public static void main(String[] args) throws Exception {
    System.out.println("PASS " + run(Paths.get(args[0])) + " converted voice transaction checks");
  }
}
