package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

public final class ArchiveCompat197Test {
  public static void main(String[] args) throws Exception {
    Path root = Paths.get(args[0]);
    int verified = 0;
    for (String line : Files.readAllLines(root.resolve("scenarios.tsv"))) {
      String[] fields = line.split("\t", -1);
      File map = root.resolve(fields[0] + ".scx").toFile();
      byte[] scenario = Files.readAllBytes(root.resolve(fields[0] + ".chk"));
      boolean accepted = !fields[1].equals("reject");
      NativeMapInfo info;
      try {
        info = NativeMapInfo.parse(scenario, StandardCharsets.UTF_8);
      } catch (IOException exception) {
        if (accepted || !exception.getMessage().contains("Truncated map records")) throw exception;
        verified++;
        continue;
      }
      if (!accepted) throw new AssertionError("Unexpected acceptance " + fields[0]);
      NativeScenarioText text = new NativeScenarioText(scenario, NativeMapInfo.scan(scenario), StandardCharsets.UTF_8);
      if (!info.title.equals(fields[1]) || !text.text(1).equals(fields[1])) {
        throw new AssertionError(fields[0] + " expected '" + fields[1] + "' got '" + info.title + "'");
      }
      NativeMapCatalog113.remember(map, info);
      NativeMapCatalog113.Entry entry = NativeMapCatalog113.read(map);
      boolean classic = fields[2].equals("1");
      List<NativeMapCatalog113.Entry> items = Collections.singletonList(entry);
      if (NativeMapCatalog113.filter(items, 0, 0, false).contains(map) != classic
          || !NativeMapCatalog113.filter(items, 0, 0, true).contains(map)) {
        throw new AssertionError("Incorrect edition filtering " + fields[0]);
      }
      verified++;
    }
    for (String name : Files.readAllLines(root.resolve("envelopes.txt"))) {
      File original = root.resolve(name + ".scx").toFile();
      NativeMapArchive.Plan plan = NativeMapArchive.inspect(original, 1024 * 1024);
      ByteArrayOutputStream buffer = new ByteArrayOutputStream();
      NativeMapArchive.write(original, plan, buffer);
      File copy = root.resolve(name + "-copy.scx").toFile();
      NativeMapArchive.restore(new ByteArrayInputStream(buffer.toByteArray()), plan.bytes, 1024 * 1024, copy);
      if (!Arrays.equals(Files.readAllBytes(original.toPath()), Files.readAllBytes(copy.toPath())))
        throw new AssertionError("Envelope changed " + name);
      verified++;
    }
    System.out.println("PASS " + verified + " Java map filter, text, and archive cases");
  }
}
