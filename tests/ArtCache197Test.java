package org.openbw.androidtest;

import android.graphics.Bitmap;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;

public final class ArtCache197Test {
  private static final String ICON = "hd2/unit/cmdicons/cmdicons.dds.grp";

  private static void put(Path root, String path, byte[] bytes) throws Exception {
    Path file = root.resolve(path);
    Files.createDirectories(file.getParent());
    Files.write(file, bytes);
  }

  private static byte[] group(int color) {
    ByteBuffer b = ByteBuffer.allocate(156).order(ByteOrder.LITTLE_ENDIAN);
    b.putInt(0, 156).putShort(4, (short)1).put(6, (byte)2).put(7, (byte)16);
    b.putShort(12, (short)4).putShort(14, (short)4).putInt(16, 136);
    b.position(20);
    ByteBuffer d = b.slice().order(ByteOrder.LITTLE_ENDIAN);
    d.putInt(0, 0x20534444).putInt(4, 124).putInt(12, 4).putInt(16, 4);
    d.putInt(76, 32).putInt(80, 4).putInt(84, 0x31545844).putShort(128, (short)color);
    return b.array();
  }

  private static void need(boolean condition) { if (!condition) throw new AssertionError("Incorrect UI cache state"); }

  public static void main(String[] args) throws Exception {
    Path base = Paths.get(args[0]).resolve("base"), skin = base.resolve(CarbotPack141.VIEW);
    byte[] one = {1};
    put(base, ICON, group(0xf800));
    String menu = "hd2/glue/mainmenu/title.dds";
    byte[] packed = group(0xf800);
    put(base, menu, java.util.Arrays.copyOfRange(packed, 20, packed.length));
    put(skin, ICON, group(0x001f));
    put(skin, "late.dds.grp", group(0x07e0));
    put(skin, "carbot-ready141", "StarDroid Cartooned presentation 141\n".getBytes(StandardCharsets.US_ASCII));
    for (String name : new String[]{"main_000.anim", "images.rel"}) put(skin, name, one);
    for (String ts : new String[]{"badlands","platform","install","ashworld","jungle","desert","ice","twilight"})
      put(skin, "hd2/tileset/" + ts + ".dds.vr4", one);
    for (String race : new String[]{"terran","zerg","protoss"})
      put(skin, "hd2/game/consoles/" + race + "/console_center.dds", one);
    for (int cycle = 0; cycle < 3; ++cycle) {
      RemasteredArt.configure(base.toFile());
      need(!RemasteredArt.carbot141());
      Bitmap red = RemasteredArt.group(ICON,0);
      need(red != null && red.getPixel(0,0) == 0xffff0000 && RemasteredArt.group(ICON,0) == red);
      Bitmap panel = RemasteredArt.group(menu,-1);
      need(panel != null && panel.getPixel(0,0) == 0xffff0000);
      long[] start = RemasteredArt.memoryStats136();
      for (int frame=0;frame<120;frame++) {
        need(RemasteredArt.group(menu,-1) == panel && RemasteredArt.group(ICON,0) == red);
      }
      long[] warm = RemasteredArt.memoryStats136();
      need(warm[0] == start[0] && warm[2] == start[2] && warm[3]-start[3] == 240 && warm[4] == start[4]);
      need(RemasteredArt.group("late.dds.grp",0) == null);
      RemasteredArt.configure(skin.toFile());
      need(RemasteredArt.carbot141() && RemasteredArt.group(ICON,0).getPixel(0,0) == 0xff0000ff);
      need(RemasteredArt.group("late.dds.grp",0).getPixel(0,0) == 0xff00ff00);
      RemasteredArt.configure(null);
      need(RemasteredArt.group(ICON,0) == null && !RemasteredArt.enabled());
    }
    System.out.println("PASS 720 warm menu/icon hits, zero fresh bitmap decodes, three UI cache cycles, same-path colors, cache hits and negative-cache isolation");
  }
}
