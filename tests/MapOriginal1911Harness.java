package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.util.Arrays;
import org.json.*;

/** Exercise the real Java lobby map cache against caller-supplied protected maps. */
public final class MapOriginal1911Harness {
  private static void require(boolean value, String why) {
    if (!value) throw new AssertionError(why);
  }
  public static void main(String[] args) throws Exception {
    boolean baseline = args[0].equals("baseline");
    JSONArray rows = new JSONArray(); int checks = 0;
    for (int i = 2; i < args.length; i++) {
      File input = new File(args[i]); byte[] original = Files.readAllBytes(input.toPath());
      JSONObject row = new JSONObject(); row.put("name", input.getName());
      try {
        NativeMapArchive.Plan plan = NativeMapArchive.inspect(input, NearbyProtocol.MAX_MAP + 1024*1024);
        require(!baseline, "Baseline unexpectedly accepts protected map");
        require(plan.length == original.length && plan.bytes > 0, "Invalid archive plan");
        row.put("inspect", "accepted"); row.put("plannedBytes", plan.bytes);
      } catch (IOException error) {
        require(baseline && "Mission archive has invalid bounds".equals(error.getMessage()), "Unexpected inspect result: " + error);
        row.put("inspect", error.getMessage());
      }
      checks++;
      File directory = new File(args[1], "map" + (i-2));
      require(directory.mkdirs(), "Fresh cache directory required");
      File destination = new File(directory, "nearby-map.mpq");
      byte[] previous = {12, 13, 14, 15}; Files.write(destination.toPath(), previous);
      try {
        File result = NativeData.nearbyMap(original, directory);
        require(!baseline, "Baseline unexpectedly accepts lobby map");
        require(result.equals(destination), "Unexpected cache destination");
        require(Arrays.equals(original, Files.readAllBytes(result.toPath())), "Map bytes changed in lobby cache");
        row.put("nearby", "accepted"); row.put("byteExactCache", true);
      } catch (IOException error) {
        require(baseline && "Mission archive has invalid bounds".equals(error.getMessage()), "Unexpected nearby result: " + error);
        require(Arrays.equals(previous, Files.readAllBytes(destination.toPath())), "Rejected import replaced prior cache");
        row.put("nearby", error.getMessage()); row.put("priorCachePreserved", true);
      }
      checks++;
      require(!new File(directory, "nearby-map.pending").exists(), "Temporary file left behind");
      require(Arrays.equals(original, Files.readAllBytes(input.toPath())), "Original map was changed");
      checks += 2; row.put("pendingRemoved", true); rows.put(row);
    }
    JSONObject result = new JSONObject(); result.put("passed", true); result.put("checks", checks); result.put("maps", rows);
    System.out.println(result.toString(2));
  }
}
