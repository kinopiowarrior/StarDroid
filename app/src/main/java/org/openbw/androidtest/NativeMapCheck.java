package org.openbw.androidtest;
import java.io.IOException;
final class NativeMapCheck {
  static int u16(byte[] b, int p) { return (b[p]&255) | (b[p+1]&255)<<8; }
  static void validate(byte[] chk) throws IOException {
    NativeMapInfo.parse(chk);
  }
  static void validateMelee(byte[] chk) throws IOException {
    if (!NativeMapInfo.parse(chk).meleeCompatible)
      throw new IOException("This map has no start locations. Choose Use Map Settings.");
  }
}
