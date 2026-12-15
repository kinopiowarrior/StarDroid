package org.openbw.androidtest;
import java.io.*;import java.nio.file.*;import java.util.*;import org.json.*;

public final class ScenarioChain112Test {
  static int checks;
  static void check(boolean okay,String why){checks++;if(!okay)throw new AssertionError(why);}
  interface Throwing {void run()throws Exception;}
  static void rejected(Throwing action,String message)throws Exception {try{action.run();throw new AssertionError(message);}catch(IOException expected){check(expected.getMessage()!=null&&!expected.getMessage().isEmpty(),"Missing resolution error");}}
  static File imported(File files,File cache,String name,int marker)throws Exception {
    Map<String,byte[]> entries=new LinkedHashMap<>();entries.put(name,new byte[]{1,2,3,(byte)marker});
    List<NativeMaps.Staged> staged=NativeMaps.stage(new ByteArrayInputStream(MapFiles92Test.zip(entries)),"Maps.zip",cache);
    check(!staged.get(0).name.contains("/")&&!staged.get(0).name.contains("\\"),"ZIP directory leaked into UI label");
    check(staged.get(0).sourceName112.equals(name),"ZIP source identity discarded");
    return NativeMaps.install(staged.get(0),files,true);
  }
  static NativeCampaign presenter(String name)throws Exception {
    byte[] text=name.getBytes("UTF-8"),chk=new byte[8+4+text.length+1];System.arraycopy("STR ".getBytes("US-ASCII"),0,chk,0,4);int length=chk.length-8;for(int i=0;i<4;i++)chk[4+i]=(byte)(length>>(8*i));chk[8]=1;chk[10]=4;System.arraycopy(text,0,chk,12,text.length);
    NativeCampaign campaign=new NativeCampaign(chk,0,true);NativeBridge.events="41\t1\t0\t0\t0";campaign.poll();return campaign;
  }
  public static void main(String[] args)throws Exception {
    File workspace=Files.createTempDirectory("scenario-chain112-").toFile(),files=new File(workspace,"files"),cache=new File(workspace,"cache");files.mkdirs();cache.mkdirs();
    try {
      File first=imported(files,cache,"CampaignA/Start.scx",1),second=imported(files,cache,"CampaignA/Part 2.SCX",2),other=imported(files,cache,"CampaignB/Part 2.scx",3);
      check(NativeMaps.label(second).equals("Part 2"),"Source metadata changed visible map label");
      check(NativeScenarioChain112.resolve(files,"campaigna/start.scx",".\\PART 2.scx").equals(second),"Case/slash-relative successor failed");
      check(NativeScenarioChain112.resolve(files,"CampaignA/Sub/Start.scx","../Part 2.scx").equals(second),"Parent-directory successor failed");
      check(NativeScenarioChain112.resolve(files,"","campaignB\\Part 2.SCX").equals(other),"Exact authored ZIP path did not disambiguate");
      rejected(()->NativeScenarioChain112.resolve(files,"","Part 2.scx"),"Ambiguous basename chose arbitrary map");
      rejected(()->NativeScenarioChain112.resolve(files,"","Missing.scx"),"Missing successor was accepted");
      rejected(()->NativeScenarioChain112.resolve(files,"","Visible map title"),"Scenario display title accepted as filename");
      rejected(()->NativeScenarioChain112.resolve(files,"","Bad\u0000.scx"),"Control-bearing filename accepted");
      File outside=new File(workspace,"Outside.scx");Files.write(outside.toPath(),new byte[]{9});rejected(()->NativeScenarioChain112.resolve(files,"",outside.getAbsolutePath()),"Resolver opened arbitrary external file");
      File alias=imported(files,cache,"Renamed Chapter.scx",2);check(alias.equals(second),"Renamed identical map was not deduplicated");
      check(NativeScenarioChain112.resolve(files,"CampaignA/Start.scx","Part 2.scx").equals(second),"Reimport lost original source alias");
      check(NativeScenarioChain112.resolve(files,"","Renamed Chapter.scx").equals(second),"Renamed alias did not resolve");
      check(NativeMaps.savedSourceName112(files,second).equals("Renamed Chapter.scx"),"Old-save content identity recovery failed");
      File legacy=imported(files,cache,"Old Map.scm",4);new File(legacy.getParentFile(),legacy.getName().replace(".scx",".names112")).delete();
      check(NativeScenarioChain112.resolve(files,"","OLD MAP.SCM").equals(legacy),"Pre112 .name import stopped resolving");
      check(NativeMaps.savedSourceName112(files,outside).isEmpty(),"Unknown saved map invented source identity");
      NativeCampaign campaign=presenter("CampaignA\\PART 2.SCX");check(campaign.next.equals("campaigna/part 2.scx"),"Production action41 did not capture successor filename");
      NativeCampaign restored=presenter("Ignored.scx");restored.restore(campaign.save());check(restored.next.equals(campaign.next),"Presenter save/restore lost next scenario");
      NativeMapInfo info=NativeMapInfo.parse(Files.readAllBytes(Paths.get(args[0])),GameLanguage.WESTERN);
      MatchSetup previous=new MatchSetup(false);previous.speed=4;previous.difficulty=3;previous.heroMode=true;previous.freeForAll=true;
      MatchSetup next=NativeScenarioChain112.setup(previous,info,2,3);check(next.useMapSettings&&!next.heroMode&&!next.freeForAll&&!next.teamGame&&next.speed==4&&next.difficulty==3,"Chained map inherited old scenario/game rules");
      check(next.nativeEudTiming()==2&&next.nativeEudOptions109()==3,"Chained map lost its own EUD preferences");next.checkMapSettings(info.owners,info.races,info.forces);MatchSetup.read(next.json(),false);checks+=2;
      ScenarioAdvance112Harness h=new ScenarioAdvance112Harness(files,info);h.customSetup=next;h.activeMapName112="CampaignA/Start.scx";h.campaign=restored;h.lastOutcome=1;
      h.advance();check(h.started.equals(second)&&h.customSetup.useMapSettings&&h.starts==1,"Actual advanceMission ignored imported UMS successor");
      for(int outcome:new int[]{0,2,3}){h.reset();h.lastOutcome=outcome;h.advance();check(h.starts==0&&h.campaignMenu==1,"Defeat/draw/unfinished match chained scenario");}
      h.reset();h.replayGame=true;h.advance();check(h.starts==0,"Replay triggered live scenario launch");
      h.reset();h.multiplayerGame=true;h.advance();check(h.starts==0&&h.mainMenu==1,"Multiplayer attempted cross-scenario synchronization");
      h.reset();h.customSetup.useMapSettings=false;h.advance();check(h.starts==0,"Melee consumed UMS successor");h.customSetup.useMapSettings=true;
      h.reset();h.campaign.next="";h.advance();check(h.starts==0&&h.campaignMenu==1,"Empty successor launched a map");
      h.reset();h.campaign.next="Missing.scx";h.advance();check(h.starts==0&&h.customMenu==1&&h.modal.equals("map-error")&&h.hint.contains("not imported"),"Missing successor lacked usable map/import screen");
      h.reset();h.activeMapName112="";h.campaign.next="Part 2.scx";h.advance();check(h.starts==0&&h.hint.contains("More than one"),"Ambiguous successor launched arbitrary map");
      h.reset();h.currentMission=new JSONObject().put("next",42).put("game","starcraft").put("id","old");h.missions.put(new JSONObject().put("code",42).put("game","starcraft").put("id","new").put("prefix","campaign/new/"));h.advance();check(h.catalogStarts==1&&h.starts==0,"Stock campaign catalog flow changed");
      System.out.println("RESULT {\"build\":112,\"passed\":true,\"checks\":"+checks+",\"actualAdvanceMission\":true,\"actualAction41Presenter\":true,\"localOnly\":true}");
    } finally {Files.walk(workspace.toPath()).sorted(Comparator.reverseOrder()).forEach(path->{try{Files.delete(path);}catch(IOException ignored){}});}
  }
}
