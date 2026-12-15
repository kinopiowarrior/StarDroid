package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.security.MessageDigest;
import java.util.*;
import java.util.zip.*;
import org.json.*;

public final class ProfileBackup156Test {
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

  static JSONObject player(JSONObject profile,int index){return profile.getJSONObject("campaign").getJSONArray("players").getJSONObject(index);}
  static byte[] export(File files,Prefs prefs)throws Exception {ByteArrayOutputStream out=new ByteArrayOutputStream();ProfileBackup151.exportArchive(files,prefs,out);return out.toByteArray();}
  static void progression152(byte[] legacy)throws Exception {
    // An untouched 151 manifest has neither progression field. It must restore
    // with the same UUIDs, genuine completions and six exact save payloads.
    File oldFiles=directory("legacy152");Prefs oldPrefs=new Prefs(profile("Replace",3));saves(oldFiles,3);
    ProfileBackup151.importArchive(oldFiles,oldPrefs,new ByteArrayInputStream(legacy));assertSaves(oldFiles,42);
    CampaignProgress old=new CampaignProgress(oldPrefs.data.getJSONObject("campaign").toString(),Arrays.asList("Pilot"));
    need(!old.unlockAll("Pilot"),"legacy backup defaults to normal progression");
    need(old.completed("Pilot","terran01")&&old.completed("Pilot","expterran03"),"legacy genuine completion retained");
    need(old.missionUnlocked("Pilot","terran02")&&!old.missionUnlocked("Pilot","terran12"),"legacy access derives from wins without unlocking final mission");
    String owner=old.playerId("Pilot");
    need(old.savedOwner(new JSONObject().put("campaignProfile",owner)).equals(owner),"legacy save UUID resolves after import");
    // Profiles carry independent access preferences, branch/secret unlocks and
    // completion checkmarks. Import/export must preserve all three separately.
    JSONObject fresh=profile("Pilot",42);JSONArray profiles=fresh.getJSONArray("profiles");profiles.put("Branch").put("New");
    JSONArray players=fresh.getJSONObject("campaign").getJSONArray("players");
    player(fresh,0).put("unlockAll",true).put("unlocked",new JSONArray().put("expbonus").put("expterran05b"));
    JSONObject branch=player(profile("Branch",43),0).put("completed",new JSONArray().put("protoss01"))
      .put("unlockAll",false).put("unlocked",new JSONArray().put("expzerg04f"));
    JSONObject beginner=player(profile("New",44),0).put("completed",new JSONArray()).put("unlockAll",false).put("unlocked",new JSONArray());
    players.put(branch).put(beginner);
    File source=directory("progress-source152"),destination=directory("progress-destination152");saves(source,42);saves(destination,3);
    Prefs original=new Prefs(fresh),restored=new Prefs(profile("Replace",3));byte[] encoded=export(source,original);
    ProfileBackup151.importArchive(destination,restored,new ByteArrayInputStream(encoded));assertProfile(restored,fresh);assertSaves(destination,42);
    List<String> names=Arrays.asList("Pilot","Branch","New");CampaignProgress actual=new CampaignProgress(restored.data.getJSONObject("campaign").toString(),names);
    need(actual.unlockAll("Pilot")&&!actual.unlockAll("Branch")&&!actual.unlockAll("New"),"per-player unlock-all override leaks");
    need(actual.missionUnlocked("Pilot","terran12")&&!actual.completed("Pilot","terran12"),"unlock-all fabricates completion");
    need(actual.missionUnlocked("Branch","expzerg04f")&&!actual.completed("Branch","expzerg04f"),"explicit branch unlock fabricates completion");
    need(!actual.missionUnlocked("New","expzerg04f")&&!actual.completed("New","protoss01"),"branch/completion leaks into another profile");
    need(actual.completed("Branch","protoss01")&&!actual.completed("Pilot","protoss01"),"genuine wins no longer isolated");
    actual.setUnlockAll("Pilot",false);
    need(!actual.missionUnlocked("Pilot","terran12")&&actual.missionUnlocked("Pilot","expbonus"),"turning override off loses explicit access or keeps every mission unlocked");
    need(actual.completed("Pilot","expterran03")&&!actual.completed("Pilot","expbonus"),"disabling override changes wins");
    restored.data.put("campaign",new JSONObject(actual.serialize()));
    Prefs second=new Prefs(profile("Unused",9));File secondFiles=directory("progress-second152");
    ProfileBackup151.importArchive(secondFiles,second,new ByteArrayInputStream(export(destination,restored)));assertSaves(secondFiles,42);
    CampaignProgress again=new CampaignProgress(second.data.getJSONObject("campaign").toString(),names);
    need(!again.unlockAll("Pilot")&&again.missionUnlocked("Pilot","expbonus"),"override and explicit unlock did not survive second roundtrip");
    need(again.playerId("Pilot").equals(owner),"roundtrip changed immutable owner ID");
    for(int slot=1;slot<=6;slot++) {
      String name=names.get((slot-1)%3),id=actual.playerId(name);
      need(again.savedOwner(new JSONObject().put("campaignProfile",id)).equals(id),"save owner ID mapping lost for slot "+slot);
      need(again.playerName(id).equals(name),"save owner name changed for slot "+slot);
    }
    // Either new field may be absent independently, including manually
    // carried-forward v1 metadata from an older installation.
    JSONObject onlyOption=profile("Partial",45);player(onlyOption,0).put("unlockAll",true);ProfileBackup151.validateProfiles(onlyOption);
    CampaignProgress partial=new CampaignProgress(onlyOption.getJSONObject("campaign").toString(),Arrays.asList("Partial"));
    need(partial.unlockAll("Partial")&&!partial.completed("Partial","expbonus"),"optional override requires explicit access array or infers a win");
    JSONObject onlyIds=profile("Partial",45);player(onlyIds,0).put("unlocked",new JSONArray().put("expbonus"));ProfileBackup151.validateProfiles(onlyIds);
    partial=new CampaignProgress(onlyIds.getJSONObject("campaign").toString(),Arrays.asList("Partial"));
    need(!partial.unlockAll("Partial")&&partial.missionUnlocked("Partial","expbonus"),"optional access IDs require override field");
    // All known mission IDs are accepted, without inventing any completion.
    JSONObject all=cloneJson(fresh);JSONArray every=new JSONArray();for(Object[] mission:CampaignCatalog.ALL)every.put(mission[1]);
    player(all,1).put("unlocked",every);ProfileBackup151.validateProfiles(all);
    CampaignProgress allProgress=new CampaignProgress(all.getJSONObject("campaign").toString(),names);
    for(Object[] mission:CampaignCatalog.ALL)need(allProgress.missionUnlocked("Branch",(String)mission[1]),"supported explicit mission rejected");
    need(!allProgress.completed("Branch","expbonus"),"full access array becomes completion");
    invalidProfile(encoded,"string unlock-all",p->player(p,0).put("unlockAll","true"));
    invalidProfile(encoded,"numeric unlock-all",p->player(p,0).put("unlockAll",1));
    invalidProfile(encoded,"null unlock-all",p->player(p,0).put("unlockAll",JSONObject.NULL));
    invalidProfile(encoded,"object unlocked",p->player(p,0).put("unlocked",new JSONObject()));
    invalidProfile(encoded,"string unlocked",p->player(p,0).put("unlocked","expbonus"));
    invalidProfile(encoded,"null unlocked",p->player(p,0).put("unlocked",JSONObject.NULL));
    invalidProfile(encoded,"numeric mission",p->player(p,0).put("unlocked",new JSONArray().put(599)));
    invalidProfile(encoded,"unknown unlocked mission",p->player(p,0).put("unlocked",new JSONArray().put("expbonus-unknown")));
    invalidProfile(encoded,"null unlocked mission",p->player(p,0).put("unlocked",new JSONArray().put(JSONObject.NULL)));
    invalidProfile(encoded,"duplicate unlocked mission",p->player(p,0).put("unlocked",new JSONArray().put("expbonus").put("expbonus")));
    invalidProfile(encoded,"oversized unlocked list",p->{JSONArray list=new JSONArray();for(int i=0;i<=CampaignCatalog.ALL.length;i++)list.put("terran01");player(p,0).put("unlocked",list);});
    reject(encoded,"new progress with corrupted save",e->{byte[] bytes=e.get("saves/slot-6.obwsave");bytes[bytes.length/2]^=1;});
    // New progress metadata must roll back with all six saves, even when the
    // preferences backend throws after persisting the incoming profile bytes.
    for(boolean after:new boolean[]{false,true}) {
      File files=directory("progress-failure152-"+after);JSONObject prior=cloneJson(fresh);player(prior,0).put("unlockAll",false);player(prior,1).put("unlocked",new JSONArray().put("expbonus"));
      Prefs fail=new Prefs(prior);saves(files,9);fail.failures=1;fail.failAfterWrite=after;
      boolean failed=false;try{ProfileBackup151.importArchive(files,fail,new ByteArrayInputStream(encoded));}catch(IOException expected){failed=true;}
      need(failed,"new progression preference failure surfaced");assertProfile(fail,prior);assertSaves(files,9);need(!new File(files,"profile-restore151").exists(),"new progression rollback cleans staging");
    }
    System.out.println("PASS build152 optional progression fields: old backups, per-player override, explicit IDs, true wins, six save identities, malformed fields and atomic rollback");
  }


