package org.openbw.androidtest;
import java.nio.file.Files;
import java.nio.file.Paths;

public final class EudAdmission95Test {
  public static void main(String[] args) throws Exception {
    if (args.length != 2) throw new AssertionError("Expected disabled-zero and ordinary-zero CHKs");
    NativeMapInfo disabled = NativeMapInfo.parse(Files.readAllBytes(Paths.get(args[0])));
    NativeMapInfo terminator = NativeMapInfo.parse(Files.readAllBytes(Paths.get(args[1])));
    if (disabled.eudWarning.isEmpty()) throw new AssertionError("EUD after a disabled zero action was missed");
    if (!terminator.eudWarning.isEmpty()) throw new AssertionError("EUD after a normal zero terminator was scanned");
    System.out.println("PASS 2 metadata checks: disabled-zero action skipped, ordinary zero terminates");
  }
}
