package org.openbw.androidtest;
import java.io.*;
import java.nio.file.*;
import java.util.*;
import java.util.zip.*;
import org.json.*;
final class MusicBundle140Test {
  static void entry(ZipOutputStream out,String name,byte[]value)throws Exception {out.putNextEntry(new ZipEntry(name));out.write(value);out.closeEntry();}
  static void run()throws Exception {
    List<String>all=MusicData.names();if(all.size()!=22)throw new AssertionError("Full modern music inventory");
    for(int count:new int[]{19,22,23}) {
      Path file=Files.createTempFile("music140-", ".zip");
      try {
        JSONArray entries=new JSONArray();
        try(ZipOutputStream out=new ZipOutputStream(Files.newOutputStream(file))){
          entry(out,"header.bin",new byte[32]);entry(out,"hash-table.bin",new byte[16]);entry(out,"block-table.bin",new byte[16]);
          for(int i=0;i<count;++i){String name=i<all.size()?all.get(i):"music\\unknown.wav";JSONObject e=new JSONObject().put("name",name).put("block",i).put("packedSize",1).put("size",1);entries.put(e);entry(out,"blocks/"+i+".bin",new byte[]{1});}
          JSONObject manifest=new JSONObject().put("format","openbw-music-bundle-v1").put("entries",entries);entry(out,"manifest.json",manifest.toString().getBytes("UTF-8"));
        }
        boolean accepted=true;try{MusicData.validate(file.toFile());}catch(IOException invalid){accepted=false;}
        if(accepted!=(count<=22))throw new AssertionError("Music bundle count "+count);
      } finally {Files.deleteIfExists(file);}
    }
  }
}
