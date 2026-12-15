package org.openbw.androidtest;

import java.io.ByteArrayInputStream;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;

import static org.openbw.androidtest.RemasteredImport126Test.*;

/** Existing ZIP/folder compatibility plus the shared archive transaction boundary. */
public final class RemasteredImport128Test {
  static ArchiveImports.Source source(String name, byte[] bytes) {
    return new ArchiveImports.Source() {
      public String name() { return name; }
      public InputStream open() { return new ByteArrayInputStream(bytes); }
    };
  }
  static RemasteredPack.Source archive(File cache, ArchiveImports.Source... sources) {
    return RemasteredPack.archiveSource(Arrays.asList(sources), cache);
  }
  static RemasteredPack.ArchiveFile staged(File stage, String name, String physical) throws IOException {
    File file = new File(stage, physical); Files.createDirectories(file.getParentFile().toPath()); Files.write(file.toPath(), SPRITE);
    return new RemasteredPack.ArchiveFile(name, file, SPRITE.length);
  }
  static void failPrepared(String name, String... paths) throws Exception {
    File stage = root("prepared-" + name); List<RemasteredPack.ArchiveFile> files = new ArrayList<>();
    for (int i = 0; i < paths.length; ++i) files.add(staged(stage, paths[i], "file" + i));
    preservedFailure(name, (target, progress) -> RemasteredPack.stageArchive(files, null, target, progress), NO_CASC, VALIDATE, GO);
  }
  public static void main(String[] args) throws Exception {
    RemasteredImport127Test.main(args);
    File cache = root("archive-cache128");
    test("shared-archive-zip-keeps-all-normalization", () -> {
      File r = root("shared-valid128"); File previous = baseline(r);
      RemasteredPack.install(r, archive(cache, source("StarCraft.ZIP", zip("Backup/HD2/anim/MAIN_000.ANIM", "Backup/HD2/TileSet/Badlands.dds.vr4", "Backup/Font/BLIZZARD-REGULAR.TTF", "Backup/tileset/FOLIAGE.BIN", "Backup/unrelated.exe"))), NO_CASC, VALIDATE, GO);
      File chosen = Hd2SpritePack.current(r);
      need(previous.exists() && !chosen.equals(previous), "Shared ZIP replaced prior generation in place");
      need(new File(chosen, "font/blizzard-regular.ttf").isFile() && new File(chosen, "tileset/foliage.bin").isFile(), "Shared archive dropped presentation assets");
      need(!new File(chosen, "unrelated.exe").exists(), "Unrelated executable admitted");
    });
    test("data-only-zip-plus-separate-build-info", () -> {
      File r = root("data-companion128"); final boolean[] called = {false};
      RemasteredPack.Extractor casc = (input, output, progress) -> {
        need(new File(input, ".build.info").isFile(), "Companion metadata not moved into installation root");
        need(new File(input, "Data/data/data.000").isFile() && new File(input, "Data/config/ab/cd/hash").isFile(), "CASC structure changed");
        need(!new File(input, "nested").exists(), "Wrapper prefix not removed");
        put(output, "main_000.anim", SPRITE); called[0] = true; return 1;
      };
      RemasteredPack.install(r, archive(cache, source("Data.zip", zip("Nested/StarCraft/DATA/data/data.000", "Nested/StarCraft/DATA/config/AB/CD/hash")), source(".BUILD.INFO", SPRITE)), casc, VALIDATE, GO);
      need(called[0] && Hd2SpritePack.enabled(r), "Data/metadata archive did not activate");
    });
    test("prepared-files-move-without-expanded-copy", () -> {
      File stage = root("move-stage128"); RemasteredPack.ArchiveFile sprite = staged(stage, "Outer/HD2/anim/main_000.anim", "sprite");
      Object inode = Files.getAttribute(sprite.file.toPath(), "unix:ino");
      File r = root("move-result128");
      RemasteredPack.install(r, (target, progress) -> RemasteredPack.stageArchive(Arrays.asList(sprite), null, target, progress), NO_CASC, VALIDATE, GO);
      File output = new File(Hd2SpritePack.current(r), "main_000.anim");
      need(!sprite.file.exists() && inode.equals(Files.getAttribute(output.toPath(), "unix:ino")), "Expanded file was copied/repacked instead of moved");
    });
    test("already-normalized-flat-graphics-archive", () -> {
      File r = root("flat128"); RemasteredPack.install(r, archive(cache, source("graphics.zip", zip("graphics/main_000.anim", "graphics/images.rel", "graphics/font/font16.fnt"))), NO_CASC, VALIDATE, GO);
      need(new File(Hd2SpritePack.current(r), "images.rel").isFile(), "Flat pack metadata missing");
    });
    test("missing-build-info-preserves-previous-pack", () -> preservedFailure("missing-companion128", archive(cache, source("Data.zip", zip("Data/data/data.000"))), NO_CASC, VALIDATE, GO));
    test("internal-and-companion-build-info-rejected", () -> preservedFailure("duplicate-info128", archive(cache, source("Data.zip", zip("StarCraft/.build.info", "StarCraft/Data/data/data.000")), source(".build.info", SPRITE)), NO_CASC, VALIDATE, GO));
    test("metadata-without-archive-rejected", () -> preservedFailure("only-info128", archive(cache, source(".build.info", SPRITE)), NO_CASC, VALIDATE, GO));
    test("multiple-archives-rejected-before-reading", () -> {
      AtomicInteger reads = new AtomicInteger();
      ArchiveImports.Source a = new ArchiveImports.Source() { public String name(){return "one.zip";} public InputStream open(){reads.incrementAndGet();return new ByteArrayInputStream(new byte[0]);} };
      ArchiveImports.Source b = new ArchiveImports.Source() { public String name(){return "two.rar";} public InputStream open(){reads.incrementAndGet();return new ByteArrayInputStream(new byte[0]);} };
      preservedFailure("multiple-archive128", archive(cache,a,b), NO_CASC, VALIDATE, GO);
      need(reads.get()==0,"Ambiguous archive selection read archive data");
    });
    test("oversized-companion-rejected-before-large-archive-read", () -> {
      AtomicInteger reads = new AtomicInteger();
      ArchiveImports.Source data = new ArchiveImports.Source() { public String name(){return "Data.rar";} public InputStream open(){reads.incrementAndGet();return new ByteArrayInputStream(new byte[0]);} };
      preservedFailure("large-companion128", archive(cache,data,source(".build.info",new byte[(1<<20)+1])), NO_CASC, VALIDATE, GO);
      need(reads.get()==0,"Oversized metadata triggered large archive read");
    });
    test("cancel-shared-archive-precommit-preserves-old-pack", () -> preservedFailure("shared-cancel128", archive(cache,source("graphics.zip",zip("HD2/anim/main_000.anim","images.rel"))), NO_CASC, VALIDATE, (m,d,t)->!m.startsWith("Preparing Remastered")||d==0));
    test("wrapper-normalization-collisions-rejected", () -> failPrepared("alias128","HD2/anim/main_000.anim","main_000.anim"));
    test("multiple-extracted-graphics-roots-rejected", () -> failPrepared("roots128","one/HD2/anim/main_000.anim","two/HD2/anim/main_001.anim"));
    test("prepared-path-traversal-defense", () -> failPrepared("unsafe-prepared128","HD2/anim/main_000.anim","../outside"));
    test("prepared-symlink-defense", () -> {
      File stage = root("symlink-stage128"); File actual = new File(stage, "actual"); Files.write(actual.toPath(), SPRITE);
      File link = new File(stage, "link"); Files.createSymbolicLink(link.toPath(), actual.toPath());
      RemasteredPack.ArchiveFile file = new RemasteredPack.ArchiveFile("HD2/anim/main_000.anim",link,SPRITE.length);
      preservedFailure("link128",(target,progress)->RemasteredPack.stageArchive(Arrays.asList(file),null,target,progress),NO_CASC,VALIDATE,GO);
      need(actual.isFile(),"Symlink target was removed");
    });
    test("prepared-size-mismatch-defense", () -> {
      File stage = root("mismatch-stage128"); RemasteredPack.ArchiveFile file = staged(stage,"HD2/anim/main_000.anim","file");
      RemasteredPack.ArchiveFile bad = new RemasteredPack.ArchiveFile(file.name,file.file,file.size+1);
      preservedFailure("prepared-size128",(target,progress)->RemasteredPack.stageArchive(Arrays.asList(bad),null,target,progress),NO_CASC,VALIDATE,GO);
    });
    test("companion-cannot-select-two-data-roots", () -> {
      File stage = root("double-data-stage128"); List<RemasteredPack.ArchiveFile> files = Arrays.asList(staged(stage,"one/Data/data/data.000","one"),staged(stage,"two/Data/data/data.000","two"));
      RemasteredPack.ArchiveFile info = staged(stage,".build.info","info");
      preservedFailure("double-data128",(target,progress)->RemasteredPack.stageArchive(files,info,target,progress),NO_CASC,VALIDATE,GO);
    });
    test("shared-import-filter-retains-only-candidates", () -> {
      for(String name:new String[]{"Data/data/data.000","Outer/Data/config/ab/hash","Outer/.BUILD.INFO","Outer/HD2/anim/main_000.anim","Outer/font/font16.fnt","Outer/tileset/foliage.bin"})need(RemasteredPack.archiveCandidate(name,10),"Candidate missed: "+name);
      for(String name:new String[]{"StarCraft.exe","Outer/account.txt","Outer/ShadersGLSL/water.glsl","Outer/font/launch.exe"})need(!RemasteredPack.archiveCandidate(name,10),"Unrelated file selected: "+name);
      rejects(()->RemasteredPack.archiveCandidate("../HD2/anim/main_000.anim",10));
    });
    need(cache.listFiles()!=null&&cache.listFiles().length==0,"Shared compressed/extracted cache survived an import");
    System.out.println("RESULT {\"passed\":true,\"cases\":"+cases.size()+",\"singleExpandedCopy\":true,\"sharedZipCompatibility\":true,\"physicalAndroidTest\":false}");
  }
}
