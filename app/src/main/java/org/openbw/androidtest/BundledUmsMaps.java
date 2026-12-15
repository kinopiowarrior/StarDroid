package org.openbw.androidtest;

import android.content.res.AssetManager;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.HashSet;
import org.json.*;

/** Reads the optional map bundle; current releases bundle only the separate Weave resource. */
final class BundledUmsMaps {
  static void install(AssetManager assets, File files, File cache) throws IOException {
    byte[] manifest;
    try (InputStream input = assets.open("ums/manifest.json")) {
      ByteArrayOutputStream bytes = new ByteArrayOutputStream();
      byte[] block = new byte[4096]; int count;
      while ((count = input.read(block)) != -1) {
        if (bytes.size() + count > 65536) throw new IOException("Bundled map manifest is too large.");
        bytes.write(block, 0, count);
      }
      manifest = bytes.toByteArray();
    }
    try {
      JSONObject root = new JSONObject(new String(manifest, StandardCharsets.UTF_8));
      if (root.getInt("version") != 1) throw new IOException("Unsupported bundled map manifest.");
      JSONArray maps = root.getJSONArray("maps");
      if (maps.length() > 32) throw new IOException("Too many bundled maps.");
      HashSet<String> names = new HashSet<String>();
      for (int i = 0; i < maps.length(); i++) {
        JSONObject entry = maps.getJSONObject(i); String name = entry.getString("filename");
        if (!name.matches("[A-Za-z0-9_. -]+") || !names.add(name))
          throw new IOException("Invalid bundled map filename.");
        try (InputStream input = assets.open("ums/" + name)) {
          NativeMaps.installBundled(input, name, entry.getString("sha256"),
              entry.getLong("bytes"), files, cache);
        }
      }
    } catch (JSONException malformed) { throw new IOException("Invalid bundled map manifest.", malformed); }
  }
}
