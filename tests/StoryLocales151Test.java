package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.*;
import java.nio.file.*;
import java.util.*;

/** Synthetic script fixtures; exercises production parsing and installed-locale routing. */
public final class StoryLocales151Test {
  static int checks;
  static void need(boolean test,String message){checks++;if(!test)throw new AssertionError(message);}
  static void eq(Object a,Object b,String label){need(Objects.equals(a,b),label+": "+a+" != "+b);}
  static File put(File root,String relative,String value,Charset encoding)throws Exception {
    File f=new File(root,relative);Files.createDirectories(f.toPath().getParent());Files.write(f.toPath(),value.getBytes(encoding));return f;
  }
  static File text(File root,String relative,String value)throws Exception{return put(root,relative,value,StandardCharsets.UTF_8);}
  static String path(String code,String asset){return "locales/"+GameLocales149.tag(code)+"/assets/"+asset;}
  static String plain(String value){return "</BACKGROUND glue/palta/terrana.pcx>\n</FONTCOLOR glue/palta/tfont.pcx>\n</SCREENLOWERLEFT>\n</DISPLAYTIME 4000>\n"+value+"\n</PAGE>\n";}
  static String hd(String value){return "\ufeff</VIDEO interstitials/open.webm>\n</DISPLAYTIME 0>\n"+value+"\n</PAGE>\n</VIDEOAUTOPROCEED interstitials/transition.webm>\n</PAGE>\n";}
  public static void main(String[] args)throws Exception {
    File out=new File(args[0]),game=new File(out,"game");game.mkdirs();
    PortText.load(new FileInputStream(args[1]));
    StockText143.load(new FileInputStream(args[2]));
    String original=plain("English opening");
    String[] codes={"ru","de","es","es-MX","fr","it","pl","pt-BR","zh","zh-TW","ko","ja"};
    String[] caption={"Русское вступление","Deutsche Einleitung","Introducción española","Introducción latina","Introduction française","Introduzione italiana","Polskie wprowadzenie","Introdução portuguesa","中文开场","中文開場","한국어 도입부","日本語の序章"};
    for(int i=0;i<codes.length;i++) {
      String code=codes[i];File pack=new File(out,code);pack.mkdirs();
      text(pack,path("en","rez/estt01.txt"),original);
      text(pack,path("en","rez/estt01_hd.txt"),hd("English HD opening"));
      text(pack,path(code,"rez/stat_txt.json"),"[{\"Key\":\"FIRST_UNIT_STRING\",\"Value\":\"Localized unit\"}]");
      File selected=text(pack,path(code,"rez/estt01.txt"),plain(caption[i]));
      GameLocales149.configure(game,pack,code,code);
      eq(GameLocales149.mediaCode(),code,"Selected locale "+code);
      eq(GameLocales149.storyFiles151("rez/estt01.txt",true).get(0),selected,"Selected Classic script beats English HD "+code);
      need(GameLocales149.classicStory151("rez/estt01.txt",original).contains(caption[i]),"Classic translated text "+code);
      Files.delete(selected.toPath());
      File modern=text(pack,path(code,"rez/estt01_hd.txt"),hd(caption[i])+"</VIDEO interstitials/extra.webm>\nExtra caption\n</PAGE>\n");
      GameLocales149.inspectFresh150(game,pack);GameLocales149.configure(game,pack,code,code);
      eq(GameLocales149.storyFiles151("rez/estt01.txt",false).get(0),modern,"Selected HD script beats English Classic "+code);
      String staticScript=GameLocales149.classicStory151("rez/estt01.txt",original);
      List<StoryScript151.Page> pages=StoryScript151.parse(staticScript);
      eq(pages.size(),2,"All captions survive transition removal "+code);
      eq(pages.get(0).text,caption[i],"Unicode caption survives "+code);
      eq(pages.get(1).text,"Extra caption","Extra HD caption survives "+code);
      need(pages.get(0).video.isEmpty()&&pages.get(0).background.endsWith("terrana.pcx")&&pages.get(0).lower,"Classic artwork and placement retained "+code);
      text(pack,path(code,"rez/estt01_hd.txt"),"</VIDEO ../escape>\nBad\n</PAGE>");
      eq(GameLocales149.classicStory151("rez/estt01.txt",original),original,"Malformed locale falls back "+code);
    }
    File legacy=new File(out,"legacy");legacy.mkdirs();
    text(legacy,path("ru","rez/stat_txt.json"),"[{\"Key\":\"FIRST_UNIT_STRING\",\"Value\":\"Морпех\"}]");
    put(legacy,path("ru","rez/estt01.txt"),plain("Старая кодировка"),Charset.forName("windows-1251"));
    text(legacy,path("en","rez/estt01.txt"),original);
    GameLocales149.configure(game,legacy,"ru","ru");
    need(GameLocales149.classicStory151("rez/estt01.txt",original).contains("Старая кодировка"),"Legacy encoding follows script locale");
    text(legacy,path("ru","rez/rc3.json"),"[{\"Key\":\"cancel-1\",\"Value\":\"\"}]");
    text(legacy,path("en","rez/rc3.json"),"[{\"Key\":\"cancel-1\",\"Value\":\"Cancel\"}]");
    GameLocales149.configure(game,legacy,"ru","ru");PortText.select("ru");
    need(GameLocales149.installedText("Cancel")==null,"Empty installed label does not hide fallback");
    String cancel=PortText.text("Cancel");need(!cancel.isEmpty()&&!cancel.equals("Cancel"),"Partial installed UI retains bundled Russian caption");
    text(legacy,path("en","rez/stat_txt.json"),"[{\"Key\":\"FIRST_UNIT_STRING\",\"Value\":\"Marine\"},{\"Key\":\"FIRST_UNIT_STRING-1\",\"Value\":\"English ghost sentinel\"}]");
    GameLocales149.configure(game,legacy,"ru","ru");
    need(!StockText143.unit(1,"bad").contains("ghost sentinel")&&!StockText143.unit(1,"bad").contains("Ghost"),"Partial installed unit names retain bundled Russian names");
    File sd=new File(out,"sd-json");sd.mkdirs();
    text(sd,path("ru","sd/rez/stat_txt.json"),"[{\"Key\":\"FIRST_UNIT_STRING\",\"Value\":\"Морпех из SD\"}]");
    GameLocales149.configure(game,sd,"ru","ru");eq(StockText143.unit(0,"bad"),"Морпех из SD","SD-prefixed JSON names are used");
    boolean rejected=false;try{StoryScript151.parse("</BACKGROUND ../bad>\nBad\n</PAGE>");}catch(IllegalArgumentException e){rejected=true;}need(rejected,"Unsafe script path rejected");
    eq(StoryScript151.parse("\ufeff  </BACKGROUND glue/palta/terrana.pcx>\n  </FONTCOLOR glue/palta/tfont.pcx>\nТекст\n  </PAGE>").get(0).text,"Текст","BOM and padded commands");
    GameLocales149.clear();eq(GameLocales149.classicStory151("rez/estt01.txt",original),original,"No language pack retains original");
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"syntheticLocales\":12,\"phoneTested\":false}");
  }
}
