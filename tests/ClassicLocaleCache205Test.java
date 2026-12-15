package org.openbw.androidtest;

import java.nio.file.*;
import java.nio.file.attribute.FileTime;

public final class ClassicLocaleCache205Test {
  private static void check(boolean valid, String message) {
    if (!valid) throw new AssertionError(message);
  }

  public static void main(String[] args) throws Exception {
    Path game = Paths.get(args[0], "classic-game");
    Path cache = Files.createDirectories(Paths.get(args[0], "cache"));
    Path core = game.resolve("mpq/STARDAT.MPQ");
    Path snapshot = cache.resolve("classic-language-index-v1");
    NativeBridge.table = LanguageMatrix1913Test.table("Terran Marine", GameLanguage.WESTERN);
    if (args[1].equals("prime")) {
      Files.createDirectories(core.getParent());
      Files.write(core, new byte[1024]);
      GameLocales149.Selection s = GameLocales149.inspectFresh150(game.toFile(), null, cache.toFile());
      check(s.baseLanguage.equals("en") && s.capabilities150("en").gameText, "English data evidence");
      check(NativeBridge.calls > 0 && Files.isRegularFile(snapshot), "First scan persisted");
      return;
    }
    GameLocales149.Selection s = GameLocales149.inspectFresh150(game.toFile(), null, cache.toFile());
    check(NativeBridge.calls == 0 && s.capabilities150("en").gameText, "A new process reused the complete scan");
    check(s.campaignBaseLanguage.equals("en") && !s.capabilities150("ru").gameText, "Separate text and voice evidence");

    NativeBridge.table = LanguageMatrix1913Test.table("Fantôme Vautour Croiseur", GameLanguage.WESTERN);
    Path replacement = game.resolve("replacement");
    Files.write(replacement, new byte[1024]);
    FileTime time = Files.getLastModifiedTime(core);
    Files.setLastModifiedTime(replacement, time);
    Files.move(replacement, core, StandardCopyOption.REPLACE_EXISTING);
    s = GameLocales149.inspectFresh150(game.toFile(), null, cache.toFile());
    check(NativeBridge.calls > 0 && s.baseLanguage.equals("fr"), "Reimport with original time and size invalidates index");

    int calls = NativeBridge.calls;
    NativeBridge.table = LanguageMatrix1913Test.table("Fantasma Buitre Crucero", GameLanguage.WESTERN);
    byte[] changed = new byte[1024];
    changed[0] = 5;
    Files.write(core, changed);
    Files.setLastModifiedTime(core, time);
    s = GameLocales149.inspectFresh150(game.toFile(), null, cache.toFile());
    check(NativeBridge.calls > calls && s.baseLanguage.equals("es"), "In-place edit invalidates in-memory and disk evidence");

    calls = NativeBridge.calls;
    Files.write(game.resolve("StarDroid-Terran01.zip"), new byte[]{1,2,3});
    GameLocales149.inspectFresh150(game.toFile(), null, cache.toFile());
    check(NativeBridge.calls > calls, "New campaign triggers a fresh inventory");

    Files.write(snapshot, new byte[]{0,1,2,3});
    calls = NativeBridge.calls;
    s = GameLocales149.inspectFresh150(game.toFile(), null, cache.toFile());
    check(NativeBridge.calls > calls && s.baseLanguage.equals("es"), "Damaged cache rebuilt");

    Path pack = Paths.get(args[0], "pack");
    GameLocales149.Selection withPack = GameLocales149.inspectFresh150(game.toFile(), pack.toFile(), cache.toFile());
    check(withPack.generation.equals(pack.toFile()), "A loaded HD generation bypasses the Classic index");
    System.out.println("PASS Classic locale cache across cold starts, data changes, damaged cache and HD");
  }
}
