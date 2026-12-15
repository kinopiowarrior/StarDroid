package org.openbw.androidtest;
import java.io.*;
import java.nio.file.*;
import java.util.*;

public final class GraphicsStorage207Test {
  private static final RemasteredPack.Progress GO = (s, d, t) -> true;
  private static final Hd2SpritePack.Validator ONE = dir -> new File(dir, "main_001.anim").isFile() ? 1 : 0;
  private static final ImportedDataMove.Progress SILENT = (d, t) -> {};
  private static int checks;
  private static void check(boolean b,String message) { if (!b) throw new AssertionError(message); checks++; }
  private static File file(File dir, String tail, int size) throws IOException {
    File f = new File(dir, tail);
    Files.createDirectories(f.getParentFile().toPath());
    Files.write(f.toPath(), new byte[size]);
    return f;
  }
  private static void fail(Task run) throws Exception {
    try { run.go(); } catch (IOException expected) { checks++; return; }
    throw new AssertionError("Failure expected");
  }
  interface Task { void go() throws Exception; }

  public static void main(String[] args) throws Exception {
    File w = new File(args[0]), internal = new File(w,"phone"), sd = new File(w,"card"), backups = new File(w,"no-backup");
    sd.mkdirs(); internal.mkdirs(); backups.mkdirs();
    File older = GraphicsStorage207.destination(internal), target = GraphicsStorage207.destination(sd);
    File previous = new File(older,"pack-206");
    file(previous,"main_001.anim",51); file(previous,"classic-webm/intro.webm",123);
    Hd2SpritePack.select(older,previous,false);
    check(GraphicsStorage207.readRoot(sd,internal).equals(older),"206 split reads from internal");
    check(GraphicsStorage207.workRoot(sd,internal,backups).getParentFile().equals(sd),"SD work files");
    check(GraphicsStorage207.workRoot(internal,internal,backups).getParentFile().equals(backups),"internal private scratch");
    // A failed new import can't select the legacy generation name on the card.
    RemasteredPack.Source incoming = (dest, progress) -> { file(dest, ".build.info", 35); file(dest, "Data/data/data.000", 64); };
    RemasteredPack.Extractor extract = (i,o,p) -> {
      file(o, "main_001.anim", 75); file(o, "sd/tileset/platform.spk", 8); file(o, "locale-info149.json", 12); return 1;
    };
    RemasteredPack.Companion failingCommit = (g,p) -> new RemasteredPack.Prepared() {
      public String summary(){return "";} public void commit() throws IOException {throw new IOException("card failure");}
      public void close(){}
    };
    fail(() -> RemasteredPack.install(target,older,incoming,extract,ONE,GO,failingCommit));
    check(Hd2SpritePack.current(target)==null && GraphicsStorage207.readRoot(sd,internal).equals(older),"legacy rollback");
    check(Hd2SpritePack.current(older).equals(previous),"legacy pointer was not replaced");
    // Transaction staging and permanent generation on the card; reclaim the source before companion work.
    RemasteredPack.install(target,older,incoming,extract,ONE,GO,(g,p) -> {
      check(g.getParentFile().equals(target),"generation on selected volume");
      check(target.listFiles((parent,name) -> name.startsWith("import-")).length==0,"CASC scratch retired early");
      return null;
    });
    File newer=Hd2SpritePack.current(target);
    check(new File(newer,"main_001.anim").length()==75 && new File(newer,"classic-webm/intro.webm").length()==123,"SD content and retained Classic movie");
    check(GraphicsStorage207.readRoot(sd,internal).equals(target),"read SD after success");
    // Before preference commit, failure restores both old selections and preserves core files.
    file(sd,"mpq/STARDAT.MPQ",99);
    fail(() -> GraphicsStorage207.move(sd,internal,internal,()->{},()->{throw new IOException("cannot commit");},SILENT));
    check(Hd2SpritePack.current(older).equals(previous) && Hd2SpritePack.current(target).equals(newer),"rollback selections");
    check(new File(sd,"mpq/STARDAT.MPQ").isFile(),"source core still present");
    file(older,"move-abandoned/partial",1);
    GraphicsStorage207.move(sd,internal,internal,()->{},()->{},SILENT);
    check(!new File(older,"move-abandoned").exists(),"incomplete move reclaimed");
    check(new File(Hd2SpritePack.current(older),"main_001.anim").length()==75,"new active bytes restored on phone");
    check(Hd2SpritePack.current(target)==null && !newer.exists(),"source generation retired after verified move");
    check(new File(internal,"mpq/STARDAT.MPQ").length()==99,"core and HD move together");
    GraphicsStorage207.move(internal,sd,internal,()->{},()->{},SILENT);
    check(Hd2SpritePack.current(target)!=null && Hd2SpritePack.current(older)==null,"move back to SD");
    // Simulated card ejection while staging cannot affect source or preference.
    final int[] calls = {0}; final boolean[] activated={false};
    fail(() -> GraphicsStorage207.move(sd,internal,internal,()->{if(++calls[0]>1)throw new IOException("lost card");},()->activated[0]=true,SILENT));
    check(!activated[0] && Hd2SpritePack.current(target)!=null,"card loss retains source");
    // Preflight uses the supplied volume even with a very full internal volume.
    class Volume extends File {
      private final long free; int stats;
      Volume(long free) {super("test-volume"); this.free=free;}
      public long getUsableSpace(){stats++;return free;} public boolean isDirectory(){return true;}
    }
    Volume full=new Volume(1L<<20),room=new Volume(1L<<30);
    fail(()->RemasteredPack.requireSpace(full,16L<<20));
    RemasteredPack.requireSpace(room,16L<<20);
    ArchiveImports.SpaceWindow sample=new ArchiveImports.SpaceWindow(room);
    int before=room.stats;
    for(int i=0;i<1024;i++)sample.write(65536);
    check(room.stats-before==8,"eight actual disk space samples cover 64 MiB");
    fail(()->new ArchiveImports.SpaceWindow(full).write(1));
    System.out.println("PASS "+checks+" removable storage, rollback, compatible split roots and disk budget checks");
  }
}
