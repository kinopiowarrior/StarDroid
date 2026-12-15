#!/usr/bin/env python3
"""Check the real movie selector against a caller-owned retail SD and locale movie."""
import argparse
from pathlib import Path
import subprocess
import tempfile
from run_lobby_ui94 import method

SOURCE = Path(__file__).resolve().parents[1] / "app/src/main/java/org/openbw/androidtest"

HARNESS = """
package org.openbw.androidtest;
import java.io.File;
import java.nio.file.*;
import java.util.*;
class Hd2Movie { static void closeClassicResources140() {} }
class CinematicCatalog { static List<String> names() { return Collections.emptyList(); } }
class GameLocales149 {
  static String selected="enus";
  static List<File> mediaFiles(String path) { return Collections.emptyList(); }
  static String tag(String value) { return value; }
  static String textCode() { return selected; }
}
class ClassicHover210 {
  static final String MOVIE = "glue/mainmenu/multion.webm";
  static File install(Path pack, String path, String original) throws Exception {
    Path target = pack.resolve(path);
    Files.createDirectories(target.getParent());
    Files.copy(Paths.get(original),target,StandardCopyOption.REPLACE_EXISTING);
    return target.toFile();
  }
  static void check(File expected) {
    File actual = ClassicMovies140.file("Glue/MainMenu/MultiOn.smk");
    if (!Objects.equals(expected,actual)) throw new AssertionError("Expected "+expected+", selected "+actual);
  }
  public static void main(String[] args) throws Exception {
    Path pack = Paths.get(args[0]);
    File shared = install(pack, "classic-webm/"+MOVIE, args[1]);
    ClassicMovies140.configure(pack.toFile());
    check(null);
    File english = install(pack, "locales/enus/assets/sd/"+MOVIE, args[2]);
    check(english);
    GameLocales149.selected = "esmx";
    check(english);
    File spanish = install(pack, "locales/eses/assets/sd/"+MOVIE, args[2]);
    check(spanish);
    File mexican = install(pack, "locales/esmx/assets/sd/"+MOVIE, args[2]);
    check(mexican);
    Files.write(mexican.toPath(), new byte[]{0});
    check(spanish);
    Files.delete(spanish.toPath()); Files.delete(english.toPath());
    check(null);
    install(pack,"classic-webm/"+MOVIE,args[2]); check(shared);
    System.out.println("PASS Classic Multiplayer hover and language fallbacks");
  }
}
"""

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("shared_sd", type=Path)
    parser.add_argument("localized_sd", type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as raw:
        directory = Path(raw)
        utility = (SOURCE / "LocaleAvailability150.java").read_text()
        reader = method(utility.replace("  static File file(", "  public static File file("), "file")
        support = directory / "ClassicHover210.java"
        support.write_text(HARNESS + "\nclass LocaleAvailability150 {\n" + reader + "\n}")
        subprocess.run(["javac", "--release", "8", "-d", raw, str(SOURCE / "ClassicMovies140.java"), str(support)], check=True)
        subprocess.run(["java", "-cp", raw, "org.openbw.androidtest.ClassicHover210", str(directory / "pack"),
                        str(args.shared_sd.resolve()), str(args.localized_sd.resolve())], check=True)

if __name__ == "__main__":
    main()
