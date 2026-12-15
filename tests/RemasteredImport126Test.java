package org.openbw.androidtest;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicReference;
import java.util.zip.CRC32;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;
import java.util.zip.ZipOutputStream;

public final class RemasteredImport126Test {
  interface Action { void run() throws Exception; }
  static final Map<String, Boolean> cases = new LinkedHashMap<>();
  static final byte[] SPRITE = "fixture-sprite".getBytes(StandardCharsets.UTF_8);
  static File work;
  static final RemasteredPack.Progress GO = (message, done, total) -> true;
  static final RemasteredPack.Extractor NO_CASC = (input, output, progress) -> {
    throw new AssertionError("An extracted graphics ZIP must not invoke the CASC reader");
  };
  static final Hd2SpritePack.Validator VALIDATE = directory -> {
    File sprite = new File(directory, "main_000.anim");
    if (!sprite.isFile() || !Arrays.equals(Files.readAllBytes(sprite.toPath()), SPRITE)) return 0;
    return 1;
  };

  static void need(boolean condition, String message) {
    if (!condition) throw new AssertionError(message);
  }
  static void test(String name, Action action) throws Exception {
    action.run(); cases.put(name, true); System.out.println("PASS " + name);
  }
  static void rejects(Action action) throws Exception {
    boolean failed = false;
    try { action.run(); } catch (IOException expected) { failed = true; }
    need(failed, "Expected an IOException");
  }
  static File root(String name) throws IOException {
    File directory = new File(work, name); Files.createDirectories(directory.toPath()); return directory;
  }
  static void put(File root, String name, byte[] bytes) throws IOException {
    File target = new File(root, name); Files.createDirectories(target.getParentFile().toPath());
    Files.write(target.toPath(), bytes);
  }
  static byte[] zip(String... names) throws IOException {
    ByteArrayOutputStream bytes = new ByteArrayOutputStream();
    try (ZipOutputStream out = new ZipOutputStream(bytes)) {
      for (String name : names) {
        ZipEntry entry = new ZipEntry(name); entry.setMethod(ZipEntry.STORED);
        byte[] data = name.endsWith("/") ? new byte[0] : SPRITE;
        CRC32 crc = new CRC32(); crc.update(data);
        entry.setSize(data.length); entry.setCompressedSize(data.length); entry.setCrc(crc.getValue());
        out.putNextEntry(entry); out.write(data); out.closeEntry();
      }
    }
    return bytes.toByteArray();
  }
  static RemasteredPack.Result install(File root, byte[] bytes) throws IOException {
    return RemasteredPack.install(root, RemasteredPack.zipSource(new ByteArrayInputStream(bytes)), NO_CASC, VALIDATE, GO);
  }
  static File baseline(File root) throws IOException {
    File previous = new File(root, "pack-baseline"); previous.mkdir();
    put(previous, "main_000.anim", SPRITE); Hd2SpritePack.select(root, previous, false);
    return previous;
  }
  static void intact(File root, File previous, byte[] pointer) throws IOException {
    need(Hd2SpritePack.current(root).equals(previous), "Selected generation changed after failure");
    need(Arrays.equals(Files.readAllBytes(new File(root, "current").toPath()), pointer), "Selection pointer changed");
    need(Arrays.equals(Files.readAllBytes(new File(previous, "main_000.anim").toPath()), SPRITE), "Previous artwork changed");
    for (File file : root.listFiles())
      need(!file.getName().startsWith("import-") && (!file.getName().startsWith("pack-") || file.equals(previous)), "Incomplete generation survived");
  }
  static void preservedFailure(String name, RemasteredPack.Source source, RemasteredPack.Extractor extractor,
                               Hd2SpritePack.Validator validator, RemasteredPack.Progress progress) throws Exception {
    File r = root(name), previous = baseline(r); byte[] pointer = Files.readAllBytes(new File(r, "current").toPath());
    rejects(() -> RemasteredPack.install(r, source, extractor, validator, progress));
    intact(r, previous, pointer);
  }
  static RemasteredPack.Source extracted() {
    return (target, progress) -> put(target, "main_000.anim", SPRITE);
  }
  static void le16(RandomAccessFile out, int value) throws IOException {
    out.write(value); out.write(value >>> 8);
  }
  static void le32(RandomAccessFile out, long value) throws IOException {
    le16(out, (int) value); le16(out, (int) (value >>> 16));
  }
  static void le64(RandomAccessFile out, long value) throws IOException {
    le32(out, value); le32(out, value >>> 32);
  }
  static File zip64(String name, long centralAt, long declaredCount) throws IOException {
    File archive = new File(work, name); byte[] path = "HD2/anim/main_000.anim".getBytes(StandardCharsets.UTF_8);
    CRC32 crc = new CRC32(); crc.update(SPRITE);
    try (RandomAccessFile out = new RandomAccessFile(archive, "rw")) {
      out.setLength(0);
      le32(out, 0x04034b50L); le16(out, 45); le16(out, 0); le16(out, 0); le16(out, 0); le16(out, 0);
      le32(out, crc.getValue()); le32(out, SPRITE.length); le32(out, SPRITE.length); le16(out, path.length); le16(out, 0);
      out.write(path); out.write(SPRITE);
      long central = centralAt == 0 ? out.getFilePointer() : centralAt; out.seek(central);
      le32(out, 0x02014b50L); le16(out, 45); le16(out, 45); le16(out, 0); le16(out, 0); le16(out, 0); le16(out, 0);
      le32(out, crc.getValue()); le32(out, SPRITE.length); le32(out, SPRITE.length); le16(out, path.length); le16(out, 0);
      le16(out, 0); le16(out, 0); le16(out, 0); le32(out, 0); le32(out, 0); out.write(path);
      long record = out.getFilePointer(), centralSize = record - central;
      le32(out, 0x06064b50L); le64(out, 44); le16(out, 45); le16(out, 45); le32(out, 0); le32(out, 0);
      le64(out, declaredCount); le64(out, declaredCount); le64(out, centralSize); le64(out, central);
      le32(out, 0x07064b50L); le32(out, 0); le64(out, record); le32(out, 1);
      le32(out, 0x06054b50L); le16(out, 0); le16(out, 0); le16(out, 0xffff); le16(out, 0xffff);
      le32(out, 0xffffffffL); le32(out, 0xffffffffL); le16(out, 0);
    }
    return archive;
  }

