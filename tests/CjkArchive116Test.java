package org.openbw.androidtest;

import java.io.*;
import java.nio.channels.FileChannel;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import java.util.zip.*;
import org.json.*;

/** Real bounded importer and compact cache against synthetic localized MPQs. */
final class CjkArchive116Test {
  static byte[] unhex(String s){byte[] b=new byte[s.length()/2];for(int p=0;p<b.length;p++)b[p]=(byte)Integer.parseInt(s.substring(2*p,2*p+2),16);return b;}
  public static void main(String[] args)throws Exception{
    Path archive=Paths.get(args[0]),list=Paths.get(args[1]),out=Paths.get(args[2]);
    List<String> names=new ArrayList<>();for(String line:Files.readAllLines(list,StandardCharsets.US_ASCII))names.add(new String(unhex(line.split(" ")[0]),StandardCharsets.ISO_8859_1));
    Path zip=out.resolve("localized-interface.zip");
    try(FileChannel input=FileChannel.open(archive);OutputStream output=Files.newOutputStream(zip)){
      MissionBundle.Result result=MissionBundle.exportInterface(input,names,output,message->{});
      if(result.files!=names.size()||!result.missing.isEmpty())throw new AssertionError("Localized archive entries lost");
    }
    try(ZipFile z=new ZipFile(zip.toFile())){
      JSONObject manifest=new JSONObject(new String(NativeData.read(z.getInputStream(z.getEntry("manifest.json")),1048576),StandardCharsets.UTF_8));
      JSONArray entries=manifest.getJSONArray("entries");
      for(int i=0;i<entries.length();i++)if(!entries.getJSONObject(i).getString("name").equals(names.get(i)))throw new AssertionError("MPQ name byte-container changed");
    }
    File compact=NativeData.prepare(zip.toFile(),out.toFile(),"localized-compact");
    if(compact==null||!compact.isFile())throw new AssertionError("Compact MPQ absent");
    byte[] correct=Files.readAllBytes(compact.toPath()),bundleBefore=Files.readAllBytes(zip);Path stamp=out.resolve("localized-compact.stamp");
    String oldStamp=new String(Files.readAllBytes(stamp),StandardCharsets.UTF_8).replace(":compact116",":compact80");Files.write(stamp,oldStamp.getBytes(StandardCharsets.UTF_8));Files.write(compact.toPath(),new byte[]{0,1,2,3});
    NativeData.prepare(zip.toFile(),out.toFile(),"localized-compact");
    if(!Arrays.equals(correct,Files.readAllBytes(compact.toPath())))throw new AssertionError("Old compact cache was reused after hash fix");
    if(!Arrays.equals(bundleBefore,Files.readAllBytes(zip)))throw new AssertionError("Imported bundle mutated during cache upgrade");
    // This request contains legacy high bytes which Unicode case folding changes.
    File one=NativeData.prepareEntry(zip.toFile(),out.toFile(),"localized-one",names.get(0));
    if(one==null||!one.isFile())throw new AssertionError("Per-entry MPQ absent");
    System.out.println("Java MPQ import/rebuild checks "+names.size()+" PASS");
  }
}
