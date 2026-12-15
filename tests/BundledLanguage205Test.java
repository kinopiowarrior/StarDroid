package org.openbw.androidtest;

import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;

public final class BundledLanguage205Test {
  private static void require(boolean ok) {
    if (!ok) throw new AssertionError("Bundled UI language startup regression");
  }

  public static void main(String[] args) throws Exception {
    Path table = Paths.get(args[0]);
    String key = "Tap to continue";
    String[] translations = Files.readAllLines(table).stream()
        .filter(line -> line.startsWith(key + "\t")).findFirst().get().split("\t", -1);
    int[] opens = {0};
    Runnable load = () -> {
      opens[0]++;
      try { PortText.load(Files.newInputStream(table)); }
      catch (IOException failure) { throw new AssertionError(failure); }
    };
    PortText.setTableLoader(load);
    PortText.select("en-US");
    require(opens[0] == 0 && PortText.known(key).equals(key) && PortText.text(key).equals(key));
    String[] codes = PortText.availableLanguages(false);
    for (int i = 1; i < codes.length; i++) {
      PortText.select(codes[i]);
      require(opens[0] == 1 && PortText.text(key).equals(translations[i])
          && PortText.known(key).equals(translations[i]));
    }
    PortText.setTableLoader(load);
    PortText.select("en");
    PortText.select("ja");
    require(opens[0] == 1 && PortText.text(key).equals(translations[8]));
    System.out.println("PASS English cold start, eight language switches, one table read across recreation");
  }
}
