package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.nio.file.attribute.FileTime;
import java.util.zip.*;
import org.json.*;

public final class CampaignVoice207Test {
  private static Path game, cache, pack, index;
  private static GameLocales149.Selection selection;
  private static final byte[] wave=LanguageMatrix1913Test.wave(2);
  private static int checks;

  private static void need(boolean ok,String why){checks++;if(!ok)throw new AssertionError(why);}
  private static String trace(boolean force) {
    LaunchTiming205 timing=new LaunchTiming205(Runnable::run,System::nanoTime,x->{});
    try(LaunchTiming205.Binding binding=timing.bind()) {
      selection=force?GameLocales149.refreshCampaignVoices207(game.toFile(),pack.toFile(),cache.toFile())
          :GameLocales149.inspectFresh150(game.toFile(),pack.toFile(),cache.toFile());
    }
    return timing.report();
  }
  private static void hit(String text){need(text.contains("Campaign voice inventory hit")&&!text.contains("Campaign voice paths checked"),"Cache hit skipped all filename probes");}
  private static void miss(String text){need(text.contains("Campaign voice inventory rebuilt")&&text.contains("Campaign voice paths checked"),"Cache miss checked actual audio");}
  private static int size(int mission){return mission<13?19:18;}
  private static String path(int mission,int clip){return "campaign/set/mission"+mission+"/staredit/wav/voice"+clip+".wav";}
  private static Path voice(String code,int mission,int clip){return pack.resolve("locales/"+GameLocales149.tag(code)+"/assets/sd/"+path(mission,clip));}
  private static void add(ZipOutputStream z,String name,byte[] bytes)throws Exception{
    z.putNextEntry(new ZipEntry(name));z.write(bytes);z.closeEntry();
  }
  private static Path bundle(int m){return game.resolve(CampaignData.filename((String)CampaignCatalog.ALL[m][1]));}
  private static void campaign(int m, boolean changed)throws Exception{
    try(ZipOutputStream z=new ZipOutputStream(Files.newOutputStream(bundle(m)))) {
      for(String n:new String[]{"header.bin","hash-table.bin","block-table.bin"})add(z,n,new byte[16]);
      JSONArray entries=new JSONArray();
      for(int i=0;i<=size(m);i++){
        String name=i==size(m)?"campaign/set/mission"+m+"/staredit/scenario.chk":path(m,i);
        if(changed && i==0)name=path(m,99);
        entries.put(new JSONObject().put("name",name).put("block",i).put("packedSize",1));
        add(z,"blocks/"+i+".bin",new byte[]{1});
      }
      add(z,"manifest.json",new JSONObject().put("format","openbw-mission-bundle-v1").put("entries",entries).toString().getBytes("UTF-8"));
    }
  }
  private static void create()throws Exception{
    Files.createDirectories(cache);Files.createDirectories(pack);
    Files.write(Files.createDirectories(game.resolve("mpq")).resolve("STARDAT.MPQ"),new byte[32]);
    for(int m=0;m<64;m++){
      campaign(m,false);
      for(String code:GameLocales149.allCodes150()){
        Path first=voice(code,m,0);
        Files.createDirectories(first.getParent());Files.write(first,wave);
        if(m==0)for(int i=1;i<size(m);i++)Files.write(voice(code,m,i),wave);
      }
    }
    ImportGeneration160.committed(pack.toFile(),true);
    need(CampaignCatalog.ALL.length==64,"64 campaign fixture");
  }
  private static int complete(){return selection.capabilities150("de").completeVoiceMissions;}
  private static int voiced(){return selection.capabilities150("de").campaignVoiceMissions;}
  private static void times(String r) {for(String l:r.split("\\n"))if(l.contains("campaign voice inventory identity") || l.contains("Loose campaign voice file checks") || l.contains("Campaign voice paths checked"))System.out.println(l.trim());}
  private static void audioChecks(Path root)throws Exception {
    byte[] extended=new byte[wave.length+520];
    System.arraycopy(wave,0,extended,0,12);
    java.nio.ByteBuffer b=java.nio.ByteBuffer.wrap(extended).order(java.nio.ByteOrder.LITTLE_ENDIAN);
    b.putInt(4,extended.length-8);
    b.position(12);b.put(new byte[]{'J','U','N','K'}).putInt(512);
    System.arraycopy(wave,12,extended,532,wave.length-12);
    Path file=root.resolve("extra-chunk.wav");Files.write(file,extended);
    need(LocaleAvailability150.audio(file.toFile()),"WAV fmt/data after a large leading chunk");
    byte[] ogg=new byte[600];ogg[0]='O';ogg[1]='g';ogg[2]='g';ogg[3]='S';ogg[26]=2;ogg[27]=(byte)255;ogg[28]=(byte)245;
    b=java.nio.ByteBuffer.wrap(ogg).order(java.nio.ByteOrder.LITTLE_ENDIAN);b.position(29);b.put((byte)1).put("vorbis".getBytes("US-ASCII")).putInt(0).put((byte)2).putInt(44100);
    file=root.resolve("large-page.ogg");Files.write(file,ogg);
    need(LocaleAvailability150.audio(file.toFile()),"Vorbis identification page longer than 320 bytes");
    file=root.resolve("short-page.ogg");Files.write(file,java.util.Arrays.copyOf(ogg,320));
    need(!LocaleAvailability150.audio(file.toFile()),"Truncated Vorbis identification page");
  }
  public static void main(String[] args)throws Exception{
    Path root=Paths.get(args[0]);game=root.resolve("files");cache=root.resolve("cache");pack=game.resolve("hd2-unit-sprites/pack-qa");index=cache.resolve("campaign-voice-index207.gz");
    NativeBridge.table=LanguageMatrix1913Test.table("Terran Marine",GameLanguage.WESTERN);
    if("first".equals(args[1])) {
      create();audioChecks(root);long start=System.nanoTime();String s=trace(false);System.out.println("207 full inventory "+((System.nanoTime()-start)/1000000)+" ms");times(s);
      miss(s);need(s.contains("Campaign voice paths checked  13980"),"13,980 probes");
      LaunchTiming205 menuTiming=new LaunchTiming205(Runnable::run,System::nanoTime,x->{});
      GameLocales149.Selection menu;
      try(LaunchTiming205.Binding binding=menuTiming.bind()){
        menu=GameLocales149.inspectForMenu210(game.toFile(),pack.toFile(),cache.toFile());
      }
      need(java.util.Arrays.equals(selection.mediaCodes(),menu.mediaCodes()),"same 13 media locales on quick launch");
      need(menuTiming.report().contains("Campaign voice paths checked  12\n"),"12 presence probes for twelve overlay languages");
      System.out.println("Menu voice probes: 12 (full inventory: 13980)");
      need(complete()==1 && voiced()==64,"Full partial counts");need(Files.isRegularFile(index),"Index committed");
    } else {
      long start=System.nanoTime();String s=trace(false);System.out.println("207 after process restart "+((System.nanoTime()-start)/1000000)+" ms");times(s);hit(s);
      need(complete()==1 && voiced()==64,"Reused partial counts");
      Files.delete(voice("de",0,1));miss(trace(false));need(complete()==0,"Deep file removal");
      Files.write(voice("de",0,1),wave);miss(trace(false));need(complete()==1,"Deep file restored");
      Path parent=voice("de",3,0).getParent(), moved=parent.resolveSibling("away");
      Files.move(parent,moved);miss(trace(false));need(voiced()==63,"Missing branch");Files.move(moved,parent);miss(trace(false));
      byte[] bad=new byte[wave.length];Path file=voice("de",1,0);FileTime mt=Files.getLastModifiedTime(file);Files.write(file,bad);Files.setLastModifiedTime(file,mt);
      miss(trace(true));need(voiced()==63,"Explicit refresh revalidates in-place private audio");hit(trace(false));need(voiced()==63,"Refreshed private evidence persisted");
      Files.write(file,wave);miss(trace(true));
      Path oldpack=pack;pack=root.resolve("external/pack-qa");Files.createDirectories(pack.getParent());Files.move(oldpack,pack);
      miss(trace(false));hit(trace(false));file=voice("de",1,0);mt=Files.getLastModifiedTime(file);Files.write(file,bad);Files.setLastModifiedTime(file,mt);
      miss(trace(false));need(voiced()==63,"In-place external corruption (same size and mtime)");
      campaign(2,true);miss(trace(false));need(voiced()==62,"Changed mission voice list");
      Files.write(index,new byte[]{1,2,3});miss(trace(false));hit(trace(false));
      Path committed=pack;pack=root.resolve("pending/pack-test");Files.createDirectories(pack);
      byte[] goodIndex=Files.readAllBytes(index);s=trace(false);need(!s.contains("Campaign voice inventory hit") && java.util.Arrays.equals(goodIndex,Files.readAllBytes(index)),"Failed uncommitted generation cannot replace the cache");
      pack=committed;hit(trace(false));Files.delete(index);GameLocales149.warmCampaignVoices207(game.toFile(),pack.toFile(),cache.toFile());hit(trace(false));
    }
    System.out.println("PASS "+checks+" campaign voice checks");
  }
}
