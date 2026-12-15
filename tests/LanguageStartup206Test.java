package org.openbw.androidtest;

import java.nio.file.*;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;

public final class LanguageStartup206Test {
  private static void require(boolean test, String reason) {
    if (!test) throw new AssertionError(reason);
  }
  private static String trace(Path game, Path pack, Path cache, String text) {
    LaunchTiming205 timing = new LaunchTiming205(Runnable::run, System::nanoTime, line -> {});
    try (LaunchTiming205.Binding ignored = timing.bind()) {
      GameLocales149.inspectFresh150(game.toFile(), pack == null ? null : pack.toFile(), cache.toFile());
      GameLocales149.configure(game.toFile(), pack == null ? null : pack.toFile(), text, "auto");
    }
    return timing.report();
  }
  private static String digest(Path file) throws Exception {
    byte[] hash = MessageDigest.getInstance("SHA-256").digest(Files.readAllBytes(file));
    StringBuilder out = new StringBuilder();
    for (byte b : hash) out.append(String.format("%02x", b & 255));
    return out.toString();
  }
  private static byte[] coreWithVoices(String... names) {
    int tableBytes=names.length*16, dataOffset=32+2*tableBytes, size=dataOffset+names.length*64;
    ByteBuffer b=ByteBuffer.allocate(size).order(ByteOrder.LITTLE_ENDIAN);
    b.putInt(0x1a51504d).putInt(32).putInt(size).putInt(3<<16).putInt(32).putInt(32+tableBytes).putInt(names.length).putInt(names.length);
    ByteBuffer hashes=ByteBuffer.allocate(tableBytes).order(ByteOrder.LITTLE_ENDIAN);
    ByteBuffer blocks=ByteBuffer.allocate(tableBytes).order(ByteOrder.LITTLE_ENDIAN);
    for (int i=0;i<names.length;i++) {
      hashes.putInt(NativeData.hash(names[i],1)).putInt(NativeData.hash(names[i],2)).putInt(0).putInt(i);
      blocks.putInt(dataOffset+i*64).putInt(64).putInt(64).putInt(0x80000000);
    }
    b.put(NativeData.cipher(hashes.array(),NativeData.hash("(hash table)"),true));
    b.put(NativeData.cipher(blocks.array(),NativeData.hash("(block table)"),true));
    return b.array();
  }
  public static void main(String[] args) throws Exception {
    Path out = Paths.get(args[0]), cache = Files.createDirectories(out.resolve("cache"));
    Path game = Files.createDirectories(out.resolve("game"));
    String marker="sound/terran/marine/tmawht00.wav";
    Files.write(Files.createDirectories(game.resolve("mpq")).resolve("STARDAT.MPQ"), coreWithVoices(marker));
    NativeBridge.table = LanguageMatrix1913Test.table("Terran Marine", GameLanguage.WESTERN);
    String fresh = trace(game, null, cache, "auto");
    require(fresh.contains("Classic language index miss") && fresh.contains("No loose locale directories"), "Classic miss");
    require(fresh.contains("Read encrypted MPQ index tables") && fresh.contains("Decrypt MPQ voice index tables")
        && fresh.contains("Find voice markers in decoded tables") && fresh.contains("MPQ voice index bytes read  64")
        && fresh.contains("MPQ voice index memory misses  1"), "Actual MPQ reads, decryption and lookup");
    require(GameLocales149.inspect(game.toFile(), null).capabilities150("en").unitVoiceFiles == 1, "MPQ marker result");
    String warm = trace(game, null, cache, "auto");
    require(warm.contains("Classic language index hit") && !warm.contains("Base campaign manifests"), "Classic cache hit skips inventory");
    Path pack = out.resolve("pack"), en = Files.createDirectories(pack.resolve("locales/enus/assets/rez"));
    Path de = Files.createDirectories(pack.resolve("locales/dede/assets/rez"));
    String known = "[{\"Key\":\"cancel-1\",\"Value\":\"Cancel\"}]";
    Files.write(en.resolve("rc3.json"), known.getBytes(StandardCharsets.UTF_8));
    Files.write(de.resolve("rc3.json"), known.replace("Cancel", "Abbrechen").getBytes(StandardCharsets.UTF_8));
    Path campaign = game.resolve("StarDroid-Terran01.zip");
    Files.copy(Paths.get(args[1]), campaign);
    Path localCamp = Files.createDirectories(pack.resolve("locales/dede/game"));
    Files.copy(campaign, localCamp.resolve(campaign.getFileName()));
    Files.write(localCamp.resolve(campaign.getFileName()+".base-sha256"), digest(campaign).getBytes(StandardCharsets.US_ASCII));
    Files.write(localCamp.resolve(campaign.getFileName()+".text-language149"), "dede".getBytes(StandardCharsets.US_ASCII));
    Files.createDirectories(pack.resolve("locales/dede/assets/sd/campaign"));
    String overlay = trace(game, pack, cache, "de");
    require(overlay.contains("Loose language files use fresh checks") && overlay.contains("Loose campaign voice file checks"), "Overlay inventory");
    require(overlay.contains("MPQ voice index memory hits  1") && !overlay.contains("Decrypt MPQ voice index tables"), "Warm MPQ evidence skips reads");
    require(overlay.contains("Language inventory by locale") && overlay.contains("  de  ") && overlay.contains("  en  "), "Individual locale time");
    require(overlay.contains("Effective languages (text / media)  de / en"), "Effective presentation languages");
    require(overlay.contains("Read and hash campaign bundles") && overlay.contains("Campaign bytes hashed  "+Files.size(campaign)), "Digest bytes");
    require(overlay.contains("Locate and parse menu hotkey layouts") && "Abbrechen".equals(GameLocales149.installedText("Cancel")), "Imported menu");
    require(GameLocales149.inspect(game.toFile(), pack.toFile()).capabilities150("de").campaignTextMissions == 1, "Bound campaign");
    Files.createSymbolicLink(pack.resolve("alias"), de);
    Files.createSymbolicLink(de.resolve("alias.json"), en.resolve("rc3.json"));
    require(LocaleAvailability150.file(pack.toFile(), "alias/rc3.json")==null, "Parent symlink");
    require(LocaleAvailability150.file(de.toFile(), "alias.json")==null, "Leaf symlink");
    require(LocaleAvailability150.file(de.toFile(), "../rez/rc3.json")==null, "Traversal");
    require(LocaleAvailability150.file(de.toFile(), "rc3.json")!=null, "Regular file");
    // The picker does the full inventory, while launch needs exactly the same eligible locales.
    GameLocales149.Selection full = GameLocales149.refreshCampaignVoices207(game.toFile(),pack.toFile(),cache.toFile());
    GameLocales149.Selection fast = GameLocales149.inspectForMenu210(game.toFile(),pack.toFile(),cache.toFile());
    for (String code : GameLocales149.allCodes150()) {
      require(full.resolveText(code).equals(fast.resolveText(code)) &&
          full.resolveMedia(code).equals(fast.resolveMedia(code)), "Menu and full language resolution " + code);
    }
    require(java.util.Arrays.equals(full.mediaCodes(),fast.mediaCodes()),"Matching media language inventory");
    Path merged=Files.createDirectories(out.resolve("merged/mpq"));
    byte[] all=coreWithVoices(marker,"sound/terran/marine/tmayes00.wav","sound/terran/marine/tmapss00.wav");
    Files.write(merged.resolve("patch_rt.mpq"), all);
    Files.write(merged.resolve("STARDAT.MPQ"), all);
    Path french=Files.write(merged.resolve("BROODAT.MPQ"), all);
    NativeBridge.tables.put(french.toString(), LanguageMatrix1913Test.table("Fantôme Vautour Croiseur", GameLanguage.WESTERN));
    String complete=trace(merged.getParent(),null,cache,"auto");
    GameLocales149.Selection selection=GameLocales149.inspect(merged.getParent().toFile(),null);
    require(complete.contains("Lower MPQ voice indexes skipped (all markers found)  2")
        && complete.contains("MPQ voice index memory misses  1"), "Lower-priority indexes skipped");
    require(selection.capabilities150("fr").gameText && selection.capabilities150("fr").unitVoiceFiles==0
        && selection.capabilities150("en").unitVoiceFiles==3, "Lower-priority archive text retained and first voice supplier wins");
    System.out.println("PASS Classic cache, overlay inventory and bindings, menu captions, symlinks");
  }
}
