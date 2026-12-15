package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.security.*;
import java.util.*;
import org.json.*;

public final class GameContentImport128Harness {
  static int checks;
  static void check(boolean ok,String message){checks++;if(!ok)throw new AssertionError(message);}
  static ArchiveImports.Source source(final File file){return new ArchiveImports.Source(){public String name(){return file.getName();}public InputStream open()throws IOException{return new FileInputStream(file);}};}
  static Map<String,String> snapshot(File root)throws Exception{Map<String,String> out=new TreeMap<>();snapshot(root,root,out);return out;}
  static void snapshot(File root,File file,Map<String,String> out)throws Exception{
    if(file.isDirectory()){for(File child:file.listFiles())snapshot(root,child,out);}
    else {MessageDigest digest=MessageDigest.getInstance("SHA-256");try(InputStream in=new FileInputStream(file)){byte[] b=new byte[65536];int n;while((n=in.read(b))!=-1)digest.update(b,0,n);}out.put(root.toPath().relativize(file.toPath()).toString(),Base64.getEncoder().encodeToString(digest.digest()));}
  }
  public static void main(String[] args)throws Exception{
    File fixtures=new File(args[0]),output=new File(args[1]),cache=new File(args[2]);output.mkdirs();cache.mkdirs();
    JSONArray cases=new JSONArray(new String(Files.readAllBytes(new File(fixtures,"cases.json").toPath()),"UTF-8"));
    for(int n=0;n<cases.length();n++){
      JSONObject row=cases.getJSONObject(n);File root=new File(output,Integer.toString(n));root.mkdirs();File mpq=new File(root,"mpq");mpq.mkdir();
      for(String name:new String[]{"STARDAT.MPQ","BROODAT.MPQ","patch_rt.mpq"})Files.write(new File(mpq,name).toPath(),("old-"+name).getBytes("UTF-8"));
      Files.copy(new File(fixtures,"StarDroid-Interface.zip").toPath(),new File(root,InterfaceData.NAME).toPath());
      JSONArray seeds=row.optJSONArray("seed");if(seeds!=null)for(int i=0;i<seeds.length();i++){String name=seeds.getString(i);Files.copy(new File(fixtures,name).toPath(),new File(root,name).toPath());}
      Map<String,String> before=snapshot(root);boolean success=false;String error="";String messages="";
      try{
        List<ArchiveImports.Source> selected=new ArrayList<>();JSONArray paths=row.getJSONArray("select");for(int i=0;i<paths.length();i++)selected.add(source(new File(fixtures,paths.getString(i))));
        ArchiveImports.Progress progress=(message,done,total)->!(row.optBoolean("cancel")&&message.startsWith("Installing validated"));
        for(ArchiveImports.Group group:ArchiveImports.groups(selected))try(ArchiveImports.Prepared prepared=ArchiveImports.prepare(group,cache,GameContentImport.LIMITS,GameContentImport::accept,progress)){
          String result=GameContentImport.install(prepared,group.name,root,id->args.length>3?Files.readAllLines(new File(args[3],id+"-files.txt").toPath()):Collections.singletonList(CampaignCatalog.prefix(id)+"staredit\\scenario.chk"),progress);
          check(!result.contains("Needs attention"),"Broken partial extraction reported success");messages+=result;
        }
        success=true;
      }catch(IOException failure){error=failure.getMessage();}
      check(success==row.getBoolean("success"),row.getString("name")+": "+error);
      if(!success)check(snapshot(root).equals(before),row.getString("name")+" changed current data on failure");
      else {
        JSONArray targets=row.getJSONArray("targets");for(int i=0;i<targets.length();i++){
          String name=targets.getString(i);File installed=new File(root,name);check(installed.isFile(),"Missing "+name);
          if(name.startsWith("StarDroid-Music"))MusicData.validate(installed);
          else if(name.startsWith("StarDroid-Cinematics"))StoryData.validate(installed,true);
          else if(name.startsWith("StarDroid-Story"))StoryData.validate(installed,false);
          else if(name.equals(InterfaceData.NAME))InterfaceData.validate(installed);
          else if(name.endsWith(".zip"))CampaignData.validate(installed);
        }
      }
      JSONArray kept=row.optJSONArray("keep");if(kept!=null)for(int i=0;i<kept.length();i++){String name=kept.getString(i);check(snapshot(root).get(name).equals(before.get(name)),"Unavailable content was replaced: "+name);}
      if(row.has("warning"))check(messages.contains(row.getString("warning")),"Missing content was not reported");
      if(row.optBoolean("preserveInterface")) {
        check(snapshot(root).get(InterfaceData.NAME).equals(before.get(InterfaceData.NAME)),"Richer interface was replaced");
        check(messages.contains("existing interface was kept"),"Interface preservation was silent");
      }
      check(!new File(root,"content-import.pending").exists(),"Completed or rejected import left a transaction");
      System.out.println("PASS "+row.getString("name"));
    }
    check(GameContentImport.canonical("Folder/StarDat (2).mpq").equals("STARDAT.MPQ"),"Download-copy core filename rejected");
    try{GameContentImport.accept("wrapper/header.bin",33);throw new AssertionError("Oversized metadata admitted");}catch(IOException expected){checks++;}
    System.out.println("RESULT {\"passed\":true,\"cases\":"+cases.length()+",\"checks\":"+checks+"}");
  }
}