  public static void main(String[] args) throws Exception {
    work = new File(args[0]); Files.createDirectories(work.toPath());
    test("extracted-nested-uppercase-zip", () -> {
      File r = root("valid"); File previous = baseline(r);
      RemasteredPack.Result result = install(r, zip("My StarCraft/", "My StarCraft/HD2/", "My StarCraft/HD2/anim/", "My StarCraft/HD2/anim/main_000.anim", "My StarCraft/HD2/tileset/badlands.dds.vr4", "My StarCraft/HD2/game/consoles/protoss.dds.grp", "My StarCraft/portrait/tmarine/tmafid00.webm", "My StarCraft/glue/mainmenu.webm", "My StarCraft/glue/unrelated.txt", "My StarCraft/images.rel", "My StarCraft/unrelated.txt"));
      File selected = Hd2SpritePack.current(r);
      need(result.sprites == 1 && result.terrain && result.interfaceArt && result.portraits, "Result categories differ");
      need(Hd2SpritePack.enabled(r) && !selected.equals(previous) && previous.exists(), "New selection or previous retention failed");
      need(new File(selected, "images.rel").isFile() && !new File(selected, "unrelated.txt").exists(), "Metadata/irrelevant selection differs");
      need(new File(selected, "glue/mainmenu.webm").isFile() && !new File(selected, "glue/unrelated.txt").exists(), "Menu-video selection differs");
      need(new File(selected, "pack-info.txt").isFile(), "Pack description missing");
      Hd2SpritePack.setEnabled(r, false); need(!Hd2SpritePack.enabled(r), "Classic toggle failed");
      Hd2SpritePack.setEnabled(r, true); need(Hd2SpritePack.enabled(r), "Remastered toggle failed");
    });
    test("installation-zip-preserves-casc-structure", () -> {
      File r = root("installation");
      final boolean[] called = {false};
      RemasteredPack.Extractor reader = (input, output, progress) -> {
        need(new File(input, ".build.info").isFile(), "Build metadata missing");
        need(new File(input, "Data/data/data.000").isFile(), "CASC data structure changed");
        need(new File(input, "Data/config/ab/cd/hash").isFile(), "CASC configuration structure changed");
        need(!new File(input, "account.txt").exists(), "Unrelated installation file copied");
        put(output, "main_000.anim", SPRITE);
        put(output, "sd/tileset/platform.spk", SPRITE);
        put(output, "locale-info149.json", "{}".getBytes(StandardCharsets.US_ASCII));
        called[0] = true; return 1;
      };
      byte[] archive = zip("StarCraft/.build.info", "StarCraft/Data/data/data.000", "StarCraft/Data/config/AB/CD/hash", "StarCraft/account.txt");
      RemasteredPack.install(r, RemasteredPack.zipSource(new ByteArrayInputStream(archive)), reader, VALIDATE, GO);
      need(called[0] && Hd2SpritePack.enabled(r), "CASC extraction was not committed");
    });
    test("cancel-before-copy", () -> preservedFailure("cancel-start", RemasteredPack.zipSource(new ByteArrayInputStream(zip("HD2/anim/main_000.anim"))), NO_CASC, VALIDATE, (m,d,t) -> false));
    test("cancel-before-commit", () -> preservedFailure("cancel-end", extracted(), NO_CASC, VALIDATE, (m,d,t) -> !m.equals("Finishing import…")));
    test("source-read-failure", () -> preservedFailure("source-error", (target, progress) -> { put(target,"partial",SPRITE); throw new IOException("Disconnected source"); }, NO_CASC, VALIDATE, GO));
    test("casc-read-failure", () -> preservedFailure("casc-error", (target, progress) -> { put(target,".build.info",SPRITE); new File(target,"Data").mkdir(); }, (input, output, progress) -> { put(output,"main_000.anim",SPRITE); throw new IOException("Corrupt CASC"); }, VALIDATE, GO));
    test("invalid-sprite-validation", () -> preservedFailure("invalid-sprite", extracted(), NO_CASC, directory -> 0, GO));
    test("validation-io-failure", () -> preservedFailure("validation-error", extracted(), NO_CASC, directory -> { throw new IOException("Invalid texture"); }, GO));
    test("missing-data-folder", () -> preservedFailure("missing-data", (target, progress) -> put(target,".build.info",SPRITE), NO_CASC, VALIDATE, GO));
    test("oversized-installation-metadata-rejected", () -> {
      ByteArrayOutputStream bytes = new ByteArrayOutputStream();
      try (ZipOutputStream out = new ZipOutputStream(bytes)) {
        out.putNextEntry(new ZipEntry("StarCraft/.build.info"));
        out.write(new byte[(1 << 20) + 1]); out.closeEntry();
        out.putNextEntry(new ZipEntry("StarCraft/Data/data/data.000"));
        out.write(SPRITE); out.closeEntry();
      }
      preservedFailure("large-build-info", RemasteredPack.zipSource(new ByteArrayInputStream(bytes.toByteArray())), NO_CASC, VALIDATE, GO);
    });
    test("thread-interruption-preserves-pack", () -> {
      try { Thread.currentThread().interrupt(); preservedFailure("interrupted", extracted(), NO_CASC, VALIDATE, GO); }
      finally { Thread.interrupted(); }
    });
    test("stale-generation-cleanup-preserves-unrelated-files", () -> {
      File r = root("cleanup"); File previous = baseline(r);
      put(new File(r,"pack-stale"), "old", SPRITE); put(new File(r,"import-stale"), "partial", SPRITE); put(r,"notes.txt",SPRITE);
      install(r, zip("HD2/anim/main_000.anim"));
      need(previous.exists() && new File(r,"notes.txt").isFile(), "Previous or unrelated data removed");
      need(!new File(r,"pack-stale").exists() && !new File(r,"import-stale").exists(), "Stale transaction not cleaned");
    });
    test("traversal-absolute-drive-paths-rejected", () -> {
      for (String path : new String[]{"../outside", "/outside", "C:/outside", "HD2/../outside", "HD2\\..\\outside", "HD2/./outside"}) {
        File r = Files.createTempDirectory(work.toPath(),"bad-path-").toFile();
        rejects(() -> install(r, zip("HD2/anim/main_000.anim", path)));
        need(Hd2SpritePack.current(r) == null, "Unsafe archive became active");
      }
      need(!new File(work,"outside").exists(), "Path traversal wrote outside staging");
    });
    test("case-folded-duplicate-rejected", () -> preservedFailure("duplicates", RemasteredPack.zipSource(new ByteArrayInputStream(zip("HD2/anim/main_000.anim", "hd2/anim/MAIN_000.ANIM"))), NO_CASC, VALIDATE, GO));
    test("multiple-installations-rejected", () -> rejects(() -> install(root("multiple-installs"), zip("One/.build.info", "Two/.build.info", "One/Data/data/data.000"))));
    test("multiple-graphics-folders-rejected", () -> rejects(() -> install(root("multiple-graphics"), zip("One/HD2/anim/main_000.anim", "Two/HD2/anim/main_001.anim"))));
    test("truncated-zip-rejected", () -> {
      byte[] archive = zip("HD2/anim/main_000.anim");
      rejects(() -> install(root("truncated"), Arrays.copyOf(archive, archive.length-7)));
    });
    test("damaged-entry-crc-rejected", () -> {
      byte[] archive = zip("HD2/anim/main_000.anim"); int nameLength = (archive[26]&255)|((archive[27]&255)<<8);
      archive[30+nameLength] ^= 1;
      preservedFailure("crc", RemasteredPack.zipSource(new ByteArrayInputStream(archive)), NO_CASC, VALIDATE, GO);
    });
    test("copy-size-and-length-bounds", () -> {
      File r=root("copy-bounds");
      rejects(() -> RemasteredPack.copy(new ByteArrayInputStream(SPRITE),new File(r,"too-long"),-1,2,GO,"copy",0,0,null));
      rejects(() -> RemasteredPack.copy(new ByteArrayInputStream(SPRITE),new File(r,"short"),SPRITE.length+1,100,GO,"copy",0,0,null));
      CRC32 crc = new CRC32(); long count=RemasteredPack.copy(new ByteArrayInputStream(SPRITE),new File(r,"good"),SPRITE.length,SPRITE.length,GO,"copy",0,SPRITE.length,crc);
      need(count==SPRITE.length && Arrays.equals(Files.readAllBytes(new File(r,"good").toPath()),SPRITE),"Valid copy differs");
    });
    test("storage-reserve-and-overflow-bounds", () -> {
      File low = new File(work.getPath()) { @Override public long getUsableSpace(){return RemasteredPack.SPACE_RESERVE-1;} };
      rejects(() -> RemasteredPack.requireSpace(low,0));
      File enough = new File(work.getPath()) { @Override public long getUsableSpace(){return RemasteredPack.MAX_BYTES+RemasteredPack.SPACE_RESERVE;} };
      RemasteredPack.requireSpace(enough,RemasteredPack.MAX_BYTES);
      rejects(() -> RemasteredPack.requireSpace(enough,RemasteredPack.MAX_BYTES+1));
      rejects(() -> RemasteredPack.requireSpace(enough,-1));
    });
    test("zip64-small-import", () -> {
      File archive=zip64("forced-zip64.zip",0,1); ZipImportBounds.check(archive,100000,RemasteredPack.MAX_BYTES);
      install(root("zip64-import"),Files.readAllBytes(archive.toPath()));
    });
    test("zip64-real-offset-over-four-gib", () -> {
      File archive=zip64("sparse-zip64.zip",(1L<<32)+4096,1);
      try {
        ZipImportBounds.check(archive,100000,RemasteredPack.MAX_BYTES);
        try(ZipFile z=new ZipFile(archive)) { need(z.size()==1,"ZIP64 entry count"); need(z.getEntry("HD2/anim/main_000.anim").getSize()==SPRITE.length,"ZIP64 size"); }
      } finally { need(archive.delete(),"Sparse test archive cleanup failed"); }
    });
    test("zip64-oversized-entry-count-rejected", () -> {
      File archive=zip64("many-zip64.zip",0,100001);
      rejects(() -> ZipImportBounds.check(archive,100000,RemasteredPack.MAX_BYTES));
    });
    test("central-directory-inconsistency-rejected", () -> {
      byte[] archive=zip("HD2/anim/main_000.anim"); archive[archive.length-22+10]=2;
      File p=new File(work,"bad-count.zip");Files.write(p.toPath(),archive);
      rejects(() -> ZipImportBounds.check(p,100000,RemasteredPack.MAX_BYTES));
    });
    test("oversized-name-rejected-before-ZipFile", () -> {
      byte[] archive=zip("HD2/anim/main_000.anim",new String(new char[1025]).replace('\0','x'));
      File p=new File(work,"long-name.zip");Files.write(p.toPath(),archive);
      rejects(() -> ZipImportBounds.check(p,100000,RemasteredPack.MAX_BYTES));
    });
    test("concurrent-imports-serialize-generations", () -> {
      File r=root("concurrent");baseline(r);CountDownLatch firstEntered=new CountDownLatch(1),releaseFirst=new CountDownLatch(1),secondCopied=new CountDownLatch(1);
      AtomicReference<Throwable> error=new AtomicReference<>();
      Thread a=new Thread(() -> {try {RemasteredPack.install(r,(target,progress)->{firstEntered.countDown();try{need(releaseFirst.await(10,TimeUnit.SECONDS),"First release timed out");}catch(InterruptedException e){throw new IOException(e);}put(target,"main_000.anim",SPRITE);},NO_CASC,VALIDATE,GO);}catch(Throwable e){error.set(e);}});
      Thread c=new Thread(() -> {try {RemasteredPack.install(r,(target,progress)->{secondCopied.countDown();put(target,"main_000.anim",SPRITE);},NO_CASC,VALIDATE,GO);}catch(Throwable e){error.set(e);}});
      a.start();need(firstEntered.await(10,TimeUnit.SECONDS),"First copy never started");c.start();
      need(!secondCopied.await(100,TimeUnit.MILLISECONDS),"Second source ran during first transaction");releaseFirst.countDown();a.join(10000);c.join(10000);
      need(!a.isAlive()&&!c.isAlive()&&error.get()==null,"Concurrent import failed: "+error.get());
      need(Hd2SpritePack.enabled(r),"Final selection disabled");int generations=0;for(File f:r.listFiles())if(f.getName().startsWith("pack-"))generations++;
      need(generations==2,"Current and previous generation retention differs");
    });
    System.out.println("RESULT {\"passed\":true,\"cases\":"+cases.size()+",\"zip64Over4GiB\":true,\"physicalAndroidTest\":false}");
  }
}
