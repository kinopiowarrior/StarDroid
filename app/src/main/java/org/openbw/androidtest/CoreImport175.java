package org.openbw.androidtest;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.LinkOption;

/** The 1.9 refresh is satisfied only by newly committed core game archives. */
final class CoreImport175 {
  static final String RECEIPT = "mpq/stardroid-core-import.txt";
  static final String[] CORE = {"STARDAT.MPQ", "BROODAT.MPQ", "patch_rt.mpq"};
  private static final String MAGIC = "StarDroid core import 1.9\n";

  private static int read(File directory) {
    File mpq = new File(directory, "mpq"), receipt = new File(directory, RECEIPT);
    try {
      if (!Files.isDirectory(mpq.toPath(), LinkOption.NOFOLLOW_LINKS)
          || !Files.isRegularFile(receipt.toPath(), LinkOption.NOFOLLOW_LINKS)
          || receipt.length() != MAGIC.length() + 2) return 0;
      String text = new String(Files.readAllBytes(receipt.toPath()), StandardCharsets.US_ASCII);
      if (!text.startsWith(MAGIC) || text.charAt(MAGIC.length()+1) != '\n') return 0;
      int mask = text.charAt(MAGIC.length()) - '0';
      return mask >= 1 && mask <= 7 ? mask : 0;
    } catch (IOException | RuntimeException unreadable) { return 0; }
  }

  static boolean current(File directory) {
    if (read(directory) != 7) return false;
    for (String name : CORE) {
      File file = new File(directory, "mpq/" + name);
      if (!Files.isRegularFile(file.toPath(), LinkOption.NOFOLLOW_LINKS) || file.length() < 32) return false;
    }
    return true;
  }

  /** Stage the receipt with the archives, so cancellation/rollback cannot unlock play. */
  static void stage(File existing, File output) throws IOException {
    int added = 0;
    for (int i = 0; i < CORE.length; i++) {
      File file = new File(output, "mpq/" + CORE[i]);
      if (Files.isRegularFile(file.toPath(), LinkOption.NOFOLLOW_LINKS) && file.length() >= 32) added |= 1 << i;
    }
    if (added == 0) return;
    File receipt = new File(output, RECEIPT);
    if (Files.exists(receipt.toPath(), LinkOption.NOFOLLOW_LINKS)) throw new IOException("Unexpected staged import receipt.");
    try (FileOutputStream out = new FileOutputStream(receipt)) {
      out.write((MAGIC + (read(existing) | added) + "\n").getBytes(StandardCharsets.US_ASCII));
      out.getFD().sync();
    }
  }
  private CoreImport175() {}
}
