package org.openbw.androidtest;

import java.io.File;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.BitSet;

/** The four TerrainWater sets which share the two water normals. Ashworld uses a separate heat effect. */
final class AnimatedWater212 {
  private static final String[] TILESETS = {"badlands", "jungle", "ice", "twilight"};
  static final int TILESET_COUNT = TILESETS.length;

  static int installedTilesets(File generation) {
    if (generation == null) return 0;
    File effects = new File(generation, "hd2/effect");
    if (frames(new File(effects, "water_normal_1.dds.grp"), false) == 0
        || frames(new File(effects, "water_normal_2.dds.grp"), false) == 0) return 0;

    int count = 0;
    File tilesets = new File(generation, "hd2/tileset");
    for (String name : TILESETS) {
      int tiles = frames(new File(tilesets, name + ".dds.vr4"), true);
      if (tiles == 0) continue;
      int masks = frames(new File(tilesets, name + "_mask.dds.grp"), true);
      if (masks > 0 && hasMapping(new File(tilesets, name + ".tmsk"), tiles, masks)) count++;
    }
    return count;
  }

  // Only inspect the container and first DDS header. Opening the settings screen must
  // not walk thousands of terrain frames or decompress textures as the renderer does.
  private static int frames(File file, boolean tileSized) {
    if (!file.isFile()) return 0;
    try (RandomAccessFile in = new RandomAccessFile(file, "r")) {
      long length = in.length();
      if (length < 148 || length > (64L << 20)) return 0;
      ByteBuffer header = ByteBuffer.allocate(148).order(ByteOrder.LITTLE_ENDIAN);
      in.readFully(header.array());
      int count = Short.toUnsignedInt(header.getShort(4));
      if (header.getInt(0) != length || header.getShort(6) != 0x1002
          || count == 0 || count > 16384 || length < 8L + count * 140L) return 0;
      int width = Short.toUnsignedInt(header.getShort(12));
      int height = Short.toUnsignedInt(header.getShort(14));
      int size = header.getInt(16);
      int maxFrameBytes = file.getName().endsWith(".vr4") ? 8192 : 1 << 20;
      if (header.getInt(8) != 0 || width == 0 || width > 512 || height == 0 || height > 512
          || (tileSized && (width != 64 || height != 64))
          || size < 128 || size > maxFrameBytes || length < 20L + size + (count - 1) * 140L
          || length > 20L + size + (count - 1) * (12L + maxFrameBytes)) return 0;
      // DDS starts at byte 20, after the group and frame descriptors.
      int format = header.getInt(20 + 84);
      if (header.getInt(20) != 0x20534444 || header.getInt(20 + 4) != 124
          || header.getInt(20 + 76) != 32 || header.getInt(20 + 12) != height
          || header.getInt(20 + 16) != width || (header.getInt(20 + 80) & 4) == 0
          || (format != 0x31545844 && format != 0x33545844 && format != 0x35545844)) return 0;
      int blockBytes = format == 0x31545844 ? 8 : 16;
      return size >= 128 + ((width + 3) / 4) * ((height + 3) / 4) * blockBytes ? count : 0;
    } catch (IOException invalid) {
      return 0;
    }
  }

  private static boolean hasMapping(File file, int tiles, int masks) {
    if (!file.isFile()) return false;
    try (RandomAccessFile in = new RandomAccessFile(file, "r")) {
      long size = in.length();
      if (size < 12 || size > (128 << 10)) return false;
      ByteBuffer map = ByteBuffer.allocate((int)size).order(ByteOrder.LITTLE_ENDIAN);
      in.readFully(map.array());
      if (map.getInt() != 0x544d534b || map.getShort() != 1) return false;
      int entries = Short.toUnsignedInt(map.getShort());
      if (entries > tiles || size != 8 + entries * 4) return false;
      BitSet seen = new BitSet(tiles);
      while (map.hasRemaining()) {
        int tile = Short.toUnsignedInt(map.getShort());
        int mask = Short.toUnsignedInt(map.getShort());
        if (tile >= tiles || mask >= masks || seen.get(tile)) return false;
        seen.set(tile);
      }
      return true;
    } catch (IOException invalid) {
      return false;
    }
  }
}
