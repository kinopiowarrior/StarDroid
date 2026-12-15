package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.*;
import java.nio.file.*;
import java.util.*;
import org.json.*;
import javax.imageio.ImageIO;

/** Executes real RC3 import and CHK/BIN/TBL decoding with synthetic byte fixtures. */
final class NormalI18n192Test {
  static int checks;
  static void eq(Object actual,Object expected,String message) {checks++;if(!Objects.equals(actual,expected))throw new AssertionError(message+": "+actual+" != "+expected);}
  static void need(boolean pass,String message){eq(pass,true,message);}
  static void text(Path root,String name,String value)throws Exception {Path p=root.resolve(name);Files.createDirectories(p.getParent());Files.write(p,value.getBytes(StandardCharsets.UTF_8));}
  static String labels(String... pairs) {JSONArray rows=new JSONArray();for(int i=0;i<pairs.length;i+=2)rows.put(new JSONObject().put("Key",pairs[i]).put("Value",pairs[i+1]));return rows.toString();}
  static String layout(String... keys) {JSONArray children=new JSONArray();for(String key:keys)children.put(new JSONObject().put("type","PUSHBUTTON").put("content",key).put("flags",new JSONArray().put("WS_HOTKEY")));return new JSONObject().put("type","DIALOG").put("children",children).toString();}
  static void select(Path pack)throws Exception {GameLocales149.configure(null,pack.toFile(),"ru","en");PortText.select("ru");}
  static void menus(Path out)throws Exception {
    Path pack=out.resolve("menu-metadata");
    text(pack,"locales/enus/assets/rez/rc3.json",labels("gamemenu-3","fLoad Game","glulogin-1","rOK","tips_dlg-5","pShow Tips at Startup","custom-1","Research","custom-2","Previous","custom-3","far away","custom-4","puzzle","custom-5","rally","custom-6","ferry"));
    text(pack,"locales/ruru/assets/rez/rc3.json",labels("gamemenu-3","fЗагрузить игру","glulogin-1","rOK","tips_dlg-5","pПоказывать советы при запуске","custom-1","Research","custom-2","Previous","custom-3","far away","custom-4","puzzle","custom-5","rally","custom-6","ferry"));
    select(pack);
    eq(PortText.known("Load Game"),"Загрузить игру","Unhighlighted load dispatch stripped using English reference");
    eq(PortText.known("OK"),"OK","Return dispatch stripped");
    eq(PortText.known("Show Tips at Startup"),"Показывать советы при запуске","Checkbox dispatch stripped");
    for(String word:new String[]{"Research","Previous","far away","puzzle","rally","ferry"})eq(GameLocales149.installedText(word),word,"Real Latin initial retained");
    // No English RC3: shared metadata is authoritative for localized controls.
    pack=out.resolve("menu-layout-only");
    text(pack,"rez/gamemenu.ui.json",layout("gamemenu-3"));
    text(pack,"locales/ruru/assets/rez/glulogin.ui.json",layout("glulogin-1"));
    text(pack,"locales/ruru/assets/rez/tips_dlg.ui.json",layout("tips_dlg-5"));
    text(pack,"locales/ruru/assets/rez/rc3.json",labels("gamemenu-3","fЗагрузить игру","glulogin-1","rOK","tips_dlg-5","pПоказывать советы при запуске","cancel-1","Отмена","gamemenu-2","Сохранить игру"));
    select(pack);
    eq(PortText.known("Load Game"),"Загрузить игру","Shared WS_HOTKEY metadata");
    eq(PortText.known("OK"),"OK","Locale WS_HOTKEY metadata");
    eq(PortText.known("Show Tips at Startup"),"Показывать советы при запуске","Locale checkbox metadata");
    eq(PortText.known("Cancel"),"Отмена","Plain Cyrillic label retained");
    eq(PortText.known("Save Game"),"Сохранить игру","Plain localized first letter retained");
    // Color codes can begin the display text after dispatch; embedded accents
    // and newlines survive. No global removal of f/r/p anywhere in the label.
    pack=out.resolve("menu-colors");
    text(pack,"locales/enus/assets/rez/rc3.json",labels("gamemenu-3","f\\u0004L\\u0001oad Game","tips_dlg-5","pShow Tips at Startup"));
    text(pack,"locales/ruru/assets/rez/rc3.json",labels("gamemenu-3","f\\u0004З\\u0001агрузить игру","tips_dlg-5","pСтрока 1\\nСтрока 2"));select(pack);
    eq(PortText.known("Load Game"),"Загрузить игру","Literal RC3 escapes decoded before dispatch cleanup");
    eq(PortText.known("Show Tips at Startup"),"Строка 1\nСтрока 2","Caption newline retained");
    pack=out.resolve("menu-marker-only");
    text(pack,"locales/ruru/assets/rez/rc3.json",labels("gamemenu-3","f\u0004З\u0001агрузить игру"));select(pack);
    eq(PortText.known("Load Game"),"Загрузить игру","Explicit dispatch/color marker survives missing optional metadata");
    GameLocales149.clear();
  }
  static void owned(Path out,Path generation)throws Exception {
    Path pack=out.resolve("owned-layouts");
    String english="locales/enus/assets/rez/rc3.json";
    text(pack,english,new String(Files.readAllBytes(generation.resolve(english)),StandardCharsets.UTF_8));
    for(String name:new String[]{"gamemenu","glulogin","tips_dlg"}) {
      String path="locales/ruru/assets/rez/"+name+".ui.json";
      text(pack,path,new String(Files.readAllBytes(generation.resolve(path)),StandardCharsets.UTF_8));
    }
    text(pack,"locales/ruru/assets/rez/rc3.json",labels("gamemenu-3","fЗагрузить игру","glulogin-1","rOK","tips_dlg-5","pПоказывать советы при запуске"));select(pack);
    String load=PortText.known("Load Game"),ok=PortText.known("OK"),tips=PortText.known("Show Tips at Startup");
    eq(load,"Загрузить игру","Actual owned Russian layout dispatch metadata");eq(ok,"OK","Actual return control metadata");eq(tips,"Показывать советы при запуске","Actual checkbox metadata");
    ImageIO.write(CjkEngine116Test.draw(CjkEngine116Test.font(24),load+"\n"+ok+"\n"+tips,670).image,"png",out.resolve("russian-menu-labels.png").toFile());
    GameLocales149.configure(null,generation.toFile(),"en","en");PortText.select("en");
    eq(PortText.known("Load Game"),"Load Game","Actual English retail RC3 remains correct");
    eq(PortText.known("Show Tips at Startup"),"Show Tips at Startup","Actual English checkbox remains correct");
    GameLocales149.clear();
  }
  static void campaignSources(Path out)throws Exception {
    Path game=out.resolve("source-game"),pack=out.resolve("source-pack");
    NativeBridge.archiveTable=CjkEngine116Test.table(GameLanguage.WESTERN,"Terran Marine Terran Ghost Protoss Zealot Zerg Drone");
    text(game,"mpq/StarDat.mpq",String.join("",Collections.nCopies(40,"x")));
    text(pack,"locales/enus/assets/rez/est_synthetic_hd.txt","</BACKGROUND glue/a.dds>\nWelcome\n</PAGE>\n");
    text(pack,"locales/ruru/assets/rez/est_synthetic_hd.txt","</BACKGROUND glue/a.dds>\nДобро пожаловать\n</PAGE>\n");
    text(pack,"locales/ruru/assets/rez/rc3.json",labels("cancel-1","Отмена"));
    String filename=CampaignData.filename("terran01"),relative="locales/ruru/game/"+filename;
    Path original=game.resolve(filename),translated=pack.resolve(relative);Files.createDirectories(translated.getParent());
    byte[] english=CjkEngine116Test.scenario(GameLanguage.WESTERN,false,"Welcome, commander.","Build three supply depots.");
    byte[] russian=CjkEngine116Test.scenario(GameLanguage.RUSSIAN,false,"Добро пожаловать, командир.","Уничтожьте все здания противника.");
    Files.write(original,english);Files.write(translated,russian);
    text(pack,relative+".base-sha256",GameLocales149.hash(original.toFile()));
    text(pack,relative+".text-language149","base");
    GameLocales149.configure(game.toFile(),pack.toFile(),"en","ru");
    eq(GameLocales149.mediaCode(),"ru","Installed Russian campaign text selected separately from English UI");
    File source=GameLocales149.campaignSource(game.toFile(),filename);
    eq(source,translated.toFile(),"Validated localized source selected");
    eq(GameLocales149.campaignCode(),"en","Legacy/missing locale marker retains actual base fallback");
    NativeCampaign localized=new NativeCampaign(Files.readAllBytes(source.toPath()),0,false);
    eq(localized.text(1),"Добро пожаловать, командир.","Selected CP1251 source decoded despite English base fallback");
    text(pack,relative+".text-language149","ruRU");
    GameLocales149.campaignSource(game.toFile(),filename);
    eq(GameLocales149.campaignCode(),"ru","Validated source-language marker normalized");
    eq(GameLocales149.campaignBaseCode192(),"en","Story archive base remains independent of selected mission marker");
    eq(GameLanguage.campaignCharset149(),GameLanguage.RUSSIAN,"Selected campaign source marker reaches charset consumer");
    GameLocales149.configure(game.toFile(),pack.toFile(),"ru","en");
    eq(GameLocales149.mediaCode(),"en","English media choice remains available");
    text(pack,"locales/ruru/assets/rez/est_ru_only_hd.txt","</BACKGROUND glue/a.dds>\nРусский текст\n</PAGE>\n");
    eq(GameLocales149.storyFiles151("rez/est_ru_only.txt",false).size(),1,"Russian text selects Russian story while speech stays English");
    String originalStory="</BACKGROUND glue/a.dds>\nOriginal English story\n</PAGE>\n";
    eq(GameLocales149.classicStory151("rez/est_ru_only.txt",originalStory),originalStory,"Original English story retained before unrelated Russian");
    source=GameLocales149.campaignSource(game.toFile(),filename);
    eq(source,original.toFile(),"English campaign selection independent of Russian UI");
    eq(new NativeCampaign(Files.readAllBytes(source.toPath()),0,false).text(1),"Welcome, commander.","English source remains English");
    GameLocales149.clear();NativeBridge.archiveTable=null;
  }
  static void codecs(Path out)throws Exception {
    for(String alias:new String[]{"ru","ruRU","ru_RU","ru-RU"})eq(GameLanguage.charsetFor116(alias),GameLanguage.RUSSIAN,"Russian charset alias "+alias);
    for(String alias:new String[]{"koKR","ko-KR"})eq(GameLanguage.charsetFor116(alias),GameLanguage.KOREAN,"Korean charset alias");
    eq(GameLanguage.charsetFor116("jaJP"),GameLanguage.JAPANESE,"Japanese charset alias");
    eq(GameLanguage.charsetFor116("zhCN"),GameLanguage.CHINESE,"Simplified charset alias");
    eq(GameLanguage.charsetFor116("zhTW"),GameLanguage.TRADITIONAL_CHINESE,"Traditional charset alias");
    eq(GameLanguage.charsetFor116("plPL"),GameLanguage.POLISH149,"Polish charset alias");
    GameLanguage.selectDataLanguage("en");GameLanguage.selectMapText("auto");
    String[] strings={"Добро пожаловать на Мар-Сару, магистрат. Мы снова рады видеть вас.","Постройте 3 здания. Соберите 100 минералов.","\u0003Уничтожьте все здания противника.\u0002", "Морпех Призрак Трутень Зонд Гидралиск"};
    byte[] scenario=CjkEngine116Test.scenario(GameLanguage.RUSSIAN,false,strings),before=scenario.clone();
    ByteArrayOutputStream mixed=new ByteArrayOutputStream();mixed.write(new byte[8]);
    int[] offsets=new int[3];String[] mixedValues={strings[0],"Русский UTF-8 日本語",strings[1]};
    for(int i=0;i<3;i++){offsets[i]=mixed.size();mixed.write(mixedValues[i].getBytes(i==1?StandardCharsets.UTF_8:GameLanguage.RUSSIAN));mixed.write(0);}
    byte[] mixedTable=mixed.toByteArray();CjkEngine116Test.put16(mixedTable,0,3);for(int i=0;i<3;i++)CjkEngine116Test.put16(mixedTable,2+i*2,offsets[i]);
    NativeCampaign mixedCampaign=new NativeCampaign(CjkEngine116Test.section("STR ",mixedTable),0,false);
    for(int i=0;i<3;i++)eq(mixedCampaign.text(i+1),mixedValues[i],"Mixed UTF8 and CP1251 CHK strings decoded independently");
    NativeCampaign campaign=new NativeCampaign(scenario,0,false);
    eq(campaign.textCharset,GameLanguage.RUSSIAN,"CP1251 campaign independent of English base/audio fallback");
    for(int i=0;i<strings.length;i++)eq(campaign.text(i+1),strings[i],"Campaign title, briefing, objective and tooltip text "+i);
    NativeMapInfo map=NativeMapInfo.parse(scenario,GameLanguage.WESTERN);
    eq(map.title,strings[0],"Map metadata shares scenario encoding");
    eq(map.description,strings[1],"Map description shares scenario encoding");
    need(Arrays.equals(before,scenario),"Decoding never changes CHK bytes");
    NativeBridge.wire.put(5,"9\t1\t0\t1000\t0\n12\t2\t0\t0\t0".getBytes(StandardCharsets.US_ASCII));
    campaign.poll();
    eq(campaign.message,strings[0],"Native DisplayText event uses scenario decoding for tutorial guidance");
    eq(campaign.objectives,strings[1],"Native SetMissionObjectives event uses scenario decoding");
    NativeBridge.wire.clear();NativeBridge.eud=1;
    NativeBridge.wire.put(16,CjkEngine116Test.wire(strings[2].getBytes(GameLanguage.RUSSIAN)).getBytes(StandardCharsets.US_ASCII));
    campaign.poll();need(campaign.message.startsWith(strings[2]),"Live native EUD message bytes use captured scenario encoding");
    NativeBridge.wire.clear();NativeBridge.eud=0;
    for(Charset installed:new Charset[]{GameLanguage.RUSSIAN,StandardCharsets.UTF_8}) {
      GameLanguage.selectDataTable149(CjkEngine116Test.table(installed,"Морпех Призрак Трутень Зонд Гидралиск"));
      eq(GameLanguage.dataCode(),"ru","Selected native stock table determines wire charset");
      String wire="m\tМорпех\t1\t0\t50\t0\t0\t0\tБоевой юнит";
      NativeBridge.wire.put(0,wire.getBytes(installed));String decoded=NativeBridge.text(0);
      eq(decoded,wire,"NativeBridge rawText consumer preserves stock tooltip encoding "+installed);
      String hint=CommandHint.describe(decoded.split("\t",-1),"","");
      need(hint.startsWith("Морпех\n50 minerals\nБоевой юнит"),"Stock tooltip consumer remains readable "+installed);
    }
    NativeBridge.wire.clear();GameLanguage.selectDataLanguage("en");
    NativeArt.Dialog dialog=new NativeArt.Dialog(CjkEngine116Test.dialog(GameLanguage.RUSSIAN,strings));
    for(int i=0;i<strings.length;i++)eq(dialog.widgets.get(i).text,strings[i],"Localized BIN text independent of core encoding");
    String[] table=NativeArt.tbl(CjkEngine116Test.table(GameLanguage.RUSSIAN,strings));
    for(int i=0;i<strings.length;i++)eq(table[i],strings[i],"Localized TBL text independent of core encoding");
    need(NativeCampaign.runtimeMessage96(CjkEngine116Test.wire(strings[2].getBytes(GameLanguage.RUSSIAN)),campaign.textCharset).startsWith(strings[2]),"Runtime text preserves CP1251 and color controls");
    eq(NativeScenarioText.decode("Русский UTF-8 日本語".getBytes(StandardCharsets.UTF_8),0,"Русский UTF-8 日本語".getBytes(StandardCharsets.UTF_8).length,GameLanguage.RUSSIAN),"Русский UTF-8 日本語","Valid UTF8 wins over legacy fallback per string");
    for(String s:new String[]{"Élite unité été français", "Übergröße Räuber", "Fantasma zángano hidralisco", "Później będzie lepiej", "résumé naïve façade"}) {
      Charset cs=s.startsWith("Później")?GameLanguage.POLISH149:GameLanguage.WESTERN;
      eq(GameLanguage.detectTextCharset116(Arrays.asList(s.getBytes(cs)),cs),cs,"Accented Western/Polish text is not Russian");
    }
    eq(GameLanguage.detectTextCharset116(Arrays.asList("Я".getBytes(GameLanguage.RUSSIAN)),GameLanguage.WESTERN),GameLanguage.WESTERN,"Ambiguous short legacy bytes retain explicit fallback");
    GameLanguage.selectMapText("western");
    eq(new NativeCampaign(scenario,0,true).textCharset,GameLanguage.WESTERN,"Explicit map encoding overrides auto detection");
    byte[] eud=CjkEngine116Test.scenario(GameLanguage.RUSSIAN,true,strings);
    eq(new NativeCampaign(eud,0,true).textCharset,GameLanguage.WESTERN,"Explicit map encoding overrides EUD default");
    eq(new NativeCampaign(scenario,0,false).textCharset,GameLanguage.RUSSIAN,"Custom map preference never leaks into campaign");
    GameLanguage.selectMapText("auto");
    ImageIO.write(CjkEngine116Test.draw(CjkEngine116Test.font(24),strings[0]+"\n"+strings[1]+"\n"+strings[2],670).image,"png",out.resolve("russian-production-text.png").toFile());
  }
  public static void main(String[] args)throws Exception {
    Path out=Paths.get(args[0]);Files.createDirectories(out);PortText.load(new FileInputStream(args[1]));
    menus(out);owned(out,Paths.get(args[2]));campaignSources(out);codecs(out);
    PortText.select("ru");eq(PortText.text("Selection assigned to group 7"),"Выбранные юниты назначены в группу 7","Dynamic replacement feedback translated");
    need(!PortText.text("Touch buttons in side margins").startsWith("Touch"),"Side margin setting translated");
    System.out.println("RESULT {\"testedBuild\":192,\"passed\":true,\"checks\":"+checks+"}");
  }
}
