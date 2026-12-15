package org.openbw.androidtest;
import java.io.*;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.security.MessageDigest;
import java.util.zip.*;
import org.json.*;

/** Language fixtures prove routing and capability boundaries, not downloaded voice translations. */
public final class LocaleAvailability150Test {
  static int checks;
  static void ok(boolean b,String message){checks++;if(!b)throw new AssertionError(message);}
  static void eq(Object a,Object b,String message){ok(Objects.equals(a,b),message+": "+a+" != "+b);}
  static File put(File root,String path,byte[] bytes)throws Exception {File f=new File(root,path);Files.createDirectories(f.toPath().getParent());Files.write(f.toPath(),bytes);return f;}
  static File text(File root,String path,String value)throws Exception{return put(root,path,value.getBytes(StandardCharsets.UTF_8));}
  static File dir(File root,String path)throws Exception {File f=new File(root,path);Files.createDirectories(f.toPath());return f;}
  static byte[] table(String value)throws Exception {int count=228;byte[] string=value.getBytes("windows-1251"),out=new byte[2+count*2+count*(string.length+1)];out[0]=(byte)count;for(int i=0;i<count;i++){int offset=2+count*2+i*(string.length+1);out[2+i*2]=(byte)offset;out[3+i*2]=(byte)(offset>>8);System.arraycopy(string,0,out,offset,string.length);}return out;}
  static byte[] audio(){byte[] b=new byte[108];System.arraycopy("RIFF".getBytes(StandardCharsets.US_ASCII),0,b,0,4);b[4]=100;System.arraycopy("WAVEfmt ".getBytes(StandardCharsets.US_ASCII),0,b,8,8);b[16]=16;b[20]=1;b[22]=1;b[24]=64;b[25]=31;b[28]=(byte)128;b[29]=62;b[32]=2;b[34]=16;System.arraycopy("data".getBytes(StandardCharsets.US_ASCII),0,b,36,4);b[40]=64;return b;}
  static String sha(File f)throws Exception {byte[] hash=MessageDigest.getInstance("SHA-256").digest(Files.readAllBytes(f.toPath()));StringBuilder s=new StringBuilder();for(byte b:hash)s.append(String.format(Locale.ROOT,"%02x",b&255));return s.toString();}
  static String path(String code,String relative){return "locales/"+GameLocales149.tag(code)+"/assets/"+relative;}
  static void language(File pack,String code,String label)throws Exception {
    text(pack,path(code,"rez/stat_txt.json"),new JSONArray().put(new JSONObject().put("Key","FIRST_UNIT_STRING").put("Value",label)).toString());
    text(pack,path(code,"rez/rc3.json"),new JSONArray().put(new JSONObject().put("Key","cancel-1").put("Value",label+" Cancel")).toString());
    text(pack,path(code,"rez/estt01_hd.txt"),"</BACKGROUND glue/a.dds>\n"+label+" story\n</PAGE>\n");
    for(String name:new String[]{"tmawht00","tmayes00","tmapss00"})put(pack,path(code,"sound/terran/marine/"+name+".wav"),audio());
  }
  static void bind(File root,File pack,String code,File source,String textCode)throws Exception {
    String name=CampaignData.filename("terran01");File base=new File(root,name);Files.copy(source.toPath(),base.toPath(),StandardCopyOption.REPLACE_EXISTING);
    File target=new File(pack,"locales/"+GameLocales149.tag(code)+"/game/"+name);Files.createDirectories(target.toPath().getParent());Files.copy(source.toPath(),target.toPath(),StandardCopyOption.REPLACE_EXISTING);
    text(pack,"locales/"+GameLocales149.tag(code)+"/game/"+name+".base-sha256",sha(base));text(pack,"locales/"+GameLocales149.tag(code)+"/game/"+name+".text-language149",textCode);
  }
  static void rewriteZip(File source,File destination,String marker)throws Exception {
    try(ZipFile z=new ZipFile(source);ZipOutputStream out=new ZipOutputStream(new FileOutputStream(destination))) {
      Enumeration<? extends ZipEntry> all=z.entries();while(all.hasMoreElements()){ZipEntry e=all.nextElement();out.putNextEntry(new ZipEntry(e.getName()));out.write(NativeData.read(z.getInputStream(e),64<<20));out.closeEntry();}
      out.putNextEntry(new ZipEntry("authored-change150.txt"));out.write(marker.getBytes(StandardCharsets.UTF_8));out.closeEntry();
    }
  }
  static List<String> voices(File bundle)throws Exception {try(ZipFile z=new ZipFile(bundle)){JSONObject m=new JSONObject(new String(NativeData.read(z.getInputStream(z.getEntry("manifest.json")),131072),StandardCharsets.UTF_8));JSONArray rows=m.getJSONArray("entries");List<String> out=new ArrayList<>();for(int i=0;i<rows.length();i++){String name=rows.getJSONObject(i).getString("name").replace('\\','/');if(name.endsWith(".wav"))out.add(name);}return out;}}
  public static void main(String[] args)throws Exception {
    File out=dir(new File(args[0]),"test"),owned=new File(args[1]),empty=dir(out,"empty"),game=dir(out,"game"),campaign=new File(args[5]);
    NativeBridge.defaultTable=Files.readAllBytes(Paths.get(args[2]));PortText.load(new FileInputStream(args[3]));StockText143.load(new FileInputStream(args[4]));
    GameLocales149.Selection absent=GameLocales149.inspectFresh150(empty,null);eq(absent.mediaCodes().length,0,"Empty app does not advertise installed English audio");ok(absent.capabilities150("ru").appText,"Russian app translation exists independently");ok(!absent.capabilities150("ru").gameText,"Builtin Russian not imported game text");
    File mpq=dir(game,"mpq");Files.createLink(new File(mpq,"StarDat.mpq").toPath(),new File(args[6]).toPath());
    GameLocales149.Selection original=GameLocales149.inspectFresh150(game,null);GameLocales149.Capability en=original.capabilities150("en");ok(en.gameText&&en.baseLanguage,"Real original MPQ text detected");eq(en.unitVoiceFiles,3,"Original MPQ human voice records found");eq(en.campaignTextMissions,0,"StarDat alone not campaign text");eq(en.campaignVoiceMissions,0,"StarDat alone not campaign voices");
    File mixed=dir(out,"mixed"),mixedMpq=dir(mixed,"mpq");Files.createLink(new File(mixedMpq,"StarDat.mpq").toPath(),new File(args[6]).toPath());File patch=text(mixed,"mpq/patch_rt.mpq","synthetic text-only archive boundary");NativeBridge.tables.put(patch.getPath(),table("Морпех Призрак Трутень Зерг"));
    GameLocales149.Selection mixedLanguages=GameLocales149.inspectFresh150(mixed,null);eq(mixedLanguages.baseLanguage,"ru","Russian text patch is effective game text");eq(mixedLanguages.capabilities150("ru").unitVoiceFiles,0,"Russian text patch does not relabel English unit voices");eq(mixedLanguages.capabilities150("en").unitVoiceFiles,3,"Voice provenance follows English StarDat");eq(mixedLanguages.resolveMedia("auto"),"en","Automatic voices follow real supplying archive");
    File broken=dir(out,"broken");put(broken,"mpq/StarDat.mpq",new byte[32]);GameLocales149.Selection bad=GameLocales149.inspectFresh150(broken,null);eq(bad.mediaCodes().length,0,"Corrupt32byte core is not English audio");ok(!bad.capabilities150("en").gameText,"Corrupt core is not game text");
    File stale=dir(out,"stale");text(stale,"locale-info149.json","{\"schema\":149,\"preferredText\":\"ruru\",\"preferredAudio\":\"ruru\",\"textLocales\":[\"ruru\"],\"audioLocales\":[\"ruru\"],\"campaignLocales\":[\"ruru\"]}");
    GameLocales149.Selection s=GameLocales149.inspectFresh150(game,stale);eq(s.resolveMedia("auto"),"en","Unavailable declared Russian audio falls back to realEnglish");ok(!s.capabilities150("ru").hasAnyMedia(),"Stale catalogue cannot grant Russian media");
    text(stale,path("ru","rez/stat_txt.json"),"nonempty but invalid");text(stale,path("ru","rez/rc3.json"),"{}");put(stale,path("ru","sound/terran/marine/tmawht00.wav"),new byte[90]);
    s=GameLocales149.inspectFresh150(game,stale);ok(!s.capabilities150("ru").gameText&&!s.capabilities150("ru").hasVoices(),"Malformed text/audio rejected");
    byte[] fakeOgg=new byte[64];fakeOgg[0]='O';fakeOgg[1]='g';fakeOgg[2]='g';fakeOgg[3]='S';put(stale,path("ru","sound/terran/marine/tmawht00.wav"),fakeOgg);s=GameLocales149.inspectFresh150(game,stale);ok(!s.capabilities150("ru").hasVoices(),"Oggmagic withoutfirstpacket notspeech");
    byte[] brokenWave=audio();brokenWave[40]=(byte)255;put(stale,path("ru","sound/terran/marine/tmawht00.wav"),brokenWave);s=GameLocales149.inspectFresh150(game,stale);ok(!s.capabilities150("ru").hasVoices(),"TruncatedWAVEdatapayload notspeech");
    text(stale,path("it","rez/rc3.json"),"[{\"Key\":\"cancel-1\",\"Value\":\"Annulla\"}]");s=GameLocales149.inspectFresh150(game,stale);ok(s.capabilities150("it").menuText&&!s.capabilities150("it").gameText,"RC3-only menus not unit/game text");
    text(stale,path("pl","smk/zerg1.srt"),"1\n00:00:00,000 --> 00:00:02,000\nJimmy…\n");byte[] webm=new byte[40];webm[0]=0x1a;webm[1]=0x45;webm[2]=(byte)0xdf;webm[3]=(byte)0xa3;put(stale,path("pl","sd/smk/zerg1.webm"),webm);
    s=GameLocales149.inspectFresh150(game,stale);ok(!s.capabilities150("pl").hasAnyMedia(),"Shared movie andSRT not evidence of translated Polish campaign/voices");eq(s.capabilities150("pl").movieFiles,1,"Movie presence counted separately");
    GameLocales149.Selection real=GameLocales149.inspectFresh150(game,owned);eq(Arrays.toString(real.mediaCodes()),"[en]","Owned shared foreign assets do not advertise other voicepacks");
    long start=System.nanoTime();for(int i=0;i<3;i++)GameLocales149.inspectFresh150(game,owned);long average=(System.nanoTime()-start)/3/1000000;
    String[] codes=GameLocales149.allCodes150();eq(codes.length,13,"All supported locale codes exposed");
    for(String code:codes) {
      File pack=dir(out,"locale-"+code),localGame=dir(out,"game-"+code);String label="Locale "+code;
      language(pack,code,label);bind(localGame,pack,code,campaign,GameLocales149.tag(code));
      for(String voice:voices(campaign))put(pack,path(code,voice),audio());
      File baseMission=new File(localGame,CampaignData.filename("terran01"));eq(GameLocales149.cachedHash150(baseMission),null,"Cold root not prehashed "+code);
      GameLocales149.inspect(localGame,pack);eq(GameLocales149.cachedHash150(baseMission),null,"Lightweight startup inspection neverhashesarchive "+code);
      s=GameLocales149.inspectFresh150(localGame,pack);GameLocales149.Capability cap=s.capabilities150(code);
      ok(cap.gameText&&cap.menuText,"Installed labels "+code);eq(cap.unitVoiceFiles,3,"Unitvoices category "+code);eq(cap.campaignTextMissions,1,"Translatedboundcampaign category "+code);eq(cap.campaignVoiceMissions,1,"Missionvoices category "+code);eq(cap.missing150(false).length,0,"Installed campaign categories "+code);
      GameLocales149.configure(localGame,pack,code,code);PortText.select(code);eq(StockText143.unit(0,"bad"),label,"Selectedunitlabel contentwins "+code);eq(PortText.known("Cancel"),label+" Cancel","Selectedmenutextwins "+code);
      ok(GameLocales149.mediaFile("sound/terran/marine/tmawht00.wav").getPath().contains(GameLocales149.tag(code)),"Selectedunitvoicepathwins "+code);ok(GameLocales149.mediaFile(voices(campaign).get(0)).getPath().contains(GameLocales149.tag(code)),"Selectedmissionvoicepathwins "+code);
      ok(GameLocales149.mediaText("rez/estt01_hd.txt",262144).contains(label+" story"),"Selectedstorycontentwins "+code);ok(GameLocales149.campaignSource(localGame,CampaignData.filename("terran01")).getPath().contains("locales"),"Selectedboundcampaignwins "+code);
      eq(GameLocales149.campaignCode(),code,"Briefing/maptext usesactualselectedlocale "+code);
      text(pack,path(code,"sd/smk/test.srt"),code+" subtitle");text(pack,path("en","smk/test.srt"),"English fallback");
      ok(GameLocales149.mediaFile("smk/test.srt").getPath().contains(GameLocales149.tag(code)),"Subtitlevariantselectedlocale precedesfallback "+code);
      // A generated translated mission remains usable when its raw extraction is absent.
      Files.delete(new File(pack,path(code,"rez/stat_txt.json")).toPath());s=GameLocales149.inspectFresh150(localGame,pack);ok(!s.capabilities150(code).gameText&&s.capabilities150(code).campaignTextMissions==1,"Boundcampaign retained independently ofgametable "+code);
    }
    File cold=dir(out,"cold-campaign-only"),coldGame=dir(out,"cold-game");bind(coldGame,cold,"ru",campaign,"ruru");File coldRoot=new File(coldGame,CampaignData.filename("terran01"));eq(GameLocales149.cachedHash150(coldRoot),null,"Restart has no verified campaign hash");
    GameLocales149.inspect(coldGame,cold);eq(GameLocales149.cachedHash150(coldRoot),null,"Light startup snapshot avoids campaign hash");
    // The renderer startup executes this production sequence before loading archives.
    GameLocales149.inspectFresh150(coldGame,cold);GameLocales149.configure(coldGame,cold,"en","ru");eq(GameLocales149.mediaCode(),"ru","Saved campaign-only preference survives cold worker startup");ok(GameLocales149.campaignSource(coldGame,coldRoot.getName()).getPath().contains("locales/ruru"),"First mission uses saved campaign-only overlay");
    File partial=dir(out,"partial");put(partial,path("ru","sound/terran/marine/tmawht00.wav"),audio());s=GameLocales149.inspectFresh150(empty,partial);GameLocales149.Capability ru=s.capabilities150("ru");ok(ru.hasAnyMedia(),"Partialhumanvoice available");eq(ru.campaignVoiceMissions,0,"Oneunitvoice notcampaignvoice");eq(ru.missing150(false).length,3,"Partialvoice reportsallincompletecategories");
    Files.delete(new File(partial,path("ru","sound/terran/marine/tmawht00.wav")).toPath());s=GameLocales149.inspectFresh150(empty,partial);ok(!s.capabilities150("ru").hasAnyMedia(),"Finalguard seesdeletednestedvoice despiteunchangedmanifest");
    File audioOnly=dir(out,"audio-only");language(audioOnly,"ru","Russian");bind(game,audioOnly,"ru",campaign,"base");for(String voice:voices(campaign))put(audioOnly,path("ru",voice),audio());s=GameLocales149.inspectFresh150(game,audioOnly);ru=s.capabilities150("ru");eq(ru.campaignTextMissions,0,"Audioonlybundle nottranslatedcampaigntext");eq(ru.campaignVoiceMissions,1,"Audioonlybundle retainsmissionvoicecategory");
    GameLocales149.configure(game,audioOnly,"en","ru");GameLocales149.campaignSource(game,CampaignData.filename("terran01"));eq(GameLocales149.campaignCode(),"en","Audioonlycampaignkeepsbasetextcharset");
    // A damaged compact cache or localized projection must not make intact installed gameplay unreachable.
    File baseline=new File(game,CampaignData.filename("terran01"));
    File projected=GameLocales149.campaignSource(game,baseline.getName());
    List<File> opened=new ArrayList<>();List<Boolean> rebuilds=new ArrayList<>();
    GameLocales149.loadCampaign(game,1,(file,rebuild)->{
      opened.add(file);rebuilds.add(rebuild);
      if(file.equals(projected))throw new IllegalStateException("map is missing required chunk 'MTXM'");
    });
    eq(opened,Arrays.asList(projected,projected,baseline),"Bound projection recovery uses the same original mission");
    eq(rebuilds,Arrays.asList(false,true,false),"Derived cache gets one clean retry");
    eq(GameLocales149.campaignCode(),GameLocales149.campaignBaseCode192(),"Original fallback uses original text encoding");
    opened.clear();
    GameLocales149.loadCampaign(game,1,(file,rebuild)->{
      opened.add(file);
      if(!rebuild)throw new IllegalStateException("map is missing required chunk 'VER '");
    });
    eq(opened,Arrays.asList(projected,projected),"Single-copy stale cache recovered without switching missions");
    try {
      GameLocales149.loadCampaign(game,1,(file,rebuild)->{throw new IllegalStateException("unrelated engine failure");});
      throw new AssertionError("Unrelated failure was swallowed");
    } catch(IllegalStateException expected) {eq(expected.getMessage(),"unrelated engine failure","Unexpected error remains actionable");}
    GameLocales149.clear();
    try {
      GameLocales149.loadCampaign(game,1,(file,rebuild)->{throw new IllegalStateException("map is missing required chunk 'UNIT'");});
      throw new AssertionError("Incomplete single-source campaign reported success");
    } catch(IllegalStateException expected) {ok(expected.getMessage().contains("Wasteland")&&expected.getMessage().contains("UNIT"),"Unrecoverable error names mission and missing gameplay");}
    File changed=new File(game,CampaignData.filename("terran01"));File replacement=new File(game,"replacement.zip");rewriteZip(changed,replacement,"Changed authored mission");Files.move(replacement.toPath(),changed.toPath(),StandardCopyOption.REPLACE_EXISTING);
    GameLocales149.inspectFresh150(game,audioOnly);GameLocales149.configure(game,audioOnly,"en","ru");
    eq(GameLocales149.campaignSource(game,changed.getName()),changed,"Changed root must reject a stale localized mission");
    eq(GameLocales149.stockAudioBinding(changed,changed),-1,"Stale campaign audio binding must be rejected");
    // Loose audio is inventoried independently. Remove it before testing whether
    // the rejected projection alone can still grant any mission voice coverage.
    for(String voice:voices(campaign))Files.deleteIfExists(new File(audioOnly,path("ru",voice)).toPath());
    s=GameLocales149.inspectFresh150(game,audioOnly);eq(s.capabilities150("ru").campaignVoiceMissions,0,"Valid replaced rootZIP with differenthash invalidates overlaycapability");
    eq(LocaleAvailability150.file(audioOnly,"bad\0path.wav"),null,"Malformedfilename doesnotcrashcapabilityinspection");
    GameLocales149.clear();System.out.println("RESULT "+new JSONObject().put("passed",true).put("checks",checks).put("fixtureLocales",codes.length).put("ownedLocales",new JSONArray(real.mediaCodes())).put("averageFreshInspectionMs",average));
  }
}
