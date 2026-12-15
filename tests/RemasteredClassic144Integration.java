package org.openbw.androidtest;
import java.io.*;
import java.nio.file.*;
import java.security.*;
import java.util.*;
import java.util.zip.*;
import org.json.*;

/** Complete caller-owned installation; no Blizzard files are part of this test. */
public final class RemasteredClassic144Integration {
  static void need(boolean ok,String why){if(!ok)throw new AssertionError(why);}
  static byte[] sha(File f)throws Exception {MessageDigest h=MessageDigest.getInstance("SHA-256");try(InputStream in=new FileInputStream(f)){byte[] b=new byte[65536];for(int n;(n=in.read(b))!=-1;)h.update(b,0,n);}return h.digest();}
  static Map<String,byte[]> snapshot(File root)throws Exception {Map<String,byte[]> hashes=new TreeMap<>();try(java.util.stream.Stream<Path> all=Files.walk(root.toPath())){Iterator<Path> it=all.iterator();while(it.hasNext()){Path p=it.next();if(Files.isRegularFile(p))hashes.put(root.toPath().relativize(p).toString(),sha(p.toFile()));}}return hashes;}
  static void duplicate(File source,File target)throws IOException {
    if(source.isDirectory()){target.mkdirs();for(File f:Objects.requireNonNull(source.listFiles()))duplicate(f,new File(target,f.getName()));}
    else if(source.getName().endsWith(".bin"))Files.copy(source.toPath(),target.toPath());
    else Files.createLink(target.toPath(),source.toPath());
  }
  public static void main(String[]args)throws Exception {
    File source=new File(args[0]),work=new File(args[1]),missions=new File(args[2]);work.mkdirs();
    File generation=new File(work,"generation"),game=new File(work,"game"),cache=new File(work,"cache");generation.mkdirs();game.mkdirs();
    duplicate(new File(source,"classic"),new File(generation,"classic"));
    duplicate(new File(source,"classic-webm/smk"),new File(generation,"classic-webm/smk"));
    Map<String,byte[]> moviesBefore=snapshot(new File(generation,"classic-webm/smk"));
    for(String name:CinematicCatalog.names())need(new File(generation,"classic-webm/"+name.replace('\\','/').replace(".smk",".webm")).isFile(),"Missing imported cinematic: "+name);
    GameContent.Names names=id->Files.readAllLines(new File(missions,id+"-files.txt").toPath());
    long started=System.nanoTime();
    try(RemasteredPack.Prepared prepared=RemasteredClassic140.prepare(generation,game,names,(m,d,t)->true)){prepared.commit();need(prepared.summary().contains("Classic cinematic movies are available from this installation."),"Cinematic summary missing");System.out.println(prepared.summary());}
    String[] core={"STARDAT.MPQ","BROODAT.MPQ","patch_rt.mpq"};byte[] first=sha(new File(game,"mpq/"+core[0]));
    for(String name:core){File archive=new File(game,"mpq/"+name);need(archive.length()>1000000,"Empty generated core");need(Arrays.equals(first,sha(archive)),"Core set is not identical");}
    int campaigns=0;
    for(Object[] row:CampaignCatalog.ALL){String id=CampaignCatalog.id((Integer)row[0]);File bundle=new File(game,CampaignData.filename(id));need(id.equals(CampaignData.validate(bundle)),"Campaign bundle mismatch: "+id);campaigns++;}
    InterfaceData.validate(new File(game,InterfaceData.NAME));need(InterfaceData.hasCampaignPalette(new File(game,InterfaceData.NAME)),"Missing classic interface palette");
    for(String name:new String[]{MusicData.NAME,"StarDroid-Music-BroodWar.zip"}){
      File bundle=new File(game,name);MusicData.validate(bundle);try(ZipFile zip=new ZipFile(bundle)){
        JSONObject manifest=new JSONObject(new String(NativeData.read(zip.getInputStream(zip.getEntry("manifest.json")),131072),"UTF-8"));need(manifest.getJSONArray("entries").length()==22,"Missing separate Brood War music");
      }
    }
    StoryData.validate(new File(game,StoryData.NAME),false);StoryData.validate(new File(game,"StarDroid-Story-BroodWar.zip"),false);
    for(String id:new String[]{"terran01","expprotoss01"})NativeData.prepare(new File(game,CampaignData.filename(id)),cache,id);
    NativeData.prepare(new File(game,InterfaceData.NAME),cache,"interface");
    NativeData.prepareEntry(new File(game,MusicData.NAME),cache,"music140","music/terran4.wav");
    need(!new File(game,"content-import.pending").exists(),"Staging journal retained");need(!new File(generation,"classic").exists(),"Raw classic extraction retained");
    Map<String,byte[]> moviesAfter=snapshot(new File(generation,"classic-webm/smk"));
    need(moviesBefore.keySet().equals(moviesAfter.keySet()),"Conversion removed imported cinematics");
    for(String movie:moviesBefore.keySet())need(Arrays.equals(moviesBefore.get(movie),moviesAfter.get(movie)),"Cinematic changed during conversion");
    Map<String,byte[]> before=snapshot(game);new File(generation,"classic").mkdirs();
    try(RemasteredPack.Prepared kept=RemasteredClassic140.prepare(generation,game,id->{throw new AssertionError("Complete existing content must not be reprocessed");},(m,d,t)->true)){kept.commit();}
    Map<String,byte[]> after=snapshot(game);need(before.keySet().equals(after.keySet()),"Existing files changed");for(String n:before.keySet())need(Arrays.equals(before.get(n),after.get(n)),"Existing file replaced: "+n);
    System.out.println("RESULT {\"passed\":true,\"campaignCinematics\":17,\"campaigns\":"+campaigns+",\"musicTracks\":22,\"gameFiles\":"+before.size()+",\"coreBytes\":"+new File(game,"mpq/STARDAT.MPQ").length()+",\"seconds\":"+(System.nanoTime()-started)/1000000000L+"}");
  }
}
