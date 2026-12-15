package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import org.json.*;

public final class PlayerStatistics195Test {
  static int checks;
  static final String A="00000000-0000-4000-8000-000000000001",B="00000000-0000-4000-8000-000000000002";
  static void need(boolean value,String why){checks++;if(!value)throw new AssertionError(why);}
  interface Task {void run()throws Exception;}
  static void reject(Task task,String why)throws Exception {boolean failed=false;try{task.run();}catch(Exception expected){failed=true;}need(failed,why);}
  // Independently authored native-wire fixture: combat fields start after the eight base fields.
  static String score(int outcome,int race,int frame) {
    return outcome+"\t"+frame+"\n1\t"+race+"\t2\t103\t104\t1005\t1006\t7007\t108\t109\t110\t111\t7012\t7013\t1014\t1015\t0\t1\t2\tCommander\t0";
  }
  static JSONObject saved(PlayerStatistics195.Session s)throws Exception{return new JSONObject().put(PlayerStatistics195.SAVE_KEY,s.json());}
  static JSONObject profile(String name,String id)throws Exception {
    JSONObject p=ProfileBackup152Test.profile(name,1);ProfileBackup152Test.player(p,0).put("id",id);return p;
  }
  static void model()throws Exception {
    PlayerStatistics195 stats=PlayerStatistics195.read("");
    PlayerStatistics195.Session first=stats.begin(A,PlayerStatistics195.CAMPAIGN);
    need(stats.finish(first,1,score(1,1,88800)),"first win");
    long[] t=stats.entry(A).totals;
    need(t[0]==1&&t[1]==1&&t[2]==0&&t[3]==0,"outcome counters");
    need(t[4]==3729&&t[5]==3729,"simulation frames to game seconds");
    need(t[6]==108&&t[7]==109&&t[8]==110&&t[9]==111,"native combat columns 8,9,10,11");
    need(t[10]==1005&&t[11]==1006,"gathered resource fields 5,6");
    need(!stats.finish(first,1,score(1,1,90000)),"repeated result deduplicates");
    JSONObject checkpoint=saved(first);String before=stats.serialize();
    stats=PlayerStatistics195.read(before);
    need(!stats.finish(stats.resume(checkpoint,A),1,score(1,1,90000)),"reloaded checkpoint preserves credited identity");
    need(stats.serialize().equals(before),"duplicate does not mutate stats");
    PlayerStatistics195.Session loss=stats.begin(A,1),draw=stats.begin(A,2),other=stats.begin(B,1);
    need(stats.finish(loss,2,score(2,0,2400))&&stats.finish(draw,3,score(3,2,4800)),"loss and draw counted");
    need(stats.finish(other,1,score(1,2,240)),"second owner counted");
    t=stats.entry(A).totals;need(t[0]==3&&t[1]==1&&t[2]==1&&t[3]==1,"three outcomes");
    need(t[4]==4030&&t[5]==3729,"total and longest completed-game duration");
    need(Arrays.equals(stats.entry(A).modes,new long[]{1,1,1}),"campaign/custom/local multiplayer breakdown");
    need(Arrays.equals(stats.entry(A).races[0],new long[]{1,0,1,0})&&Arrays.equals(stats.entry(A).races[2],new long[]{1,0,0,1}),"race-specific outcomes");
    need(stats.entry(B).totals[0]==1&&stats.entry(A).totals[6]==324,"owner isolation");
    need(stats.entry(A).credited.size()==1&&stats.entry(A).credited.get(1L)==3,"contiguous credits compress");
    PlayerStatistics195 copy=PlayerStatistics195.read(stats.serialize());
    need(copy.serialize().equals(stats.serialize()),"roundtrip totals, session counter and ledger");
    need(copy.resume(new JSONObject(),A)==null,"old saved game excluded");
    need(copy.resume(checkpoint,B)==null,"wrong profile excluded");
    need(copy.resume(saved(draw),A)==null,"resumed multiplayer excluded");
    JSONObject bad=saved(first);bad.getJSONObject(PlayerStatistics195.SAVE_KEY).put("mode",4294967296L);
    need(copy.resume(bad,A)==null,"mode cannot wrap to campaign");
    bad=saved(first);bad.getJSONObject(PlayerStatistics195.SAVE_KEY).put("number",99);
    need(copy.resume(bad,A)==null,"unissued save number excluded");
    stats.retain(Collections.singleton(B));need(stats.entry(A).totals[0]==0&&stats.entry(B).totals[0]==1,"deleted profile is isolated");
    CampaignProgress cp=new CampaignProgress("",Arrays.asList("Pilot"));String old=cp.playerId("Pilot");
    cp.synchronize(Collections.<String>emptyList());cp.synchronize(Arrays.asList("Pilot"));
    need(!old.equals(cp.playerId("Pilot")),"same display name receives a fresh immutable owner");
    PlayerStatistics195 gaps=PlayerStatistics195.read("");PlayerStatistics195.Session[] sessions=new PlayerStatistics195.Session[5];
    for(int i=0;i<5;i++)sessions[i]=gaps.begin(A,1);
    for(int i:new int[]{0,4,2,1,3})need(gaps.finish(sessions[i],1,score(1,1,24)),"out-of-order result "+i);
    need(gaps.entry(A).credited.size()==1&&gaps.entry(A).credited.get(1L)==5,"range bridges merge without eviction");
  }
  static void invalid()throws Exception {
    for(int frame:new int[]{-1,0,23,24,499,500,501,88800,1000000,Integer.MAX_VALUE}) {
      need(PlayerStatistics195.displaySeconds243(frame)==Math.max(0L,frame)*42L/1000L,"clock disagreement");
    }
    for(int col:new int[]{7,12,13,14,15}) {
      PlayerStatistics195 signed=PlayerStatistics195.read("");
      PlayerStatistics195.Session s=signed.begin(A,1);
      String[] rows=score(1,1,500).split("\n");
      String[] values=rows[1].split("\t");
      values[col]=col==14?"-75":"-2147483648";
      String wire=rows[0]+"\n"+String.join("\t",values);
      need(signed.finish(s,1,wire),"legitimate signed fields dropped match");
      long[] totals=signed.entry(A).totals;
      need(totals[0]==1&&totals[4]==21&&totals[6]==108&&totals[10]==1005,"signed field altered totals");
      need(!signed.finish(s,1,wire),"signed result counted twice");
      for(String bad:new String[]{"-2147483649","--1","-2.5","-"," 1"}) {
        values[col]=bad;
        need(PlayerStatistics195.score(rows[0]+"\n"+String.join("\t",values),1)==null,"invalid signed value accepted");
      }
    }
    for(String raw:new String[]{"", "1", score(2,1,24),score(1,1,24).replace("\t108\t","\t-1\t"),
        score(1,1,24).replace("\t108\t","\t1.5\t"),score(1,1,24).replace("\n1\t","\n0\t"),
        score(1,1,24)+"\n"+score(1,1,24).split("\n")[1],"1\t24\n1\t1",score(1,3,24),score(1,1,-24)}) {
      PlayerStatistics195 stats=PlayerStatistics195.read("");PlayerStatistics195.Session s=stats.begin(A,1);String before=stats.serialize();
      need(!stats.finish(s,1,raw)&&before.equals(stats.serialize()),"malformed scores cannot mutate totals");
    }
    String neutralOpponent = score(1,3,24).split("\n")[1].replaceFirst("^1", "0");
    need(PlayerStatistics195.score(score(1,1,24)+"\n"+neutralOpponent,1)!=null,"other participants do not discard local campaign results");
    need(PlayerStatistics195.score(score(4,1,24),4)==null,"observer result excluded");
    PlayerStatistics195 stats=PlayerStatistics195.read("");stats.finish(stats.begin(A,1),1,score(1,1,24));
    JSONObject root=new JSONObject(stats.serialize());
    JSONObject wrong=new JSONObject(root.toString());wrong.getJSONArray("players").getJSONObject(0).getJSONArray("totals").put(6,-1);
    reject(()->PlayerStatistics195.read(wrong.toString()),"negative stored count rejected");
    JSONObject string=new JSONObject(root.toString());string.getJSONArray("players").getJSONObject(0).put("next","1");
    reject(()->PlayerStatistics195.read(string.toString()),"string count rejected");
    JSONObject fraction=new JSONObject(root.toString());fraction.getJSONArray("players").getJSONObject(0).put("next",new java.math.BigDecimal("9007199254740990.1"));
    reject(()->PlayerStatistics195.read(fraction.toString()),"fractional high count rejected without double rounding");
    JSONObject ledger=new JSONObject(root.toString());ledger.getJSONArray("players").getJSONObject(0).put("credited",new JSONArray());
    reject(()->PlayerStatistics195.read(ledger.toString()),"missing dedup ledger rejected");
    JSONObject race=new JSONObject(root.toString());race.getJSONArray("players").getJSONObject(0).getJSONArray("races").put(1,new JSONArray(new long[]{1,0,1,0}));
    reject(()->PlayerStatistics195.read(race.toString()),"race result mismatch rejected");
    JSONObject duplicate=new JSONObject(root.toString());duplicate.getJSONArray("players").put(duplicate.getJSONArray("players").getJSONObject(0));
    reject(()->PlayerStatistics195.read(duplicate.toString()),"duplicate owners rejected");
  }
  static void progressAndText(String translations)throws Exception {
    CampaignProgress cp=new CampaignProgress("",Arrays.asList("Pilot","Other"));cp.setUnlockAll("Pilot",true);
    need(cp.completedStageCount195("Pilot","terran")==0,"unlock all does not fabricate wins");
    cp.record(cp.playerId("Pilot"),"terran12",1,true,false,false);
    need(cp.completedStageCount195("Pilot","terran")==1,"last mission alone is one completed stage");
    for(String id:new String[]{"expterran05a","expterran05b","expzerg04a","expzerg04f"})cp.record(cp.playerId("Pilot"),id,1,true,false,false);
    need(cp.completedStageCount195("Pilot","expterran")==1&&cp.completedStageCount195("Pilot","expzerg")==1,"branch variants count once");
    need(cp.completedStageCount195("Other","terran")==0,"campaign progress isolation");
    int total=0;for(String key:CampaignProgress.CAMPAIGNS)total+=CampaignProgress.stageCount195(key);need(total==56,"56 canonical campaign stages");
    try(InputStream in=new FileInputStream(translations)){PortText.load(in);}PortText.language="en";
    PlayerStatistics195 stats=PlayerStatistics195.read("");stats.finish(stats.begin(cp.playerId("Pilot"),0),1,score(1,1,88800));
    String text=PlayerStatisticsText195.format(stats.entry(cp.playerId("Pilot")),cp,"Pilot");
    need(text.contains("Units killed: 108")&&text.contains("Buildings lost: 111"),"popup labels exact combat totals");
    need(text.contains("Completed-game time: 1:02:09")&&text.contains("Win rate: 100%"),"readable time and win rate");
    need(text.contains("Completed games: 3\nWins: 3") && text.contains("Campaign games: 3")
        && text.contains("Wins recovered from campaign progress: 2"),"old victories recovered without double-counting the logged campaign win");
    String legacy=PlayerStatisticsText195.format(PlayerStatistics195.read("").entry(cp.playerId("Pilot")),cp,"Pilot");
    need(legacy.contains("Completed games: 3\nWins: 3") && legacy.contains("Terran: 2") && legacy.contains("Zerg: 1")
        && !legacy.contains("No completed games recorded yet"),"legacy campaign-only profile has accurate results and race totals");
    need(text.contains("Campaign stages completed: 3 / 56"),"real existing progress shown");
    need(text.contains("games started in 1.9.5 or later")&&text.contains("resumed multiplayer games are not counted"),"tracking scope visible");
    need(!text.contains("Units produced")&&!text.contains("spent")&&!text.contains("session"),"omit ambiguous and internal metrics");
    for(String lang:new String[]{"ru","de","es","fr","zh","zh-TW","ko","ja"}) {
      PortText.language=lang;String translated=PlayerStatisticsText195.format(stats.entry(cp.playerId("Pilot")),cp,"Pilot");
      need(!translated.contains("Completed games:")&&!translated.contains("Match statistics are recorded"),"localized popup "+lang);
    }
    PortText.language="en";
  }
  static void backups(File root)throws Exception {
    ProfileBackup152Test.root=root;need(root.mkdirs(),"stats backup fixtures");
    PlayerStatistics195 stats=PlayerStatistics195.read("");PlayerStatistics195.Session session=stats.begin(A,1);stats.finish(session,1,score(1,1,24));stats.begin(B,1);
    JSONObject p=profile("Pilot",A);p.put("statistics",new JSONObject(stats.serialize()));
    reject(()->ProfileBackup151.validateProfiles(p),"foreign statistics owner invalid for archive");
    stats.retain(Collections.singleton(A));p.put("statistics",new JSONObject(stats.serialize()));ProfileBackup151.validateProfiles(p);
    File source=ProfileBackup152Test.directory("source"),destination=ProfileBackup152Test.directory("destination");
    ProfileBackup152Test.saves(source,42);ProfileBackup152Test.saves(destination,9);
    ProfileBackup152Test.Prefs original=new ProfileBackup152Test.Prefs(p),restored=new ProfileBackup152Test.Prefs(profile("Other",B));
    byte[] archive=ProfileBackup152Test.export(source,original);
    ProfileBackup151.importArchive(destination,restored,new ByteArrayInputStream(archive));
    need(restored.data.similar(p),"stats and immutable profile survive ZIP roundtrip");ProfileBackup152Test.assertSaves(destination,42);
    PlayerStatistics195 imported=PlayerStatistics195.read(restored.data.getJSONObject("statistics").toString());
    need(!imported.finish(imported.resume(saved(session),A),1,score(1,1,480)),"backup restore still deduplicates older checkpoint");
    JSONObject campaignOnly=profile("Pilot",A);
    ProfileBackup152Test.player(campaignOnly,0).put("completed",new JSONArray(Arrays.asList("terran01","terran02","terran03")));
    ProfileBackup152Test.Prefs oldBackup=new ProfileBackup152Test.Prefs(campaignOnly);
    byte[] oldZip=ProfileBackup152Test.export(source,oldBackup);
    ProfileBackup151.importArchive(destination,restored,new ByteArrayInputStream(oldZip));
    CampaignProgress restoredCampaign=new CampaignProgress(restored.data.getJSONObject("campaign").toString(),Arrays.asList("Pilot"));
    String restoredText=PlayerStatisticsText195.format(PlayerStatistics195.read("").entry(A),restoredCampaign,"Pilot");
    need(restoredText.contains("Completed games: 3\nWins: 3") && restoredText.contains("Campaign stages completed: 3 / 56"),"pre-statistics ZIP restores confirmed wins");
    JSONObject old=profile("Pilot",A);need(PlayerStatistics195.read(PlayerStatistics195.restored(old,stats.serialize())).entry(A).totals[0]==1,"old backup preserves matching owner statistics");
    need(PlayerStatistics195.read(PlayerStatistics195.restored(profile("Pilot",B),stats.serialize())).entry(A).totals[0]==0,"same-name foreign backup cannot inherit history");
    for(boolean after:new boolean[]{false,true}) {
      File failed=ProfileBackup152Test.directory("failure-"+after);ProfileBackup152Test.saves(failed,9);
      JSONObject oldStats=profile("Pilot",A);PlayerStatistics195 previous=PlayerStatistics195.read("");previous.finish(previous.begin(A,1),2,score(2,0,240));oldStats.put("statistics",new JSONObject(previous.serialize()));
      ProfileBackup152Test.Prefs prefs=new ProfileBackup152Test.Prefs(oldStats);prefs.failures=1;prefs.failAfterWrite=after;
      reject(()->ProfileBackup151.importArchive(failed,prefs,new ByteArrayInputStream(archive)),"injected preferences failure "+after);
      need(prefs.data.similar(oldStats),"statistics roll back with IDs "+after);ProfileBackup152Test.assertSaves(failed,9);
    }
    ProfileBackup152Test.invalidProfile(archive,"bad statistics counter",v->v.getJSONObject("statistics").getJSONArray("players").getJSONObject(0).put("next",-1));
  }
  static void bound()throws Exception {
    PlayerStatistics195 large=PlayerStatistics195.read("");JSONObject p=new JSONObject().put("profile","Pilot0").put("profiles",new JSONArray());
    JSONObject campaign=new JSONObject().put("version",1).put("players",new JSONArray());p.put("campaign",campaign);
    for(int i=0;i<32;i++) {
      String name="Pilot"+i,id=String.format(Locale.ROOT,"00000000-0000-4000-8000-%012d",i);
      p.getJSONArray("profiles").put(name);JSONObject player=ProfileBackup152Test.player(profile(name,id),0);
      JSONArray missions=new JSONArray();for(Object[] m:CampaignCatalog.ALL)missions.put(m[1]);player.put("completed",missions).put("unlocked",missions);campaign.getJSONArray("players").put(player);
      large.begin(id,1);PlayerStatistics195.Entry e=large.entry(id);e.next=PlayerStatistics195.MAX;
      e.totals[0]=e.totals[1]=e.modes[1]=e.races[1][0]=e.races[1][1]=256;
      for(int n=4;n<e.totals.length;n++)e.totals[n]=PlayerStatistics195.MAX;
      for(int n=0;n<256;n++){long value=PlayerStatistics195.MAX-512+2*n;e.credited.put(value,value);}
    }
    PlayerStatistics195.read(large.serialize());p.put("statistics",new JSONObject(large.serialize()));ProfileBackup151.validateProfiles(p);
    JSONObject manifest=new JSONObject().put("version",1).put("profile",p).put("saves",new JSONArray());
    for(int n=0;n<6;n++)manifest.getJSONArray("saves").put(new JSONObject().put("slot",n).put("bytes",ProfileBackup151.SAVE_LIMIT).put("sha256",String.join("",Collections.nCopies(64,"f"))));
    need(manifest.toString().getBytes(StandardCharsets.UTF_8).length<ProfileBackup151.META_LIMIT/2,"worst model ledger plus full campaign metadata has at least 2x manifest headroom");
    JSONObject tooMany=new JSONObject(large.serialize());JSONObject first=tooMany.getJSONArray("players").getJSONObject(0);
    first.getJSONArray("credited").put(new JSONArray().put(PlayerStatistics195.MAX).put(PlayerStatistics195.MAX));
    reject(()->PlayerStatistics195.read(tooMany.toString()),"global ledger bound rejected");
    // A full ledger never evicts older credited IDs to admit another disjoint result.
    PlayerStatistics195.Entry e=large.entry("00000000-0000-4000-8000-000000000000");String before=large.serialize();
    need(!large.finish(new PlayerStatistics195.Session("00000000-0000-4000-8000-000000000000",1,1),1,score(1,1,24))&&before.equals(large.serialize()),"full ledger refuses disjoint result without eviction");
  }
  public static void main(String[] args)throws Exception {
    model();invalid();progressAndText(args[0]);backups(new File(args[1]));bound();
    System.out.println("RESULT "+new JSONObject().put("passed",true).put("checks",checks).put("archiveChecks",ProfileBackup152Test.checks));
  }
}
