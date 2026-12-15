package org.openbw.androidtest;

import android.graphics.Bitmap;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;

/** Read only the active installation's title, before opening any menu or game data. */
final class ImportedTitle200 {
  private static final String CLASSIC_TITLE = "glue/title/title.pcx";
  private static final String HD_TITLE = "hd2/glue/title/title.dds";
  private static final String ART = "Title artwork";
  private static final String CAPTION = "Title caption";
  private static final String[] ARCHIVES = {"STARDAT.MPQ", "BROODAT.MPQ", "patch_rt.mpq"};

  static Bitmap load(File archives, File graphicsRoot, boolean expansion) {
    File edition = new File(archives, expansion ? ARCHIVES[1] : ARCHIVES[0]);
    if (!edition.isFile()) {
      LaunchTiming205.note(ART, "No edition archive for title");
      return null;
    }
    File directory;
    try (LaunchTiming205.Span ignored = LaunchTiming205.span(ART, "Resolve graphics selection")) {
      Hd2SpritePack.Selection selection = Hd2SpritePack.selection(graphicsRoot);
      directory = selection.enabled ? selection.renderDirectory() : null;
      LaunchTiming205.note(ART, directory == null ? "Classic selected; HD title skipped"
          : selection.carbot ? "Cartooned selected" : "Remastered selected");
    }
    if (directory != null) {
      File title = new File(directory, HD_TITLE);
      long size = title.length();
      if (size >= 128 && size <= 64L * 1024 * 1024 && title.isFile()) {
        try {
          byte[] bytes;
          try (LaunchTiming205.Span ignored = LaunchTiming205.span(ART, "Read HD title DDS");
               FileInputStream input = new FileInputStream(title)) {
            bytes = NativeData.read(input, 64 * 1024 * 1024);
          }
          LaunchTiming205.count(ART, "HD title bytes read", bytes.length);
          try (LaunchTiming205.Span ignored = LaunchTiming205.span(ART, "Decode HD title DDS")) {
            return RemasteredArt.decodeDds(bytes);
          }
        } catch (IOException | IllegalArgumentException unreadable) {
          LaunchTiming205.note(ART, "Damaged HD title; using Classic fallback");
        }
      } else {
        LaunchTiming205.note(ART, "HD title missing or invalid size; using Classic fallback");
      }
    }
    // The renderer holds this same lock throughout its JNI session, including teardown.
    long wait = LaunchTiming205.begin(ART, "Wait for native archive lock");
    synchronized (NativeSurface.class) {
      LaunchTiming205.end(ART, "Wait for native archive lock", wait);
      try {
        try (LaunchTiming205.Span ignored = LaunchTiming205.span(ART, "Open Classic edition archive")) {
          NativeBridge.open(10, edition.getAbsolutePath());
        }
        byte[] bytes;
        try (LaunchTiming205.Span ignored = LaunchTiming205.span(ART, "Read Classic title PCX")) {
          bytes = NativeBridge.asset(10, CLASSIC_TITLE);
        }
        if (bytes == null) {
          LaunchTiming205.note(ART, "Classic title missing");
          return null;
        }
        LaunchTiming205.count(ART, "Classic title bytes read", bytes.length);
        try (LaunchTiming205.Span ignored = LaunchTiming205.span(ART, "Decode Classic title PCX")) {
          return new NativeArt.PCX(bytes, false, -1).image;
        }
      } catch (RuntimeException unreadable) {
        LaunchTiming205.note(ART, "Classic title unreadable");
        return null;
      } finally {
        NativeBridge.open(10, "");
      }
    }
  }

  static NativeArt.Font caption201(File data, File cache) {
    long wait = LaunchTiming205.begin(CAPTION, "Wait for native archive lock");
    synchronized (NativeSurface.class) {
      LaunchTiming205.end(CAPTION, "Wait for native archive lock", wait);
      try {
        File mpqs = new File(data, "mpq");
        for (int i = 0; i < ARCHIVES.length; i++) {
          try (LaunchTiming205.Span ignored = LaunchTiming205.span(CAPTION, ARCHIVES[i])) {
            File file = new File(mpqs, ARCHIVES[i]);
            NativeBridge.open(i, file.isFile() ? file.getPath() : "");
          }
        }
        try (LaunchTiming205.Span ignored = LaunchTiming205.span(CAPTION, "Prepare and open interface bundle")) {
          File ui = NativeData.prepare(ProjectFiles.existing(data, InterfaceData.NAME), cache, "content0");
          NativeBridge.open(4, ui == null ? "" : ui.getPath());
        }
        NativeArt art = new NativeArt();
        for (String palette : new String[]{"palmm", "palnl"}) {
          try {
            int[] colors;
            try (LaunchTiming205.Span ignored = LaunchTiming205.span(CAPTION, "Read palette from background PCX")) {
              colors = art.pcxPalette("glue/" + palette + "/backgnd.pcx");
            }
            NativeArt.PCX tint;
            try (LaunchTiming205.Span ignored = LaunchTiming205.span(CAPTION, "Read and decode font tint PCX")) {
              tint = art.pcx("glue/" + palette + "/tfont.pcx", false, -1);
            }
            try (LaunchTiming205.Span ignored = LaunchTiming205.span(CAPTION, "Read and build game font")) {
              NativeArt.Font font = art.font("16", tint, colors, 1).presentation(false);
              LaunchTiming205.note(CAPTION, font.fallback ? "Styled system font"
                  : font.substitute == null ? "Original game font" : "Original substitute font");
              return font;
            }
          } catch (RuntimeException unavailable) {
            LaunchTiming205.count(CAPTION, "Unavailable palette attempts", 1);
          }
        }
      } catch (Exception unavailable) {
        // An incomplete import still needs a readable loading and recovery screen.
      } finally {
        try (LaunchTiming205.Span ignored = LaunchTiming205.span(CAPTION, "Close caption archives")) {
          for (int slot : new int[]{0, 1, 2, 4}) NativeBridge.open(slot, "");
        }
      }
      LaunchTiming205.note(CAPTION, "System title caption fallback");
      return null;
    }
  }

  private ImportedTitle200() {}
}
