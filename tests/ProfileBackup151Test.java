package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.security.MessageDigest;
import java.util.*;
import java.util.zip.*;
import org.json.*;

public final class ProfileBackup151Test {
  static int checks,rejections,recoveries;
  static File root;
  static void need(boolean value,String why){checks++;if(!value)throw new AssertionError(why);}
  static JSONObject cloneJson(JSONObject value){return new JSONObject(value.toString());}
  static final class Prefs implements ProfileBackup151.Preferences {
    JSONObject data;int failures;boolean failAfterWrite;
    Prefs(JSONObject value){data=cloneJson(value);}
    public JSONObject read(){return cloneJson(data);}
    public void write(JSONObject value)throws Exception{
      if(failAfterWrite)data=cloneJson(value);
      if(failures>0){failures--;throw new IOException("Injected preferences failure");}
      data=cloneJson(value);
    }
  }
  static String slot(int i){return "slot-"+i+".obwsave";}
  static JSONObject profile(String name,int seed){
    String id=String.format(Locale.ROOT,"00000000-0000-4000-8000-%012d",seed);
    JSONObject player=new JSONObject().put("name",name).put("id",id)
      .put("completed",new JSONArray().put("terran01").put("expterran03"));
    JSONObject campaign=new JSONObject().put("version",1).put("players",new JSONArray().put(player))
      .put("retiredNames",new JSONArray().put("Old player"));
    return new JSONObject().put("profiles",new JSONArray().put(name)).put("profile",name).put("campaign",campaign);
  }
  static File directory(String name)throws Exception{File f=new File(root,name);need(f.mkdirs(),"create fixture "+name);return f;}
  static void bytes(File f,byte[] data)throws Exception{f.getParentFile().mkdirs();Files.write(f.toPath(),data);}
  static byte[] content(int slot,int seed){byte[] b=new byte[4096+slot*31];new Random(seed*100+slot).nextBytes(b);return b;}
  static void saves(File files,int seed)throws Exception{for(int i=1;i<=6;i++)bytes(new File(files,"saves/"+slot(i)),content(i,seed));}
  static void assertSaves(File files,int seed)throws Exception{
    File directory=new File(files,"saves");need(directory.isDirectory(),"saves directory exists");
    need(directory.list().length==6,"exactly six saves");
    for(int i=1;i<=6;i++)need(Arrays.equals(Files.readAllBytes(new File(directory,slot(i)).toPath()),content(i,seed)),"save content "+i);
  }
  static void assertProfile(Prefs p,JSONObject expected){need(p.data.similar(expected),"profile IDs, progress and retired names preserved");}
  static LinkedHashMap<String,byte[]> unpack(byte[] data)throws Exception{
    LinkedHashMap<String,byte[]> result=new LinkedHashMap<>();
    try(ZipInputStream zip=new ZipInputStream(new ByteArrayInputStream(data))){for(ZipEntry e;(e=zip.getNextEntry())!=null;){ByteArrayOutputStream out=new ByteArrayOutputStream();byte[] b=new byte[4096];for(int n;(n=zip.read(b))!=-1;)out.write(b,0,n);result.put(e.getName(),out.toByteArray());}}
    return result;
  }
  static byte[] pack(Map<String,byte[]> entries)throws Exception{
    ByteArrayOutputStream out=new ByteArrayOutputStream();try(ZipOutputStream zip=new ZipOutputStream(out)){for(Map.Entry<String,byte[]> e:entries.entrySet()){zip.putNextEntry(new ZipEntry(e.getKey()));zip.write(e.getValue());zip.closeEntry();}}return out.toByteArray();
  }
  static JSONObject manifest(Map<String,byte[]> e){return new JSONObject(new String(e.get("manifest.json"),StandardCharsets.UTF_8));}
  static void manifest(Map<String,byte[]> e,JSONObject m){e.put("manifest.json",m.toString().getBytes(StandardCharsets.UTF_8));}
  interface Mutation{void apply(Map<String,byte[]> e)throws Exception;}
  static void reject(byte[] valid,String name,Mutation mutate)throws Exception{
    Map<String,byte[]> e=unpack(valid);mutate.apply(e);rejectBytes(pack(e),name);
  }
  static void rejectBytes(byte[] data,String name)throws Exception{
    File files=directory("reject-"+(rejections++));Prefs prefs=new Prefs(profile("Existing",9));JSONObject before=prefs.read();saves(files,9);
    boolean rejected=false;try{ProfileBackup151.importArchive(files,prefs,new ByteArrayInputStream(data));}catch(Exception expected){rejected=true;}
    need(rejected,"reject "+name);assertProfile(prefs,before);assertSaves(files,9);
    need(!new File(files,"profile-restore151").exists(),"failed validation leaves no transaction");
    need(!new File(root,"escaped").exists(),"zip paths cannot escape");
  }
  static void invalidProfile(byte[] valid,String name,java.util.function.Consumer<JSONObject> edit)throws Exception{
    reject(valid,name,e->{JSONObject m=manifest(e);edit.accept(m.getJSONObject("profile"));manifest(e,m);});
  }
  static void recovery(int stage,boolean hadSaves)throws Exception{
    File files=directory("recovery-"+(recoveries++));JSONObject old=profile("Before",1),fresh=profile("After",2);Prefs prefs=new Prefs(old);
    if(hadSaves)saves(files,1);
    File t=new File(files,"profile-restore151"),incoming=new File(t,"incoming"),previous=new File(t,"previous");incoming.mkdirs();
    for(int i=1;i<=6;i++)bytes(new File(incoming,slot(i)),content(i,2));
    JSONObject journal=new JSONObject().put("profile",old).put("hadSaves",hadSaves);
    if(stage==0)bytes(new File(t,"journal.json.tmp"),"{incomplete".getBytes(StandardCharsets.UTF_8));
    else {
      bytes(new File(t,"journal.json"),journal.toString().getBytes(StandardCharsets.UTF_8));
      if(stage>=2&&hadSaves)need(new File(files,"saves").renameTo(previous),"first rename fixture");
      if(stage>=3)need(incoming.renameTo(new File(files,"saves")),"second rename fixture");
      if(stage>=4)prefs.write(fresh);
      if(stage>=5){
        // Simulate recovery already moving the previous saves back, followed
        // by a process exit before restoring preferences/deleting the journal.
        ProfileBackup151.remove(new File(files,"saves"));
        if(hadSaves)need(previous.renameTo(new File(files,"saves")),"partial recovery fixture");
      }
    }
    ProfileBackup151.recover(files,prefs);assertProfile(prefs,old);
    if(hadSaves)assertSaves(files,1);else need(!new File(files,"saves").exists(),"rollback restores absent saves");
    need(!t.exists(),"recovery cleans journal and staging");
    ProfileBackup151.recover(files,prefs);assertProfile(prefs,old);
  }
  public static void main(String[] args)throws Exception{
    root=new File(args[0]);need(root.mkdirs(),"fixture root");
    File source=directory("source");Prefs prefs=new Prefs(profile("Pilot",42));saves(source,42);
    ByteArrayOutputStream output=new ByteArrayOutputStream();ProfileBackup151.exportArchive(source,prefs,output);byte[] valid=output.toByteArray();
    Map<String,byte[]> entries=unpack(valid);need(entries.size()==7,"six saves and one manifest");
    need(manifest(entries).getJSONArray("saves").length()==6,"manifest lists all slots");
    File destination=directory("destination");Prefs restored=new Prefs(profile("Other",3));saves(destination,3);
    ProfileBackup151.importArchive(destination,restored,new ByteArrayInputStream(valid));assertProfile(restored,prefs.data);assertSaves(destination,42);
    CampaignProgress campaign=new CampaignProgress(restored.data.getJSONObject("campaign").toString(),Arrays.asList("Pilot"));
    need(campaign.completed("Pilot","expterran03"),"imported progress usable by actual CampaignProgress");
    need(campaign.playerId("Pilot").equals("00000000-0000-4000-8000-000000000042"),"immutable save owner ID kept");
    need(!new File(destination,"profile-restore151").exists(),"successful import cleans staging");
    // AtomicFile .bak is the last good save if a prior write was interrupted.
    bytes(new File(source,"saves/slot-1.obwsave.bak"),content(1,7));output=new ByteArrayOutputStream();ProfileBackup151.exportArchive(source,prefs,output);
    need(Arrays.equals(unpack(output.toByteArray()).get("saves/slot-1.obwsave"),content(1,7)),"export uses recoverable AtomicFile backup");
    reject(valid,"traversal",e->{e.remove("saves/slot-6.obwsave");e.put("../escaped",new byte[]{1});});
    reject(valid,"absolute path",e->{e.remove("saves/slot-6.obwsave");e.put("/saves/slot-6.obwsave",new byte[]{1});});
    reject(valid,"directory",e->{e.remove("saves/slot-6.obwsave");e.put("saves/",new byte[0]);});
    reject(valid,"unlisted slot",e->{e.remove("saves/slot-6.obwsave");e.put("saves/slot-7.obwsave",new byte[]{1});});
    reject(valid,"missing manifest",e->e.remove("manifest.json"));
    reject(valid,"missing save",e->e.remove("saves/slot-6.obwsave"));
    reject(valid,"wrong hash",e->{JSONObject m=manifest(e);m.getJSONArray("saves").getJSONObject(0).put("sha256","bad");manifest(e,m);});
    reject(valid,"wrong size",e->{JSONObject m=manifest(e);m.getJSONArray("saves").getJSONObject(0).put("bytes",1);manifest(e,m);});
    reject(valid,"duplicate manifest slot",e->{JSONObject m=manifest(e);m.getJSONArray("saves").put(1,m.getJSONArray("saves").getJSONObject(0));manifest(e,m);});
    reject(valid,"unsupported version",e->{JSONObject m=manifest(e).put("version",2);manifest(e,m);});
    reject(valid,"oversized metadata",e->e.put("manifest.json",new byte[ProfileBackup151.META_LIMIT+1]));
    invalidProfile(valid,"different campaign name case",p->p.getJSONObject("campaign").getJSONArray("players").getJSONObject(0).put("name","pilot"));
    invalidProfile(valid,"multiple newline name",p->{p.put("profiles",new JSONArray().put("A\nB\nC"));p.put("profile","A\nB\nC");p.getJSONObject("campaign").getJSONArray("players").getJSONObject(0).put("name","A\nB\nC");});
    invalidProfile(valid,"unknown mission",p->p.getJSONObject("campaign").getJSONArray("players").getJSONObject(0).put("completed",new JSONArray().put("evil")));
    // ZIP's API disallows duplicate entry names; patch same-length names in both
    // headers to build the malformed archive seen by the real ZIP input parser.
    byte[] duplicate=valid.clone(),from="saves/slot-2.obwsave".getBytes(StandardCharsets.UTF_8),to="saves/slot-1.obwsave".getBytes(StandardCharsets.UTF_8);
    for(int i=0;i<=duplicate.length-from.length;i++){boolean match=true;for(int n=0;n<from.length;n++)if(duplicate[i+n]!=from[n]){match=false;break;}if(match)System.arraycopy(to,0,duplicate,i,to.length);}
    rejectBytes(duplicate,"duplicate ZIP slot");
    for(boolean after:new boolean[]{false,true}){
      File files=directory("prefs-failure-"+after);Prefs failure=new Prefs(profile("Before",8));JSONObject before=failure.read();saves(files,8);
      failure.failures=1;failure.failAfterWrite=after;boolean failed=false;
      try{ProfileBackup151.importArchive(files,failure,new ByteArrayInputStream(valid));}catch(IOException expected){failed=true;}
      need(failed,"preferences failure surfaced");assertProfile(failure,before);assertSaves(files,8);
      need(!new File(files,"profile-restore151").exists(),"preferences failure rolls back and cleans");
    }
    for(int stage=0;stage<=5;stage++)for(boolean had:new boolean[]{false,true})recovery(stage,had);
    // A committed transaction only has leftover previous files, no journal.
    File committed=directory("committed");saves(committed,42);Prefs current=new Prefs(profile("Pilot",42));
    bytes(new File(committed,"profile-restore151/previous/slot-1.obwsave"),content(1,8));
    ProfileBackup151.recover(committed,current);assertProfile(current,prefs.data);assertSaves(committed,42);
    // Empty player/save installations remain valid portable backups.
    File empty=directory("empty");Prefs none=new Prefs(new JSONObject().put("profiles",new JSONArray()).put("profile","")
      .put("campaign",new JSONObject().put("version",1).put("players",new JSONArray()).put("retiredNames",new JSONArray())));
    output=new ByteArrayOutputStream();ProfileBackup151.exportArchive(empty,none,output);
    ProfileBackup151.importArchive(destination,restored,new ByteArrayInputStream(output.toByteArray()));assertProfile(restored,none.data);
    need(new File(destination,"saves").list().length==0,"empty backup replaces old slots");
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"malformedArchives\":"+rejections+",\"interruptedStages\":"+recoveries+"}");
  }
}
