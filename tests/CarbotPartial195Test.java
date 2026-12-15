package org.openbw.androidtest;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.Arrays;

/** Tests the real skin import against independent, minimal graphics fixtures. */
public final class CarbotPartial195Test {
  private static void put(Path root, String name, byte[] value) throws Exception {
    Path destination = root.resolve(name);
    Files.createDirectories(destination.getParent());
    Files.write(destination, value);
  }

  private static void require(boolean value, String message) {
    if (!value) throw new AssertionError(message);
  }

  private static void preparePresentation(Path root) throws Exception {
    ByteBuffer dds = ByteBuffer.allocate(128).order(ByteOrder.LITTLE_ENDIAN);
    dds.putInt(0, 0x20534444).putInt(4, 124).putInt(12, 1).putInt(16, 1).putInt(76, 32);
    ByteBuffer group = ByteBuffer.allocate(148).order(ByteOrder.LITTLE_ENDIAN);
    group.putInt(0, 148).putShort(4, (short)1).put(6, (byte)2).put(7, (byte)16);
    group.putShort(12, (short)1).putShort(14, (short)1).putInt(16, 128);
    System.arraycopy(dds.array(), 0, group.array(), 20, 128);
    for (String t : Arrays.asList("badlands", "platform", "install", "ashworld", "jungle", "desert", "ice", "twilight")) {
      put(root, "hd2/carbot/tileset/" + t + ".dds.vr4", group.array());
      put(root, "hd2/carbot/tileset/" + t + ".dds.grp", group.array());
    }
    for (String race : Arrays.asList("terran","zerg","protoss")) {
      for (String panel : Arrays.asList("console_left", "console_center", "console_right", "conover")) {
        put(root, "hd2/carbot/game/consoles/" + race + "/" + panel + ".dds", dds.array());
      }
    }
    put(root, "hd2/carbot/unit/cmdicons/cmdicons.dds.grp", group.array());
    for (String kind : Arrays.asList("wirefram", "grpwire", "tranwire")) {
      put(root, "hd2/carbot/unit/wirefram/" + kind + ".dds.grp", group.array());
    }
    put(root, "hd2/carbot/parallax/star.spk", new byte[]{1});
    put(root, "hd2/carbot/parallax/star.dds.grp", group.array());
    byte[] movie = ByteBuffer.allocate(64).putInt(0x1a45dfa3).array();
    put(root, "hd2/portrait/tmarine/tmafid00.webm", movie);
    put(root, "carbot/portrait/tmarine/tmafid00.webm", movie);
    put(root, "hd2/anim/carbot/skin.json", "{\"id\":2,\"imageList\":[0,1]}".getBytes(StandardCharsets.UTF_8));
  }

  public static void main(String[] args) throws Exception {
    Path root = Files.createDirectories(Paths.get(args[0]));
    Path fixture = Paths.get(args[1]);
    String validator = args[2];
    Files.copy(fixture.resolve("main_000.anim"), root.resolve("main_000.anim"));
    Files.copy(fixture.resolve("main_001.anim"), root.resolve("main_001.anim"));
    ByteBuffer rel = ByteBuffer.allocate(999 * 8).order(ByteOrder.LITTLE_ENDIAN);
    rel.putInt(8, 512).putInt(12, 0);
    put(root, "images.rel", rel.array());
    preparePresentation(root);
    Path skin = root.resolve("hd2/anim/carbot");
    Path normal = root.resolve("main_000.anim");
    Files.copy(fixture.resolve("main_001.anim"), skin.resolve("main_001.anim"));
    Hd2SpritePack.Validator nativeValidator = directory -> CarbotImport141Test.validate(new java.io.File(validator), directory);
    for (boolean hasCanonicalSkin : new boolean[]{false, true}) {
      if (hasCanonicalSkin) Files.copy(normal, skin.resolve("main_000.anim"));
      String status = CarbotPack141.prepare(root.toFile(), 2, nativeValidator, (message, done, total) -> true);
      Path expected = hasCanonicalSkin ? skin.resolve("main_000.anim") : normal;
      require(CarbotPack141.available(root.toFile()), status);
      Path view = root.resolve(CarbotPack141.VIEW);
      require(Files.isSameFile(expected, view.resolve("main_000.anim")), "Base/skin fallback");
      require(Files.isSameFile(expected, view.resolve("main_001.anim")), "Alias chose its redundant skin file");
      Hd2SpritePack.removeGeneration(view.toFile());
    }
    Path view = root.resolve(CarbotPack141.VIEW);
    Path retained = root.resolve("main_018.anim");
    Files.copy(fixture.resolve("main_018.anim"), retained);
    Files.copy(fixture.resolve("main_017.anim"), skin.resolve("main_017.anim"));
    put(root, "hd2/anim/carbot/skin.json",
        "{\"id\":2,\"imageList\":[0,1,17]}".getBytes(StandardCharsets.UTF_8));
    int baseCount = nativeValidator.validate(root.toFile());
    require(baseCount == 3, "Unexpected base count");
    String status = CarbotPack141.prepare(root.toFile(), baseCount, nativeValidator, (message, done, total) -> true);
    require(CarbotPack141.available(root.toFile()), status);
    require(nativeValidator.validate(view.toFile()) == 4, "Skin-only sprite missing");
    require(Files.isSameFile(skin.resolve("main_017.anim"), view.resolve("main_017.anim")), "Wrong additional art");
    require(Files.isSameFile(retained, view.resolve("main_018.anim")), "Lost independent base art");
    Hd2SpritePack.removeGeneration(view.toFile());

    // Extra art must not hide a bad replacement for an existing slot.
    Files.write(skin.resolve("main_000.anim"), new byte[]{0});
    CarbotPack141.prepare(root.toFile(), baseCount, nativeValidator, (message, done, total) -> true);
    require(!Files.exists(view), "Invalid replacement published");
    require(nativeValidator.validate(root.toFile()) == baseCount, "Base pack changed after rejection");
    System.out.println("PASS canonical alias fallback, additional skin-only sprite, retained base art and invalid replacement rejection");
  }
}
