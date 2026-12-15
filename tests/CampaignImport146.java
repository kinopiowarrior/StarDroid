package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.util.*;
import java.util.zip.*;
import org.json.*;

/** Exercises the shipped conversion/export/cache pipeline with caller-owned data. */
public final class CampaignImport146 {
  static void need(boolean value,String message) { if(!value)throw new AssertionError(message); }
  static void copy(File source,File target)throws IOException {
    if(source.isDirectory()) {
      Files.createDirectories(target.toPath());
      for(File child:Objects.requireNonNull(source.listFiles()))copy(child,new File(target,child.getName()));
    } else { Files.createDirectories(target.getParentFile().toPath()); Files.copy(source.toPath(),target.toPath()); }
  }
  static List<String> names(File assets,String id)throws IOException {
    return Files.readAllLines(new File(assets,id+"-files.txt").toPath());
  }
  static void fixture(File work)throws Exception {
    Files.createDirectories(work.toPath());
    String path="campaign\\expprotoss\\protoss01\\staredit\\scenario.chk";
    byte[] raw=new byte[98317];for(int i=0;i<raw.length;i++)raw[i]=(byte)(i%73);
    File expected=new File(work,"expected.chk");Files.write(expected.toPath(),raw);
    Map<String,File> files=new TreeMap<>();files.put(path,expected);
    File archive=new File(work,"writer.mpq");InstallationArchive140.write(archive,files,(m,d,t)->true,true);
    File bundle=new File(work,CampaignData.filename("expprotoss01"));
    try(FileInputStream in=new FileInputStream(archive);FileOutputStream out=new FileOutputStream(bundle)) {
      MissionBundle.export(in.getChannel(),Collections.singletonList(path),path,out,m->{});
    }
    need(CampaignData.validate(bundle).equals("expprotoss01"),"Campaign bundle rejected");
    File cached=NativeData.prepare(bundle,new File(work,"cache"),"mission");
    try(PrintWriter rows=new PrintWriter(new File(work,"read.tsv"),"UTF-8")) {
      rows.println(archive.getAbsolutePath()+"\t"+path+"\t"+expected.getAbsolutePath());
      rows.println(cached.getAbsolutePath()+"\t"+path+"\t"+expected.getAbsolutePath());
    }
    System.out.println("RESULT {\"passed\":true,\"preparedArchives\":2}");
  }
  static void fresh(File source,File work,File assets)throws Exception {
    File generation=new File(work,"generation"),game=new File(work,"game");
    need(!game.exists(),"Fresh-only test requires an absent game directory");
    copy(new File(source,"classic"),new File(generation,"classic"));
    copy(new File(source,"classic-webm/smk"),new File(generation,"classic-webm/smk"));
    File buildInfo=new File(source,"source-build.info");
    if(buildInfo.isFile())copy(buildInfo,new File(generation,buildInfo.getName()));
    Files.createDirectories(game.toPath());
    try(RemasteredPack.Prepared prepared=RemasteredClassic140.prepare(generation,game,
        id->names(assets,id),(m,d,t)->true)) { prepared.commit();System.out.println(prepared.summary()); }
    for(String n:new String[]{"STARDAT.MPQ","BROODAT.MPQ","patch_rt.mpq"})
      need(new File(game,"mpq/"+n).length()>1000000,"Missing converted core: "+n);
    File cache=new File(work,"campaign-cache");int campaigns=0,entries=0;
    try(PrintWriter maps=new PrintWriter(new File(work,"campaigns.tsv"),"UTF-8");
        PrintWriter reads=new PrintWriter(new File(work,"campaign-assets.tsv"),"UTF-8")) {
      for(Object[] row:CampaignCatalog.ALL) {
        int code=(Integer)row[0];String id=CampaignCatalog.id(code);
        File bundle=new File(game,CampaignData.filename(id));
        need(CampaignData.validate(bundle).equals(id),"Invalid converted campaign: "+id);
        File cached=NativeData.prepare(bundle,cache,id);
        maps.println(code+"\t"+cached.getAbsolutePath());campaigns++;
        try(ZipFile zip=new ZipFile(bundle)) {
          JSONObject m=new JSONObject(new String(NativeData.read(zip.getInputStream(zip.getEntry("manifest.json")),131072),"UTF-8"));
          JSONArray a=m.getJSONArray("entries");
          for(int i=0;i<a.length();i++) {
            String name=a.getJSONObject(i).getString("name");
            File expected=new File(source,"classic/"+name.replace('\\','/').toLowerCase(Locale.ROOT));
            need(expected.isFile(),"Converted campaign has no matching caller-owned source: "+name);
            reads.println(cached.getAbsolutePath()+"\t"+name+"\t"+expected.getAbsolutePath());entries++;
          }
        }
      }
    }
    need(campaigns==64,"Campaign catalog incomplete");
    System.out.println("RESULT {\"passed\":true,\"campaigns\":"+campaigns+",\"campaignEntries\":"+entries+"}");
  }
  public static void main(String[]args)throws Exception {
    if(args[0].equals("fixture"))fixture(new File(args[1]));
    else if(args[0].equals("fresh"))fresh(new File(args[1]),new File(args[2]),new File(args[3]));
    else throw new IllegalArgumentException("fixture WORK or fresh GENERATION WORK MISSION_ASSETS");
  }
}
