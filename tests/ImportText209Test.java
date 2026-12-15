package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.util.*;

public final class ImportText209Test {
  public static void main(String[] args) throws Exception {
    Path catalog = Paths.get(args[0]), work = Paths.get(args[1]);
    Map<String,String[]> rows = new HashMap<>();
    for (String line : Files.readAllLines(catalog)) {
      String[] cells = line.split("\t", -1);
      rows.put(cells[0], cells);
    }
    PortText.load(Files.newInputStream(catalog));
    File full = Files.createDirectories(work.resolve("complete")).toFile();
    Files.createFile(new File(full, "source-build.info").toPath());
    File graphics = Files.createDirectories(work.resolve("graphics")).toFile();
    String[] codes = PortText.availableLanguages(false);
    for (int i = 0; i < codes.length; i++) {
      PortText.select(codes[i]);
      String heading = "Game data update required";
      if (!PortText.text(heading).equals(rows.get(heading)[i])) throw new AssertionError(codes[i] + " heading");
      for (File generation : Arrays.asList(null, graphics, full)) {
        String text = ImportGeneration160.explanation(generation);
        String[] lines = text.split("\n\n");
        for (int j = 0; j < lines.length; j++) {
          String[] localized = rows.get(lines[j]);
          if (localized == null || localized[i].isEmpty() || i > 0 && localized[i].equals(lines[j]))
            throw new AssertionError(codes[i] + " missing text: " + lines[j]);
          lines[j] = localized[i];
        }
        if (!PortText.text(text).equals(String.join("\n\n", lines))) throw new AssertionError(codes[i] + " explanation");
      }
      for (String reason : new String[]{"Invalid or oversized classic installation file","Classic installation data changed during import"}) {
        String file = "campaign/terran/terran12/staredit/scenario.chk";
        String message = "Import failed: " + reason + ": " + file;
        String expected = rows.get("Import failed")[i] + ": " + rows.get(reason)[i] + ": " + file;
        if (!PortText.text(message).equals(expected)) throw new AssertionError(codes[i] + " " + PortText.text(message));
      }
    }
    System.out.println("Passed all 9 UI locales for import errors and all three recovery messages.");
  }
}
