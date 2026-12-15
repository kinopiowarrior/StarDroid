package org.openbw.androidtest;

import java.io.File;
import java.lang.reflect.Method;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Locale;

import static org.openbw.androidtest.RemasteredImport126Test.*;

/** Run the original transaction suite, then verify the expanded import contract. */
public final class RemasteredImport127Test {
  public static void main(String[] args) throws Exception {
    RemasteredImport126Test.main(new String[]{args[0]});
    List<String> corpus = Files.readAllLines(new File(args[1]).toPath(), StandardCharsets.UTF_8);
    Method assetPath = RemasteredPack.class.getDeclaredMethod("assetPath", String.class);
    assetPath.setAccessible(true);
    test("all-real-casc-output-paths-accepted", () -> {
      List<String> rejected = new ArrayList<>();
      for (String path : corpus)
        if (!path.equals(assetPath.invoke(null, path))) rejected.add(path);
      need(rejected.isEmpty(), "Native output paths rejected by ZIP importer: " + rejected);
    });
    test("all-casc-paths-survive-nested-uppercase-zip", () -> {
      List<String> entries = new ArrayList<>();
      for (String path : corpus) {
        String original = path.startsWith("main_") ? "HD2/anim/" + path : path;
        entries.add("My StarCraft/" + original.toUpperCase(Locale.ROOT));
      }
      File r = root("complete127"); File previous = baseline(r);
      RemasteredPack.Result result = install(r, zip(entries.toArray(new String[0])));
      File selected = Hd2SpritePack.current(r);
      need(result.sprites == 1 && previous.exists() && !previous.equals(selected), "Upgrade activation/retention failed");
      for (String path : corpus)
        need(Arrays.equals(Files.readAllBytes(new File(selected, path).toPath()), SPRITE), "Missing or altered ZIP entry: " + path);
    });
    test("existing-160-pack-stays-usable-without-reimport", () -> {
      File r = root("legacy160"); File previous = baseline(r);
      byte[] pointer = Files.readAllBytes(new File(r, "current").toPath());
      need(Hd2SpritePack.current(r).equals(previous), "Old generation not recognized");
      need(!new File(previous, "interstitials").exists(), "Fixture unexpectedly contains new assets");
      Hd2SpritePack.setEnabled(r, true); need(Hd2SpritePack.enabled(r), "Old generation cannot enable");
      Hd2SpritePack.setEnabled(r, false); need(!Hd2SpritePack.enabled(r), "Old generation cannot disable");
      need(Arrays.equals(pointer, Files.readAllBytes(new File(r, "current").toPath())), "Old generation pointer changed");
    });
    test("legacy-extracted-zip-needs-no-127-assets", () -> {
      File r = root("legacy-zip127");
      install(r, zip("HD2/anim/main_000.anim", "images.rel", "anim/main.lit"));
      need(Hd2SpritePack.enabled(r), "Legacy import was rejected for missing optional presentation assets");
    });
    test("new-asset-traversal-and-empty-components-rejected", () -> {
      for (String path : new String[]{
          "font/../outside.ttf", "interstitials//tr1010.webm", "interstitials/./tr1010.webm",
          "interstitials\\..\\outside.webm", "locales/enus/assets/rez/../../../../outside.txt",
          "sd/rez/../outside.ui.json", "tileset/../../outside.fol", "/font/a.ttf", "C:/font/a.ttf"}) {
        File r = Files.createTempDirectory(work.toPath(), "new-path-").toFile();
        rejects(() -> install(r, zip("HD2/anim/main_000.anim", path)));
        need(Hd2SpritePack.current(r) == null, "Unsafe new asset path became active");
      }
      need(!new File(work, "outside.ttf").exists(), "New asset escaped staging");
    });
    test("unknown-presentation-files-not-imported", () -> {
      String[] unknown = {"ShadersGLSL/water.glsl", "webui/dist/panel.js", "font/run.exe", "font/nested/a.ttf",
          "locales/en/assets/rez/a.txt", "locales/enus/assets/sound/a.wav", "locales/enus/assets/rez/nested/a.txt",
          "tileset/unrelated.fol", "interstitials/sounds/readme.txt", "rez/badnames.json"};
      String[] entries = new String[unknown.length + 1]; entries[0] = "HD2/anim/main_000.anim";
      System.arraycopy(unknown, 0, entries, 1, unknown.length);
      File r = root("unknown127"); install(r, zip(entries)); File selected = Hd2SpritePack.current(r);
      for (String path : unknown) need(!new File(selected, path.toLowerCase(Locale.ROOT)).exists(), "Unexpected file admitted: " + path);
    });
    test("new-font-case-aliases-rejected-preserving-old-pack", () ->
        preservedFailure("font-alias127", RemasteredPack.zipSource(new java.io.ByteArrayInputStream(
            zip("HD2/anim/main_000.anim", "font/BLIZZARD-REGULAR.TTF", "Font/blizzard-regular.ttf"))), NO_CASC, VALIDATE, GO));
    System.out.println("RESULT {\"passed\":true,\"cases\":" + cases.size()
        + ",\"assetPathsChecked\":" + corpus.size() + ",\"zip64Over4GiB\":true,\"physicalAndroidTest\":false}");
  }
}
