package org.openbw.androidtest;

import java.io.File;
import java.io.IOException;
import java.io.RandomAccessFile;

/** Retail interface sets are shared by all three races. Geometry is in 2x HUD pixels. */
enum ConsoleSkin211 {
  BLIZZCON_2017("bc2017", "BlizzCon 2017"),
  BLIZZCON_2018("bc2018", "BlizzCon 2018"),
  ANNIVERSARY("sc_20thanniversary", "20th Anniversary"),
  GOLD("krc_gold", "Gold"),
  SILVER("krc_silver", "Silver"),
  WARCRAFT("war3spoils", "Spoils of War");

  static final String PREFERENCE = "console-skin";
  static final String ROOT = "hd2/game/consoles/";
  final String id, label;
  ConsoleSkin211(String id, String label) { this.id=id; this.label=label; }

  static ConsoleSkin211 selected(File pack, String key) {
    for (ConsoleSkin211 skin : values())
      if (skin.id.equals(key) && skin.available(pack)) return skin;
    return null;
  }

  boolean available(File pack) {
    if (pack == null) return false;
    File dir = new File(pack, ROOT + id);
    if (!dir.isDirectory()) return false;
    return texture(dir, "console_left", 640, 1300, 256, 500)
        && texture(dir, "console_center", 513, 650, 250, 400)
        && texture(dir, "console_right", 950, 1300, 300, 450)
        && texture(dir, "conover", 127, 128, 127, 128)
        && group(dir, "cmdbtns.dds.grp", 5)
        && group(dir, "dlg.dds.grp", 86);
  }

  private static boolean group(File dir, String name, int minimumFrames) {
    try (RandomAccessFile input = new RandomAccessFile(new File(dir, name), "r")) {
      if (Integer.reverseBytes(input.readInt()) != input.length()) return false;
      int frames = Short.toUnsignedInt(Short.reverseBytes(input.readShort()));
      input.readByte();
      return frames >= minimumFrames && frames <= 4096 && input.readUnsignedByte() == 16
          && input.length() >= 8 + frames * (12 + 128);
    } catch (IOException invalid) { return false; }
  }

  private static boolean texture(File dir, String name, int minW, int maxW, int minH, int maxH) {
    try (RandomAccessFile input = new RandomAccessFile(new File(dir, name + ".dds"), "r")) {
      if (input.readInt() != 0x44445320) return false;
      input.seek(12);
      int height = Integer.reverseBytes(input.readInt()), width = Integer.reverseBytes(input.readInt());
      if (width < minW || width > maxW || height < minH || height > maxH) return false;
      input.seek(84);
      int format = input.readInt();
      if (format != 0x44585431 && format != 0x44585433 && format != 0x44585435) return false;
      int bytesPerBlock = format == 0x44585431 ? 8 : 16;
      return input.length() >= 128 + ((width + 3) / 4) * ((height + 3) / 4) * bytesPerBlock;
    } catch (IOException invalid) { return false; }
  }

  int rightCrop(int width) { return this == WARCRAFT ? 442 : width - 676; }
  int rimLeft() { return this == WARCRAFT ? 818 : 808; }
  int videoLeft() { return rimLeft() + (this == WARCRAFT ? 8 : 15); }
  int rimTop() {
    if (this == BLIZZCON_2017) return 823;
    if (this == SILVER) return 825;
    return 824;
  }
  int videoTop() { return rimTop() + (this == WARCRAFT ? 4 : 0); }
}
