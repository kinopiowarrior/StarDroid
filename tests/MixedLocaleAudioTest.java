package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.*;
import java.nio.file.*;
import java.util.*;
import java.util.zip.*;
import org.json.*;

/** Exercises actual locale discovery with a small campaign and no game assets. */
public final class MixedLocaleAudioTest {
  static void check(boolean value,String reason){if(!value)throw new AssertionError(reason);}
  static byte[] table(Charset encoding){
    String[] names={"Fuzileiro","Tanque de Cerco","Cruzador de Batalha","Zangão","Canhão de Fótons"};
    int count=228,offset=2+count*2;
    byte[] data=new byte[8192];data[0]=(byte)count;
    for(int i=0;i<count;i++){
      byte[] name=names[i%names.length].getBytes(encoding);
      data[2+i*2]=(byte)offset;data[3+i*2]=(byte)(offset>>8);
      System.arraycopy(name,0,data,offset,name.length);offset+=name.length+1;
    }
    return Arrays.copyOf(data,offset);
  }
  static void put(Path root,String name,byte[] data)throws IOException {
    Path path=root.resolve(name);Files.createDirectories(path.getParent());Files.write(path,data);
  }
  static void entry(ZipOutputStream zip,String name,byte[] data)throws IOException{
    zip.putNextEntry(new ZipEntry(name));zip.write(data);zip.closeEntry();
  }
  public static void main(String[] args)throws Exception {
    for(Charset encoding:Arrays.asList(StandardCharsets.UTF_8,GameLanguage.WESTERN))
      check(GameLanguage.detect(table(encoding)).equals("pt-BR"),"Portuguese table misidentified: "+encoding);
    Path game=Paths.get(args[0],"game"),pack=Paths.get(args[0],"pack");
    Files.createDirectories(game);
    String clip="campaign/terran/terran01/staredit/wav/t1b00tad.wav";
    String scenario="campaign/terran/terran01/staredit/scenario.chk";
    byte[] wave=new byte[64];
    System.arraycopy("RIFF".getBytes("US-ASCII"),0,wave,0,4);wave[4]=56;
    System.arraycopy("WAVEfmt ".getBytes("US-ASCII"),0,wave,8,8);
    wave[16]=16;wave[20]=1;wave[22]=1;wave[24]=64;wave[25]=31;wave[32]=2;wave[34]=16;
    System.arraycopy("data".getBytes("US-ASCII"),0,wave,36,4);wave[40]=20;
    put(pack,"locales/ptbr/assets/hd2/"+clip,wave);
    put(pack,"locales/ruru/assets/sound/terran/marine/tmawht00.wav",wave);
    try(ZipOutputStream zip=new ZipOutputStream(Files.newOutputStream(game.resolve(CampaignData.filename("terran01"))))){
      JSONArray entries=new JSONArray();
      for(String name:new String[]{scenario,clip}){
        int block=entries.length();entries.put(new JSONObject().put("block",block).put("packedSize",1).put("name",name));
        entry(zip,"blocks/"+block+".bin",new byte[1]);
      }
      for(String name:new String[]{"header.bin","hash-table.bin","block-table.bin"})entry(zip,name,new byte[1]);
      entry(zip,"manifest.json",new JSONObject().put("format","openbw-mission-bundle-v1").put("entries",entries).toString().getBytes(StandardCharsets.UTF_8));
    }
    GameLocales149.Selection selected=GameLocales149.inspectFresh150(game.toFile(),pack.toFile());
    check(selected.capabilities150("pt-BR").campaignVoiceMissions==1,"Existing loose recording ignored without a derived bundle");
    check(selected.capabilities150("pt-BR").campaignTextMissions==0,"Speech credited as translated text");
    check(selected.resolveMedia("pt-BR").equals("pt-BR"),"Selected Portuguese fell back to Russian");
    System.out.println("PASS Portuguese UTF-8/CP1252, HD2 campaign audio without a locale bundle, independent text availability and selection");
  }
}
