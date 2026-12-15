package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.util.*;
import java.util.zip.*;
import org.json.*;

/** Exercise the production installation writer, music bundle and native cache. */
public final class ImportedMusic146Test {
  static int checks;
  static void need(boolean value,String message) { ++checks; if(!value)throw new AssertionError(message); }
  public static void main(String[] args) throws Exception {
    File music = new File(args[0]), out = new File(args[1]);
    Files.createDirectories(out.toPath());
    TreeMap<String,File> files = new TreeMap<>();
    for(String name:MusicData.names()) {
      File source = new File(music,name.substring(name.indexOf('\\')+1));
      need(source.isFile(),"Missing music fixture: "+name);
      files.put(name.replace('\\','/'),source);
    }
    for(boolean compressed:new boolean[]{false,true}) {
      File directory = new File(out,compressed?"compressed":"raw");
      Files.createDirectories(directory.toPath());
      File archive = new File(directory,"installation-media.mpq");
      InstallationArchive140.write(archive,files,(m,d,t)->true,compressed);
      for(String target:new String[]{MusicData.NAME,"StarDroid-Music-BroodWar.zip"}) {
        File pending = new File(directory,"music.pending"), bundle = new File(directory,target);
        try(FileInputStream in=new FileInputStream(archive); FileOutputStream output=new FileOutputStream(pending)) {
          MissionBundle.Result result=MissionBundle.exportMusic(in.getChannel(),MusicData.names(),output,m->{});
          need(result.files==22,"Incomplete exported music");
        }
        MusicData.install(pending,bundle);
        try(ZipFile zip=new ZipFile(bundle)) {
          JSONObject manifest=new JSONObject(new String(NativeData.read(zip.getInputStream(zip.getEntry("manifest.json")),131072),"UTF-8"));
          need(manifest.getJSONArray("entries").length()==22,"Music manifest inventory changed");
        }
        String slot=target.equals(MusicData.NAME)?"content1":"content2";
        File cache=NativeData.prepare(bundle,directory,slot);
        need(cache!=null&&cache.isFile(),"Music cache was not created");
        byte[] original=Files.readAllBytes(cache.toPath());
        need(NativeData.prepare(bundle,directory,slot).equals(cache),"Existing cache not reused");
        need(Arrays.equals(original,Files.readAllBytes(cache.toPath())),"Reusing cache changed music");
      }
    }
    int installedBundles=0;
    if(args.length==3) {
      File directory=new File(out,"installed");Files.createDirectories(directory.toPath());
      for(String target:new String[]{MusicData.NAME,"StarDroid-Music-BroodWar.zip"}) {
        File bundle=new File(args[2],target);need(bundle.isFile(),"Fresh full import did not install music");
        MusicData.validate(bundle);
        String slot=target.equals(MusicData.NAME)?"content1":"content2";
        File cache=NativeData.prepare(bundle,directory,slot);
        need(cache!=null&&cache.isFile(),"Fresh full import music cache was not created");
        ++installedBundles;
      }
    }
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"tracksPerBundle\":22,\"musicBundles\":4,\"installedBundles\":"+installedBundles+"}");
  }
}