  static void starts156(byte[] legacy)throws Exception {
    JSONObject fresh=profile("Pilot",42);JSONArray players=fresh.getJSONObject("campaign").getJSONArray("players");
    player(fresh,0).put("completed",new JSONArray()).put("startedCampaigns",new JSONArray().put("zerg").put("expterran"));
    fresh.getJSONArray("profiles").put("Other");players.put(player(profile("Other",43),0).put("completed",new JSONArray()).put("startedCampaigns",new JSONArray()));
    File source=directory("starts-source156"),target=directory("starts-target156");saves(source,42);Prefs original=new Prefs(fresh),restored=new Prefs(profile("Replace",3));byte[] encoded=export(source,original);
    ProfileBackup151.importArchive(target,restored,new ByteArrayInputStream(encoded));assertProfile(restored,fresh);assertSaves(target,42);
    CampaignProgress actual=new CampaignProgress(restored.data.getJSONObject("campaign").toString(),Arrays.asList("Pilot","Other"));
    need(actual.campaignStarted("Pilot","zerg")&&actual.campaignStarted("Pilot","expterran"),"Started campaign lost in archive");
    need(!actual.campaignStarted("Pilot","protoss")&&!actual.campaignStarted("Other","zerg"),"Started campaigns leaked across campaigns/profiles");
    need(!actual.completed("Pilot","zerg01")&&!actual.missionUnlocked("Pilot","zerg02"),"Backup start fabricated progress");
    String owner=actual.playerId("Pilot");need(owner.equals("00000000-0000-4000-8000-000000000042"),"Start backup changed immutable ID");
    restored.data.put("campaign",new JSONObject(actual.serialize()));ProfileBackup151.importArchive(target,restored,new ByteArrayInputStream(export(source,restored)));
    actual=new CampaignProgress(restored.data.getJSONObject("campaign").toString(),Arrays.asList("Pilot","Other"));need(actual.campaignStarted("Pilot","zerg"),"Started campaign lost on second roundtrip");
    for(boolean after:new boolean[]{false,true}) {
      File files=directory("starts-rollback156-"+after);Prefs prefs=new Prefs(fresh);saves(files,42);prefs.failures=1;prefs.failAfterWrite=after;
      boolean rejected=false;try{ProfileBackup151.importArchive(files,prefs,new ByteArrayInputStream(legacy));}catch(IOException expected){rejected=true;}
      need(rejected,"Start state rollback failure not surfaced");assertProfile(prefs,fresh);assertSaves(files,42);
    }
    invalidProfile(encoded,"started object instead of array",p->player(p,0).put("startedCampaigns",new JSONObject()));
    invalidProfile(encoded,"started string instead of array",p->player(p,0).put("startedCampaigns","zerg"));
    invalidProfile(encoded,"started null instead of array",p->player(p,0).put("startedCampaigns",JSONObject.NULL));
    invalidProfile(encoded,"unknown campaign",p->player(p,0).put("startedCampaigns",new JSONArray().put("wrong")));
    invalidProfile(encoded,"mission instead of campaign",p->player(p,0).put("startedCampaigns",new JSONArray().put("zerg01")));
    invalidProfile(encoded,"duplicate campaign",p->player(p,0).put("startedCampaigns",new JSONArray().put("zerg").put("zerg")));
    invalidProfile(encoded,"number instead of campaign",p->player(p,0).put("startedCampaigns",new JSONArray().put(1)));
    invalidProfile(encoded,"too many started campaigns",p->player(p,0).put("startedCampaigns",new JSONArray(Arrays.asList("terran","zerg","protoss","expprotoss","expterran","expzerg","terran"))));
    JSONObject all=cloneJson(fresh);player(all,0).put("startedCampaigns",new JSONArray(Arrays.asList(CampaignProgress.CAMPAIGNS)));ProfileBackup151.validateProfiles(all);
    actual=new CampaignProgress(all.getJSONObject("campaign").toString(),Arrays.asList("Pilot","Other"));for(String key:CampaignProgress.CAMPAIGNS)need(actual.campaignStarted("Pilot",key),"Valid campaign start rejected: "+key);
    JSONObject absent=cloneJson(fresh);player(absent,0).remove("startedCampaigns");ProfileBackup151.validateProfiles(absent);
    actual=new CampaignProgress(absent.getJSONObject("campaign").toString(),Arrays.asList("Pilot","Other"));need(!actual.campaignStarted("Pilot","zerg"),"Missing optional field manufactured play");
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
    progression152(valid);starts156(valid);
    // Empty player/save installations remain valid portable backups.
    File empty=directory("empty");Prefs none=new Prefs(new JSONObject().put("profiles",new JSONArray()).put("profile","")
      .put("campaign",new JSONObject().put("version",1).put("players",new JSONArray()).put("retiredNames",new JSONArray())));
    output=new ByteArrayOutputStream();ProfileBackup151.exportArchive(empty,none,output);
    ProfileBackup151.importArchive(destination,restored,new ByteArrayInputStream(output.toByteArray()));assertProfile(restored,none.data);
    need(new File(destination,"saves").list().length==0,"empty backup replaces old slots");
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"malformedArchives\":"+rejections+",\"interruptedStages\":"+recoveries+"}");
  }
}
