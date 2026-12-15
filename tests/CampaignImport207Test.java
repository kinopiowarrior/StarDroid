package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

public final class CampaignImport207Test {
  private static final String PATH = "campaign/terran/terran01/staredit/scenario.chk";
  private static final String RESOURCE = PATH.replace('/','\\');
  private static final RemasteredPack.Progress GO = (s,d,t) -> true;

  static byte[] scenario(String caption, int terrain) throws IOException {
    byte[] text = (caption+"\0").getBytes(StandardCharsets.UTF_8);
    ByteArrayOutputStream chk = new ByteArrayOutputStream();
    chk.write("MTXM".getBytes(StandardCharsets.US_ASCII));
    chk.write(new byte[]{2,0,0,0,(byte)terrain,0});
    chk.write("STR ".getBytes(StandardCharsets.US_ASCII));
    chk.write(new byte[]{(byte)(4+text.length),0,0,0,1,0,4,0});
    chk.write(text);
    return chk.toByteArray();
  }

  static File write(File directory,String path,byte[] bytes) throws IOException {
    File target = new File(directory,path);
    Files.createDirectories(target.getParentFile().toPath());
    Files.write(target.toPath(),bytes);
    return target;
  }

  static File bundle(File game,File work,File scenario) throws IOException {
    File archive = new File(work,"baseline.mpq");
    try {
      InstallationArchive140.write(archive,Collections.singletonMap(PATH,scenario),GO);
      Files.createDirectories(game.toPath());
      File target = new File(game,CampaignData.filename("terran01"));
      try (FileInputStream in = new FileInputStream(archive); FileOutputStream out = new FileOutputStream(target)) {
        MissionBundle.export(in.getChannel(),Collections.singletonList(RESOURCE),RESOURCE,out,(s)->{});
      }
      return target;
    } finally { Files.deleteIfExists(archive.toPath()); }
  }

  static void need(boolean ok,String message) { if (!ok) throw new AssertionError(message); }

  public static void main(String[] args)throws Exception {
    File work = new File(args[0]), gen = new File(work,"generation"), game = new File(work,"game");
    byte[] original=scenario("base",7);
    File classic=write(gen,"classic/"+PATH,original);
    File base=bundle(game,work,classic);
    for(String tag:RemasteredLocales149.TAGS) write(gen,"locales/"+tag+"/assets/"+PATH,scenario(tag,7));
    final int[] manifests={0};
    GameContent.Names names=id->{
      manifests[0]++;
      return "terran01".equals(id) ? Collections.singletonList(RESOURCE) : Collections.emptyList();
    };
    RemasteredLocales149.prepare(gen,game,null,names,GO);
    need(NativeBridge.decodes==1,"one native baseline decode for all locales");
    need(manifests[0]==CampaignCatalog.ALL.length,"one manifest per campaign");
    for(String tag:RemasteredLocales149.TAGS) {
      File out = new File(gen,"locales/"+tag+"/game/"+base.getName());
      File packed=NativeData.prepare(out,new File(work,"cache"),"localized");
      need(Arrays.equals(LocaleImport149Test.asset(packed.getPath(),RESOURCE),scenario(tag,7)),"wrong output for "+tag);
      need(Files.readAllLines(new File(out+".base-sha256").toPath()).get(0).equals(LocaleImport149Test.sha(base)),"wrong binding");
      need(Files.readAllLines(new File(out+".text-language149").toPath()).get(0).equals(tag),"wrong text language");
      Hd2SpritePack.removeGeneration(out.getParentFile());
    }
    // Baseline is a user-edited scenario, even though all of the locale sources remain valid.
    bundle(game,work,write(work,"edited.chk",scenario("base",8)));
    RemasteredLocales149.prepare(gen,game,null,names,GO);
    need(NativeBridge.decodes==2,"one verification for the edited campaign");
    for(String tag:RemasteredLocales149.TAGS)need(!new File(gen,"locales/"+tag+"/game/"+base.getName()).exists(),"edited campaign overlaid");
    // A fresh staged installation uses its original extracted map, independent of older installed files.
    File stage=new File(work,"transaction");
    bundle(stage,work,classic);
    RemasteredLocales149.prepare(gen,game,stage,names,GO);
    need(NativeBridge.decodes==2,"staged campaign does not read old installed game");
    for(String tag:RemasteredLocales149.TAGS)
      need(new File(gen,"locales/"+tag+"/game/"+base.getName()).isFile(),"missing fresh projection: "+tag);
    System.out.println("PASS 13 locales, 1 native mission decode, 64 manifest reads, fresh and edited campaigns");
  }
}
