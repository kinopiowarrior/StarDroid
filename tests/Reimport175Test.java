package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import java.util.zip.*;
import org.json.*;
import static org.openbw.androidtest.RemasteredImport126Test.*;

/** Production importers; authored MPQ/CASC fixtures contain no game assets. */
public final class Reimport175Test {
  static final String HEADER="StarDroid asset import 1\n";
  static final ArchiveImports.Progress YES=(m,d,t)->true;
  static byte[] mpq(int value) {byte[] b=new byte[40];Arrays.fill(b,(byte)value);b[0]='M';b[1]='P';b[2]='Q';b[3]=26;return b;}
  static void seed(File root)throws IOException {for(String n:CoreImport175.CORE)put(root,"mpq/"+n,mpq(1));}
  static void importFiles(File data,String name,byte[] bytes,ArchiveImports.Progress progress)throws Exception {
    ArchiveImports.Source source=new ArchiveImports.Source(){public String name(){return name;}public InputStream open(){return new ByteArrayInputStream(bytes);}};
    for(ArchiveImports.Group group:ArchiveImports.groups(Collections.singletonList(source)))
      try(ArchiveImports.Prepared p=ArchiveImports.prepare(group,root("scratch"),GameContentImport.LIMITS,GameContentImport::accept,progress)) {
        GameContentImport.install(p,name,data,id->Collections.emptyList(),progress);
      }
  }
  static byte[] bundle(String[] names,byte[][] bytes)throws IOException {
    ByteArrayOutputStream result=new ByteArrayOutputStream();try(ZipOutputStream z=new ZipOutputStream(result)){
      for(int i=0;i<names.length;i++){z.putNextEntry(new ZipEntry(names[i]));z.write(bytes[i]);z.closeEntry();}
    }return result.toByteArray();
  }
  static void all(File data)throws Exception {for(String n:CoreImport175.CORE)importFiles(data,n,mpq(2),YES);}
  static void stageAll(ContentImportTransaction tx,File data)throws IOException {for(String n:CoreImport175.CORE)put(tx.output(),"mpq/"+n,mpq(2));CoreImport175.stage(data,tx.output());}
  static Map<String,String> snapshot(File root)throws Exception {return GameContentImport128Harness.snapshot(root);}
  static void fixture(File generation)throws Exception {
    File classic=new File(generation,"classic");classic.mkdirs();
    String[] files={"arr/units.dat","arr/weapons.dat","arr/flingy.dat","arr/sprites.dat","arr/images.dat","arr/images.tbl","arr/sfxdata.dat","arr/sfxdata.tbl","arr/portdata.dat","arr/portdata.tbl","arr/orders.dat","arr/techdata.dat","arr/upgrades.dat","scripts/iscript.bin","scripts/aiscript.bin","scripts/bwscript.bin","rez/stat_txt.tbl","rez/tips.tbl","game/tunit.pcx","font/font8.fnt","font/font10.fnt","font/font16.fnt","unit/cmdbtns/cmdicons.grp","rez/glumain.bin","rez/statres.bin","rez/statdata.bin"};
    int[] lengths={19876,5460,3135,3229,37962};
    for(int i=0;i<files.length;i++)put(classic,files[i],new byte[i<lengths.length?lengths[i]:1]);
    for(String race:new String[]{"t","p","z"}){put(classic,"game/"+race+"console.pcx",SPRITE);put(classic,"rez/statbtn"+race+".bin",SPRITE);}
    for(String tile:new String[]{"badlands","platform","install","ashworld","jungle","desert","ice","twilight"})
      for(String ext:new String[]{"cv5","vf4","vx4ex","vr4","wpe"})put(classic,"tileset/"+tile+"."+ext,SPRITE);
    java.lang.reflect.Field keys=ClassicStrings140.class.getDeclaredField("NETWORK");keys.setAccessible(true);
    JSONArray network=new JSONArray();for(String key:(String[])keys.get(null))network.put(new JSONObject().put("Key",key).put("Value","fixture"));
    put(classic,"rez/network.json",network.toString().getBytes(StandardCharsets.UTF_8));put(classic,"rez/rc3.json","[]".getBytes(StandardCharsets.UTF_8));
    put(generation,"main_000.anim",SPRITE);put(generation,"sd/tileset/platform.spk",SPRITE);put(generation,"locale-info149.json","{}".getBytes(StandardCharsets.UTF_8));
  }
  static RemasteredPack.Result full(File data,File graphics,RemasteredPack.Progress progress,boolean receiptFailure)throws Exception {
    return RemasteredPack.install(graphics,(d,p)->{put(d,".build.info",SPRITE);new File(d,"Data").mkdir();},
      (input,output,p)->{try{fixture(output);}catch(Exception e){throw new IOException(e);}return 1;},VALIDATE,progress,
      (generation,p)->{RemasteredPack.Prepared prepared=RemasteredClassic140.prepare(generation,data,id->Collections.emptyList(),p);
        if(receiptFailure)put(generation,ImportGeneration160.RECEIPT+".pending",SPRITE);return prepared;});
  }
  public static void main(String[] args)throws Exception {
    work=new File(args[0]);work.mkdirs();
    test("old-classic-and-hd-receipts-require-refresh",()->{
      File data=root("old");seed(data);need(!CoreImport175.current(data),"Old Classic bypass");
      File pack=root("old-hd");for(String scope:new String[]{"installation","graphics"}){
        put(pack,ImportGeneration160.RECEIPT,(HEADER+"1\n"+scope+"\n").getBytes(StandardCharsets.US_ASCII));need(!ImportGeneration160.current(pack),"Old HD bypass");}
      ImportGeneration160.committed(pack,false);need(ImportGeneration160.current(pack),"Fresh HD rejected");need(!CoreImport175.current(data),"HD-only acknowledged old MPQs");
    });
    test("three-separate-core-imports-with-restart",()->{
      File data=root("separate");seed(data);put(data,"saves/slot-1.obwsave",SPRITE);put(data,"replays/a.rep",SPRITE);put(data,"melee-maps/a.scx",SPRITE);put(data,"profiles/player",SPRITE);
      for(int i=0;i<3;i++){importFiles(data,CoreImport175.CORE[i],mpq(2),YES);ContentImportTransaction.recover(data);need(CoreImport175.current(new File(data.getPath()))==(i==2),"Partial core accepted or final rejected");}
      for(String n:new String[]{"saves/slot-1.obwsave","replays/a.rep","melee-maps/a.scx","profiles/player"})need(Arrays.equals(Files.readAllBytes(new File(data,n).toPath()),SPRITE),"Player content changed");
    });
    test("one-archive-complete-set-and-forged-receipt-filter",()->{
      File data=root("zip");seed(data);
      String[] n={"game/STARDAT.MPQ","game/BROODAT.MPQ","game/patch_rt.mpq",CoreImport175.RECEIPT};
      importFiles(data,"data.zip",bundle(n,new byte[][]{mpq(2),mpq(2),mpq(2),"forged".getBytes(StandardCharsets.US_ASCII)}),YES);
      need(CoreImport175.current(data),"ZIP core set rejected");need(!GameContentImport.accept(CoreImport175.RECEIPT,30),"Raw receipt admitted");
      need(RemasteredPack.assetPath(CoreImport175.RECEIPT)==null,"Graphics admitted core receipt");
    });
    test("failed-and-cancelled-imports-do-not-clear",()->{
      File data=root("failed");seed(data);Map<String,String> before=snapshot(data);
      rejects(()->importFiles(data,"data.zip",bundle(CoreImport175.CORE,new byte[][]{mpq(2),mpq(2),SPRITE}),YES));need(before.equals(snapshot(data)),"Failed import changed data");
      rejects(()->importFiles(data,"data.zip",bundle(CoreImport175.CORE,new byte[][]{mpq(2),mpq(2),mpq(2)}),(m,d,t)->!m.startsWith("Installing validated")));
      need(before.equals(snapshot(data))&&!CoreImport175.current(data),"Cancellation unlocked");
      rejects(()->importFiles(data,"maps.zip",bundle(new String[]{"map.scx"},new byte[][]{SPRITE}),YES));need(!CoreImport175.current(data),"Maps unlocked");
    });
    test("receipt-and-archive-rollback-at-every-move",()->{
      for(int fail=1;fail<=7;fail++) {File data=root("rollback-"+fail);seed(data);Map<String,String> before=snapshot(data);final int stop=fail;int[] calls={0};
        try(ContentImportTransaction tx=ContentImportTransaction.begin(data)){stageAll(tx,data);rejects(()->tx.commit((a,b)->{if(++calls[0]==stop)throw new IOException("injected");Files.move(a.toPath(),b.toPath(),StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);}));}
        need(before.equals(snapshot(data))&&!CoreImport175.current(data),"Transaction leaked after move "+fail);
      }
    });
    test("interrupted-import-recovers-with-gate-closed",()->{
      for(int fail=1;fail<=7;fail++){File data=root("interrupt-"+fail);seed(data);Map<String,String> before=snapshot(data);final int stop=fail;int[] calls={0};
        try(ContentImportTransaction tx=ContentImportTransaction.begin(data)){stageAll(tx,data);tx.commit((a,b)->{if(++calls[0]==stop)throw new ContentImportTransaction128Harness.Stop();Files.move(a.toPath(),b.toPath(),StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);});}
        catch(ContentImportTransaction128Harness.Stop expected){}
        ContentImportTransaction.recover(data);need(before.equals(snapshot(data))&&!CoreImport175.current(data),"Interrupted receipt survived");
      }
    });
    test("storage-moves-preserve-not-create-refresh",()->{
      File old=root("move-old"),dest=root("move-stale");seed(old);ImportedDataMove.move(old,dest,1L<<30,()->{},()->{},(a,b)->{});need(!CoreImport175.current(dest),"Move cleared requirement");
      all(dest);File fresh=root("move-fresh");ImportedDataMove.move(dest,fresh,1L<<30,()->{},()->{},(a,b)->{});need(CoreImport175.current(fresh),"Successful refresh lost on move");
    });
    test("receipt-parser-and-missing-archive-are-closed",()->{
      File data=root("parser");seed(data);for(String v:new String[]{"", "StarDroid core import 1.8\n7\n", "StarDroid core import 1.9\n8\n", "StarDroid core import 1.9\n7\nextra"}){put(data,CoreImport175.RECEIPT,v.getBytes(StandardCharsets.US_ASCII));need(!CoreImport175.current(data),"Malformed receipt accepted");}
      all(data);File r=new File(data,CoreImport175.RECEIPT),copy=new File(root("outside"),"receipt");Files.move(r.toPath(),copy.toPath());Files.createSymbolicLink(r.toPath(),copy.toPath());need(!CoreImport175.current(data),"Linked receipt accepted");Files.delete(r.toPath());Files.move(copy.toPath(),r.toPath());Files.delete(new File(data,"mpq/STARDAT.MPQ").toPath());need(!CoreImport175.current(data),"Missing MPQ accepted");
    });
    test("full-install-refreshes-old-core-and-interface",()->{
      File data=root("full"),graphics=root("full-hd");seed(data);put(data,InterfaceData.NAME,SPRITE);put(data,"saves/a",SPRITE);put(data,"melee-maps/a.scx",SPRITE);
      RemasteredPack.Result result=full(data,graphics,GO,false);need(result.contentSummary.contains("refreshed"),"Refresh summary absent");
      need(CoreImport175.current(data)&&ImportGeneration160.current(Hd2SpritePack.current(graphics)),"Full import remains blocked");
      for(String n:CoreImport175.CORE)need(new File(data,"mpq/"+n).length()>40,"Old core retained");InterfaceData.validate(new File(data,InterfaceData.NAME));
      for(String n:new String[]{"saves/a","melee-maps/a.scx"})need(Arrays.equals(Files.readAllBytes(new File(data,n).toPath()),SPRITE),"Player file altered");
    });
    test("full-cancel-and-receipt-failure-preserve-core",()->{
      for(boolean oldHd:new boolean[]{false,true})for(boolean receiptFailure:new boolean[]{false,true}){
        File data=root("full-fail-"+oldHd+receiptFailure),graphics=root("hd-fail-"+oldHd+receiptFailure);seed(data);put(data,InterfaceData.NAME,SPRITE);Map<String,String> before=snapshot(data);
        File previous=oldHd?baseline(graphics):null;
        rejects(()->full(data,graphics,receiptFailure?GO:(m,d,t)->!m.startsWith("Finishing import"),receiptFailure));
        need(before.equals(snapshot(data))&&!CoreImport175.current(data),"Failed full import acknowledged/replaced core");need(Objects.equals(previous,Hd2SpritePack.current(graphics)),"Graphics selection changed on failure");
      }
    });
    test("current-core-graphics-only-does-not-replace-core",()->{
      File data=root("current"),graphics=root("current-hd");seed(data);all(data);Map<String,String> before=snapshot(data);
      RemasteredPack.install(graphics,extracted(),NO_CASC,VALIDATE,GO,(generation,p)->RemasteredClassic140.prepare(generation,data,id->Collections.emptyList(),p));
      need(before.equals(snapshot(data))&&CoreImport175.current(data),"Graphics archive replaced core");
    });
    System.out.println("RESULT {\"passed\":true,\"cases\":"+cases.size()+"}");
  }
}
