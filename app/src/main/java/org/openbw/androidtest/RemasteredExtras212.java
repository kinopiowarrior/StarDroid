package org.openbw.androidtest;

import java.io.File;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Set;

/** One view of the selected import for the graphics controls and installed-content rows. */
final class RemasteredExtras212 {
  final Hd2SpritePack.Selection selection;
  final int spriteCount;
  final int buildingSkins;
  final int waterTilesets;
  final List<ConsoleSkin211> installedConsoleSkins;
  final List<ConsoleSkin211> consoleSkins;

  static RemasteredExtras212 inspect(File root, Set<String> sprites) {
    return new RemasteredExtras212(Hd2SpritePack.selection(root), sprites);
  }

  private RemasteredExtras212(Hd2SpritePack.Selection selection, Set<String> sprites) {
    this.selection = selection;
    File generation = selection.directory;
    spriteCount = Hd2SpritePack.countInstalledSprites(generation, sprites);
    buildingSkins = Hd2SpritePack.installedStructureSkins(generation);
    waterTilesets = AnimatedWater212.installedTilesets(generation);
    installedConsoleSkins = availableConsoles(generation);
    consoleSkins = selection.carbot ? availableConsoles(selection.renderDirectory()) : installedConsoleSkins;
  }

  boolean imported() {
    return selection.directory != null;
  }

  private static List<ConsoleSkin211> availableConsoles(File directory) {
    List<ConsoleSkin211> available = new ArrayList<>();
    if (directory != null) {
      for (ConsoleSkin211 skin : ConsoleSkin211.values()) {
        if (skin.available(directory)) available.add(skin);
      }
    }
    return Collections.unmodifiableList(available);
  }
}
