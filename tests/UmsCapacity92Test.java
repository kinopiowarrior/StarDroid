package org.openbw.androidtest;
import java.nio.file.*;
import java.util.*;
import static org.openbw.androidtest.UmsMapInfo89Test.*;

/** Production metadata checks; capacity notices never reject a valid archive. */
public final class UmsCapacity92Test {
  static byte[] units(int count, int type, int owner, int x, int y) {
    byte[] out = new byte[count * 36];
    for (int p = 0; p < out.length; p += 36) {
      put16(out, p + 4, x); put16(out, p + 6, y); put16(out, p + 8, type); out[p + 16] = (byte)owner;
    }
    return out;
  }
  public static void main(String[] args) throws Exception {
    checks = 0; byte[] dim = dimensions(64, 64);
    for (int n : new int[]{1699, 1700, 1701}) {
      byte[] chk = join(dim, section("UNIT", units(n, 0, 0, 128, 128)));
      NativeMapCheck.validate(chk); NativeMapInfo map = NativeMapInfo.parse(chk);
      check(map.placedUnitCount == n, "Authored placement count changed");
      check(map.unsupportedFeatures.isEmpty() == (n <= 1700), "Capacity boundary warning wrong");
    }
    byte[] padding = join(units(3000, 214, 0, 128, 128), units(3000, 65535, 8, 128, 128),
        units(3000, 228, 0, 128, 128), units(3000, 0, 12, 128, 128),
        units(3000, 0, 0, 2048, 128), units(3000, 0, 0, 128, 2048), units(3000, 0, 0, 65535, 65535));
    NativeMapInfo map = NativeMapInfo.parse(join(dim, section("UNIT", units(1700, 0, 0, 128, 128)), section("UNIT", padding)));
    check(map.placedUnitCount == 1700 && map.unsupportedFeatures.isEmpty(), "Starts, invalid markers/owners or off-map padding caused a warning");
    map = NativeMapInfo.parse(join(dim, section("UNIT", units(850, 98, 8, 128, 128)), section("UNIT", units(851, 87, 8, 128, 128))));
    check(map.placedUnitCount == 1701 && map.unsupportedFeatures.contains("1,700"), "Repeated UNIT sections or P9 units were dropped");
    check(map.unsupportedFeatures.contains("may") && map.unsupportedFeatures.contains("Closing player slots"), "Advisory incorrectly guarantees a failed load");
    check(!map.unsupportedFeatures.contains("trigger types"), "Capacity notice falsely labels ordinary triggers unsupported");
    map = NativeMapInfo.parse(join(dim, section("UNIT", units(1701, 0, 0, 128, 128)), section("TRIG", trigger(22, 60))));
    check(map.unsupportedFeatures.contains("trigger types") && map.unsupportedFeatures.contains("1,700"), "Capacity notice overwrote existing compatibility text");
    for (String path : args) {
      byte[] original = Files.readAllBytes(Paths.get(path)); String before = sha(original);
      map = NativeMapInfo.parse(original); NativeMapCheck.validate(original);
      check(map.placedUnitCount == 2248, "Uploaded Lurker map authored placement count changed");
      check(map.unsupportedFeatures.contains("2248") && map.unsupportedFeatures.contains("1,700"), "Uploaded map capacity notice missing");
      check(before.equals(sha(original)) && Arrays.equals(original, Files.readAllBytes(Paths.get(path))), "Metadata validation modified map data");
      System.out.println("MAP " + Paths.get(path).getFileName() + " placed=" + map.placedUnitCount + " | " + map.unsupportedFeatures);
    }
    System.out.println("PASS " + checks + " capacity92 checks; advisory only, original map bytes retained");
  }
}
