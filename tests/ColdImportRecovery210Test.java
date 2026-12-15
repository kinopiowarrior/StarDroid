package org.openbw.androidtest;

import java.io.File;
import java.nio.file.Files;
import java.nio.file.Path;

public final class ColdImportRecovery210Test {
  private static void check(boolean ok, String message) { if (!ok) throw new AssertionError(message); }
  private static Path put(Path dir, String relative) throws Exception {
    Path file=dir.resolve(relative);
    Files.createDirectories(file.getParent());
    return Files.write(file,new byte[]{1});
  }
  public static void main(String[] args) throws Exception {
    Path base=Files.createTempDirectory("sd210"), data=base.resolve("card"), app=base.resolve("internal");
    Path graphics=data.resolve("hd2-unit-sprites"), work=data.resolve("archive-work"), cache=app.resolve("cache");
    Path active=Files.createDirectories(graphics.resolve("pack-10"));
    ImportGeneration160.committed(active.toFile(), true);
    Hd2SpritePack.select(graphics.toFile(),active.toFile(),true);
    File engine=NativeCache.engineDirectory(data.toFile(), app.toFile(), cache.toFile());
    check(engine.getParentFile().equals(data.toFile()),"archive cache belongs to selected card");
    Path installed=put(data,"mpq/STARDAT.MPQ");
    Path oldMap=put(cache,"native-mpq/nearby-maps/keep"),oldArchive=put(cache,"native-mpq/content2.mpq");
    Path oldGeneration=put(graphics,"pack-9/sprites/asset"),partial=put(graphics,"import-123/asset");
    Path extracted=put(work,"archive-import-1234/data");Path newPartial=put(work,"archive-import-not-ours/data");
    Path retired=put(work,"retired-import-210-00000000-0000-4000-8000-000000000001/tmp");
    Path sentinel=put(app,"keep");Files.createSymbolicLink(partial.resolveSibling("link"),sentinel);
    ImportRecovery210.run(data.toFile(),graphics.toFile(),work.toFile(),cache.toFile(),engine);
    check(active.toFile().equals(Hd2SpritePack.current(graphics.toFile())),"selected generation preserved");
    check(!Files.exists(oldGeneration)&&!Files.exists(partial)&&!Files.exists(extracted),"staging detached before return");
    check(Files.exists(installed)&&Files.exists(oldMap)&&Files.exists(sentinel)&&Files.exists(newPartial),"game data and user files preserved");
    check(!Files.exists(oldArchive),"obsolete internal archive reclaimed");
    for(int i=0;Files.exists(retired)&&i<200;i++) Thread.sleep(10);
    check(!Files.exists(retired),"cleanup resumed after loss of previous process");
    Path pointer=graphics.resolve("current");
    Files.write(pointer,new byte[]{0});Path preserve=put(graphics,"pack-9/pack-info.txt");
    ImportRecovery210.run(data.toFile(),graphics.toFile(),work.toFile(),cache.toFile(),engine);
    check(Files.exists(preserve)&&Files.exists(active),"broken pointer preserves recoverable packs");
    Files.delete(pointer);
    ImportRecovery210.run(data.toFile(),graphics.toFile(),work.toFile(),cache.toFile(),engine);
    check(Files.exists(preserve)&&Files.exists(active),"missing pointer preserves completed packs");
    Path cachedMusic=put(engine.toPath(),"content1.mpq"), transferredMap=put(engine.toPath(),"saved-map.mpq");
    NativeCache.discardDerivedArchives(engine);
    check(!Files.exists(cachedMusic)&&Files.exists(transferredMap),"moving back to internal retires only rebuildable archives on the card");
    check(NativeCache.engineDirectory(app.toFile(),app.toFile(),cache.toFile()).equals(cache.resolve("native-mpq").toFile()),"internal cache path preserved");
    System.out.println("PASS SD cache placement, interrupted scratch retirement, cold-retry cleanup, pointer and save preservation");
  }
}
