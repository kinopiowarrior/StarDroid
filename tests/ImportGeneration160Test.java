package org.openbw.androidtest;

import java.io.ByteArrayInputStream;
import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.Arrays;
import java.util.Collections;
import static org.openbw.androidtest.RemasteredImport126Test.*;

/** Production importer transactions; fixtures replace copyrighted art and CASC decoding only. */
public final class ImportGeneration160Test {
  static final String HEADER = "StarDroid asset import 1\n";
  static final RemasteredPack.Source FULL = (target, progress) -> {
    put(target, ".build.info", SPRITE); new File(target, "Data").mkdir();
  };
  static final RemasteredPack.Extractor EXTRACT = (source, target, progress) -> {
    put(target, "main_000.anim", SPRITE);
    put(target, "sd/tileset/platform.spk", SPRITE);
    put(target, "locale-info149.json", "{}".getBytes(StandardCharsets.UTF_8));
    return 1;
  };
  static void receipt(File directory, String text) throws IOException {
    put(directory, ImportGeneration160.RECEIPT, text.getBytes(StandardCharsets.US_ASCII));
  }
  static File old(File root, boolean full, boolean fresh) throws IOException {
    File previous = baseline(root);
    if (full) put(previous, "source-build.info", SPRITE);
    if (fresh) ImportGeneration160.committed(previous, full);
    return previous;
  }
  static void stale(File directory) { need(!ImportGeneration160.current(directory), "Stale generation acknowledged"); }
  static void preserved(File root, File previous, byte[] pointer) throws IOException {
    intact(root, previous, pointer); stale(previous);
  }
  static void failure(String name, RemasteredPack.Source source, RemasteredPack.Extractor extractor,
      Hd2SpritePack.Validator validator, RemasteredPack.Progress progress, RemasteredPack.Companion companion) throws Exception {
    File r = root(name), previous = old(r, true, false);
    byte[] pointer = Files.readAllBytes(new File(r, "current").toPath());
    rejects(() -> RemasteredPack.install(r, source, extractor, validator, progress, companion));
    preserved(r, previous, pointer);
  }
  public static void main(String[] args) throws Exception {
    RemasteredImport126Test.work = new File(args[0]); Files.createDirectories(work.toPath());
    test("classic-only-needs-no-remastered-art", () -> {
      need(ImportGeneration160.current(null), "Raw Classic-only installation blocked");
      ImportGeneration160.requireSuitable(null, false);
    });
    test("application-and-blizzard-versions-cannot-acknowledge-extraction", () -> {
      File p = root("versions"); put(p, "pack-info.txt", "Version 1.8.18 (160)".getBytes(StandardCharsets.UTF_8));
      put(p, "source-build.info", SPRITE); stale(p);
    });
    test("strict-bounded-receipt-parser", () -> {
      File p = root("receipt");
      String[] bad = {"", HEADER, HEADER+"0\ngraphics\n", HEADER+"-1\ngraphics\n",
          HEADER+"1000000\ngraphics\n", HEADER+"9999999999999999999999999\ngraphics\n",
          HEADER+"1\nunknown\n", HEADER+"1\ngraphics\nextra", HEADER+"1\ngraphics", HEADER+"01\ngraphics\n",
          "x"+HEADER+"1\ngraphics\n", String.join("", Collections.nCopies(97, "x"))};
      for (String value : bad) { receipt(p, value); stale(p); }
      for (String scope : new String[]{"installation", "graphics"}) {
        receipt(p, HEADER+"1\n"+scope+"\n"); need(ImportGeneration160.current(p), "Valid receipt rejected");
        receipt(p, HEADER+"2\n"+scope+"\n"); need(ImportGeneration160.current(p), "Forward compatible receipt rejected");
      }
      File r = new File(p, ImportGeneration160.RECEIPT); Files.delete(r.toPath()); Files.createDirectory(r.toPath()); stale(p);
      Files.delete(r.toPath()); File outside = root("outside"); receipt(outside, HEADER+"1\ngraphics\n");
      Files.createSymbolicLink(r.toPath(), new File(outside, ImportGeneration160.RECEIPT).toPath()); stale(p);
    });
    test("receipt-is-generation-local-and-shared-by-sd-carbot", () -> {
      File r = root("modes"), p = old(r, false, false); File child = new File(p, "carbot-render141"); child.mkdir();
      put(child,"carbot-ready141","StarDroid Cartooned presentation 141\n".getBytes(StandardCharsets.US_ASCII));
      for(String name:new String[]{"main_000.anim","images.rel","hd2/unit/cmdicons/cmdicons.dds.grp"})put(child,name,SPRITE);
      for(String tile:new String[]{"badlands","platform","install","ashworld","jungle","desert","ice","twilight"})put(child,"hd2/tileset/"+tile+".dds.vr4",SPRITE);
      for(String race:new String[]{"terran","zerg","protoss"})put(child,"hd2/game/consoles/"+race+"/console_center.dds",SPRITE);
      need(CarbotPack141.available(p),"Carbot fixture not selectable");
      ImportGeneration160.committed(child, false); stale(Hd2SpritePack.current(r));
      Hd2SpritePack.select(r, p, false, true); stale(Hd2SpritePack.current(r));
      ImportGeneration160.committed(p, false);
      for (boolean hd : new boolean[]{false,true}) for (boolean carbot : new boolean[]{false,true}) {
        Hd2SpritePack.select(r,p,hd,carbot); need(ImportGeneration160.current(Hd2SpritePack.current(r)), "Mode-specific nag");
        need(Hd2SpritePack.selection(r).carbot==carbot,"Carbot selection not exercised");
      }
      File other = new File(r,"pack-other"); other.mkdir(); stale(other);
    });
    test("full-installation-provenance-and-downgrade-protection", () -> {
      for (String marker : new String[]{"source-build.info", "locale-info149.json", "classic-webm/movie.webm"}) {
        File p = root("provenance-"+marker.replace('/','_')); put(p,marker,SPRITE);
        need(ImportGeneration160.installationSource(p), "Provenance lost");
        rejects(() -> ImportGeneration160.requireSuitable(p,false));
        ImportGeneration160.committed(p,true);
        rejects(() -> ImportGeneration160.requireSuitable(p,false));
        ImportGeneration160.requireSuitable(p,true);
      }
    });
    test("full-prepared-generation-must-retain-required-assets", () -> {
      File p = root("prepared"); rejects(() -> ImportGeneration160.validatePrepared(p,true));
      put(p,"sd/tileset/platform.spk",SPRITE); rejects(() -> ImportGeneration160.validatePrepared(p,true));
      put(p,"locale-info149.json",new byte[0]); rejects(() -> ImportGeneration160.validatePrepared(p,true));
      put(p,"locale-info149.json",SPRITE); ImportGeneration160.validatePrepared(p,true);
      ImportGeneration160.validatePrepared(root("graphics-no-full-assets"),false);
    });
    test("archive-cannot-supply-compatibility-receipt", () -> {
      need(RemasteredPack.assetPath(ImportGeneration160.RECEIPT)==null, "Archive could fake receipt");
      need(RemasteredPack.assetPath("HD2/"+ImportGeneration160.RECEIPT)==null, "Nested fake receipt accepted");
      File r = root("archive"), p=old(r,false,false);
      install(r,zip("HD2/anim/main_000.anim",ImportGeneration160.RECEIPT));
      File selected=Hd2SpritePack.current(r);
      need(!selected.equals(p) && ImportGeneration160.current(selected), "Fresh archive not accepted");
      need(new String(Files.readAllBytes(new File(selected,ImportGeneration160.RECEIPT).toPath()),StandardCharsets.US_ASCII)
          .equals(HEADER+"1\ngraphics\n"), "Receipt did not come from successful importer");
    });
    test("full-success-acknowledges-after-companion-commit", () -> {
      File r=root("full-success"), p=old(r,true,false); final boolean[] committed={false}, closed={false};
      RemasteredPack.install(r,FULL,EXTRACT,VALIDATE,GO,(stage,progress)->new RemasteredPack.Prepared(){
        public String summary(){return "fixture";}
        public void commit(){need(Hd2SpritePack.current(r).equals(stage),"Companion committed before selected pack");
          stale(stage); committed[0]=true;}
        public void close(){closed[0]=true;}
      });
      File selected=Hd2SpritePack.current(r);
      need(committed[0]&&closed[0]&&ImportGeneration160.current(selected),"Missing successful commit receipt");
      need(p.isDirectory()&&ImportGeneration160.installationSource(selected),"Previous/provenance lost");
      ImportGeneration160.validatePrepared(selected,true);
    });
    test("source-failure-preserves-stale-gate", () -> failure("bad-source",(d,p)->{throw new IOException("copy");},EXTRACT,VALIDATE,GO,null));
    test("validation-failure-preserves-stale-gate", () -> failure("bad-validation",FULL,EXTRACT,d->0,GO,null));
    test("missing-full-assets-preserves-stale-gate", () -> failure("bad-assets",FULL,(s,d,p)->{put(d,"main_000.anim",SPRITE);return 1;},VALIDATE,GO,null));
    test("cancel-before-publish-preserves-stale-gate", () -> failure("cancel",FULL,EXTRACT,VALIDATE,(m,d,t)->!m.startsWith("Finishing import"),null));
    test("companion-failure-rolls-back-pack-and-keeps-gate", () -> failure("companion-fail",FULL,EXTRACT,VALIDATE,GO,(stage,progress)->new RemasteredPack.Prepared(){
      public String summary(){return "fixture";} public void commit()throws IOException{throw new IOException("commit");} public void close(){}
    }));
    test("receipt-failure-after-real-companion-commit-does-not-acknowledge", () -> {
      File r=root("receipt-fail"), p=old(r,true,false), data=root("game-data");
      put(data,"StarDroid-Story.zip",SPRITE); put(data,"profiles/player.sav",SPRITE); put(data,"saves/game.sav",SPRITE);
      byte[] pointer=Files.readAllBytes(new File(r,"current").toPath());
      rejects(()->RemasteredPack.install(r,FULL,EXTRACT,VALIDATE,GO,(stage,progress)->{
        final ContentImportTransaction transaction=ContentImportTransaction.begin(data);
        put(transaction.output(),"StarDroid-Music.zip",SPRITE);
        return new RemasteredPack.Prepared(){
          public String summary(){return "fixture";}
          public void commit()throws IOException{
            transaction.commit(); stale(stage); put(stage,ImportGeneration160.RECEIPT+".pending",SPRITE);
          }
          public void close()throws IOException{transaction.close();}
        };
      }));
      preserved(r,p,pointer);
      for(String name:new String[]{"StarDroid-Music.zip","StarDroid-Story.zip","profiles/player.sav","saves/game.sav"})
        need(Arrays.equals(Files.readAllBytes(new File(data,name).toPath()),SPRITE),"Existing content/profile damaged");
      ContentImportTransaction.recover(data);
      need(!new File(data,"content-import.pending").exists(),"Companion recovery not complete");
    });
    test("current-full-pack-cannot-be-replaced-by-sprites-only", () -> {
      File r=root("downgrade"), p=old(r,true,true);
      put(p,"sd/tileset/platform.spk",SPRITE); put(p,"locale-info149.json",SPRITE);
      byte[] pointer=Files.readAllBytes(new File(r,"current").toPath());
      rejects(()->install(r,zip("HD2/anim/main_000.anim")));
      intact(r,p,pointer); need(ImportGeneration160.current(p),"Valid old receipt lost");
      need(new File(p,"sd/tileset/platform.spk").isFile(),"Retained fallback removed");
    });
    test("direct-sprite-import-success-and-receipt-failure-rollback", () -> {
      File r=root("direct"),p=old(r,false,false); byte[] pointer=Files.readAllBytes(new File(r,"current").toPath());
      byte[] archive=zip("HD2/anim/main_000.anim");
      rejects(()->Hd2SpritePack.install(r,new ByteArrayInputStream(archive),Collections.singleton("main_000.anim"),d->{
        int count=VALIDATE.validate(d); put(d,ImportGeneration160.RECEIPT+".pending",SPRITE); return count;
      }));
      preserved(r,p,pointer);
      need(Hd2SpritePack.install(r,new ByteArrayInputStream(archive),Collections.singleton("main_000.anim"),VALIDATE)==1,"Direct import failed");
      need(ImportGeneration160.current(Hd2SpritePack.current(r)),"Direct successful import not marked");
    });
    System.out.println("RESULT {\"passed\":true,\"cases\":"+cases.size()+"}");
  }
}
