package org.openbw.androidtest;

import java.io.*;
import java.nio.*;
import java.nio.charset.*;
import java.nio.file.*;
import java.util.*;
import org.json.*;

/** Uses distinctive content per locale so an incorrect fallback fails even if the label looks right. */
public final class LanguageMatrix1913Test {
  static int checks;
  static void eq(Object actual,Object expected){checks++;if(!Objects.equals(actual,expected))throw new AssertionError(actual+" != "+expected);}
  static void write(Path p,byte[] bytes)throws IOException {Files.createDirectories(p.getParent());Files.write(p,bytes);}
  static void text(Path p,String s)throws IOException {write(p,s.getBytes(StandardCharsets.UTF_8));}
  static byte[] wave(int value){
    ByteBuffer b=ByteBuffer.allocate(68).order(ByteOrder.LITTLE_ENDIAN);
    b.put(new byte[]{'R','I','F','F'}).putInt(60).put(new byte[]{'W','A','V','E','f','m','t',' '});
    b.putInt(16).putShort((short)7).putShort((short)1).putInt(8000).putInt(8000).putShort((short)1).putShort((short)8);
    b.put(new byte[]{'d','a','t','a'}).putInt(24);while(b.hasRemaining())b.put((byte)value);
    return b.array();
  }
  static byte[] table(String names,Charset cs) {
    byte[] label=names.getBytes(cs);int off=458;
    ByteBuffer b=ByteBuffer.allocate(off+label.length+1).order(ByteOrder.LITTLE_ENDIAN);
    b.putShort((short)228);for(int i=0;i<228;i++)b.putShort((short)off);
    b.put(label);return b.array();
  }
  public static void main(String[] args)throws Exception {
    Path pack=Paths.get(args[0],"pack"),game=Paths.get(args[0],"game");
    String sound="sound/terran/marine/tmawht00.wav";
    String[] codes=GameLocales149.allCodes150();
    String[] formats={"","sd/","hd2/"};
    for(int i=0;i<codes.length;i++){
      String code=codes[i],tag=GameLocales149.tag(code);
      Path assets=pack.resolve("locales/"+tag+"/assets"),variant=assets.resolve(formats[i%3]);
      text(variant.resolve("rez/stat_txt.json"),"[{\"Key\":\"FIRST_UNIT_STRING\",\"Value\":\"Unit "+code+"\"}]");
      text(variant.resolve("rez/rc3.json"),"[{\"Key\":\"cancel-1\",\"Value\":\"Menu "+code+"\"}]");
      if(i%3!=0){text(assets.resolve("rez/stat_txt.json"),"invalid");text(assets.resolve("rez/rc3.json"),"invalid");}
      write(variant.resolve(sound),wave(i+1));
      text(variant.resolve("rez/estt05bx.txt"),"</BACKGROUND glue/palta/terrana.pcx>\n</FONTCOLOR glue/palta/tfont.pcx>\n</SCREENLOWERLEFT>\n\"Mission "+code+"\"\n\nLocation "+code+"\n</PAGE>");
      text(variant.resolve("smk/xterran.srt"),"1\n00:00:00,000 --> 00:00:01,000\n"+code+"\n");
    }
    Files.createDirectories(game);
    GameLocales149.Selection installed=GameLocales149.inspectFresh150(game.toFile(),pack.toFile());
    text(pack.resolve("locale-info149.json"),"{\"schema\":149,\"preferredText\":\"zh-Hant-HK\",\"preferredAudio\":\"es-419\"}");
    eq(GameLocales149.code("zh_Hans_TW"),"zh");eq(GameLocales149.code("zh-Hant-CN"),"zh-TW");
    eq(GameLocales149.code("zh-MO"),"zh-TW");eq(GameLocales149.code("es-AR"),"es-MX");
    eq(GameLocales149.code("fr-CA"),"fr");eq(GameLocales149.code("en-AU"),"en");
    eq(GameLocales149.code("cs-CZ"),"");
    for(String code:codes){
      eq(GameLocales149.code(GameLocales149.tag(code)),code);
      GameLocales149.Capability cap=installed.capabilities150(code);
      eq(cap.menuText,true);eq(cap.hasGameText(),true);eq(cap.unitVoiceFiles,1);
    }
    GameLocales149.Capability partial=new GameLocales149.Capability(false,true,true,false,2,2,3,0,0,2,2,1);
    eq(Arrays.asList(partial.missing150(false)),Collections.singletonList("Campaign voices"));
    int pairs=0;
    for(String preferredText:codes)for(int i=0;i<codes.length;i++){
      String voice=codes[i];
      GameLocales149.configure(game.toFile(),pack.toFile(),preferredText,voice);
      PortText.select(GameLocales149.textCode());
      eq(GameLocales149.textCode(),preferredText);eq(GameLocales149.mediaCode(),voice);
      eq(PortText.known("Cancel"),"Menu "+preferredText);eq(StockText143.unit(0,""),"Unit "+preferredText);
      eq((int)Files.readAllBytes(GameLocales149.mediaFile(sound).toPath())[44],i+1);
      eq(GameLocales149.campaignTitleFiles("rez/estt05bx.txt").get(0).toPath(),
          GameLocales149.storyFiles151("rez/estt05bx.txt",true).get(0).toPath());
      eq(GameLocales149.classicStory151("rez/estt05bx.txt",null).contains("Location "+preferredText+"\n"),true);
      eq(GameLocales149.mediaFile("smk/xterran.srt").toPath().toString().contains("/"+GameLocales149.tag(preferredText)+"/"),true);
      pairs++;
    }
    GameLocales149.clear();
    installed=GameLocales149.configure(game.toFile(),pack.toFile(),"auto","auto");
    eq(GameLocales149.textCode(),"zh-TW");eq(GameLocales149.mediaCode(),"es-MX");
    eq(Arrays.asList(installed.mediaLocales("es-MX")),Arrays.asList("esmx","eses","enus"));
    eq(Arrays.asList(installed.mediaLocales("ja")),Arrays.asList("jajp","enus"));
    Path partialPack=pack.resolveSibling("sparse-speech");
    write(partialPack.resolve("locales/ruru/assets/hd2/sound/terran/scv/tscwht00.ogg"),wave(87));
    GameLocales149.Selection sparse=GameLocales149.inspectFresh150(game.toFile(),partialPack.toFile());
    eq(sparse.capabilities150("ru").unitVoiceFiles,1);
    eq(sparse.resolveMedia("ru"),"ru");
    eq(Arrays.asList(sparse.missing150("ru",false)),Collections.singletonList("Unit voices"));
    for(String[] row:new String[][]{
      {"en","Terran Marine Firebat Ghost"},{"fr","Fantôme Vautour Croiseur"},
      {"de","Feuerfresser Kreuzer Drohne"},{"es","Fantasma Buitre Crucero"},
      {"pt-BR","Fuzileiro Cruzador de Batalha Canhão de Fótons"},
      {"it","Avvoltoio Carro d’assedio Incrociatore"},{"pl","Czołg Krążownik Sęp"},
      {"ru","Морпех Призрак Зерг"},{"ko","게임 플레이어 선택 공격"},
      {"ja","ゲーム ユニット 選択 テラン"},{"zh","星际争霸游戏玩家单位攻击"},
      {"zh-TW","星際爭霸遊戲玩家單位攻擊"}}) {
      for(Charset cs:new Charset[]{StandardCharsets.UTF_8,GameLanguage.charsetFor116(row[0])})
        eq(GameLanguage.detect(table(row[1],cs)),row[0]);
    }
    eq(GameLanguage.charsetFor116("es-MX"),GameLanguage.charsetFor116("es"));
    System.out.println(new JSONObject().put("checks",checks).put("localePairs",pairs)
        .put("passed",true).put("physicalAndroidTested",false).put("fixtureContent","synthetic localized text and G.711 audio"));
  }
}
