package org.openbw.androidtest;

import java.nio.charset.*;
import java.nio.file.*;
import java.util.*;
import android.graphics.*;

/** Explicit custom-map encoding; default archive interpretation stays separate. */
final class TextCharset106Test {
  static int checks;
  static void need(boolean value,String why){++checks;if(!value)throw new AssertionError(why);}
  static String rawWire(byte[] line){StringBuilder out=new StringBuilder("EUD96");for(int i=0;i<13;++i){out.append('\n');if(i==8)for(byte b:line)out.append(String.format(Locale.ROOT,"%02x",b&255));}return out.toString();}
  static void run(TextUi106Harness h,byte[] original,Path out)throws Exception{
    GameLanguage.russianData=false;GameLanguage.selectMapText("ko");
    NativeCampaign custom=new NativeCampaign(original,0,true),archive=new NativeCampaign(original,0);
    String authored=custom.text(129);need(authored.contains("이 디펜스는 EUD를 적용합니다."),"Original CP949 string129 was not decoded as authored Hangul");
    need(!archive.text(129).equals(authored)&&archive.textCharset.equals(GameLanguage.WESTERN),"Custom encoding leaked into archive campaigns");
    NativeMapInfo.Scan scan=NativeMapInfo.scan(original);NativeMapInfo.Section table=scan.strings;int at=table.offset+NativeMapInfo.u16(original,table.offset+129*2),end=at;
    while(end<table.offset+table.length&&original[end]!=0)++end;
    // Copy the first nonempty authored line byte-for-byte, preserving controls.
    while(at<end&&(original[at]==13||original[at]==10))++at;int stop=at;while(stop<end&&original[stop]!=13&&original[stop]!=10)++stop;
    byte[] line=Arrays.copyOfRange(original,at,stop);String expected=NativeScenarioText.decode(line,0,line.length,GameLanguage.KOREAN);
    need(expected.contains("이 디펜스는"),"Wrong original Korean line selected");
    // A running map keeps one decoding policy for immutable strings and live
    // rows even if the preference used by the next map changes.
    GameLanguage.selectMapText("western");custom.enterMission();NativeBridge.runtime=true;NativeBridge.wire=rawWire(line);NativeBridge.events="";custom.poll();
    need(custom.message.contains(expected)&&custom.textCharset.equals(GameLanguage.KOREAN),"Live wire ignored the map's captured charset");
    h.campaign=custom;h.logicalWidth=640;h.descriptionPercent=100;
    java.awt.Font system=new java.awt.Font("SansSerif",java.awt.Font.PLAIN,10);
    for(char c:expected.toCharArray())if(c>=0xac00&&c<=0xd7a3)need(system.canDisplay(c),"Host font cannot display original Hangul; a nonempty replacement glyph is not evidence");
    Bitmap image=h.runtime();need(TextUi106Harness.painted(image)>100,"Actual authored Hangul has no visible glyph pixels");TextUi106Harness.save(image,out.resolve("original-korean-string129.png"));
    String utf8="\u0003UTF-8 한글 remains UTF-8";byte[] fixture=ScenarioText106Test.scenario(206,ScenarioText106Test.section("STRx",ScenarioText106Test.table(true,utf8)));
    GameLanguage.selectMapText("ko");NativeCampaign mixed=new NativeCampaign(fixture,0,true);need(mixed.text(1).equals(utf8),"Explicit CP949 replaced valid UTF-8 text");
    need(NativeCampaign.runtimeMessage96(rawWire(utf8.getBytes(StandardCharsets.UTF_8)),GameLanguage.KOREAN).contains(utf8),"Explicit CP949 replaced valid UTF-8 live rows");
    String label="한국어";StringBuilder playerWire=new StringBuilder("PLAYERS105\n1");for(byte b:label.getBytes(GameLanguage.KOREAN))playerWire.append(String.format(Locale.ROOT,"%02x",b&255));for(int i=1;i<12;++i)playerWire.append("\n0");
    need(EudPlayerNames105.parse(playerWire.toString(),GameLanguage.KOREAN)[0].equals(label),"Authored CP949 player label ignored map charset");
    need(!label.equals(EudPlayerNames105.parse(playerWire.toString())[0]),"Default player label decoding unexpectedly changed");
    NativeBridge.namesWire=playerWire.toString();h.campaign=new NativeCampaign(original,0,true);need(h.namesForTest()[0].equals(label),"Production authored-name view ignored custom charset");
    GameLanguage.selectMapText("western");h.campaign=new NativeCampaign(original,0,true);need(!label.equals(h.namesForTest()[0]),"Same-wire authored-name cache retained previous map charset");
    GameLanguage.russianData=true;GameLanguage.selectMapText("auto");need(GameLanguage.mapCharset().equals(GameLanguage.RUSSIAN),"Default stopped following archive charset");
    GameLanguage.selectMapText("western");need(GameLanguage.mapCharset().equals(GameLanguage.WESTERN)&&GameLanguage.charset().equals(GameLanguage.RUSSIAN),"Map-only Western override changed archive encoding");
    GameLanguage.selectMapText("ko");need(GameLanguage.mapCharset().equals(GameLanguage.KOREAN),"Explicit Korean selection failed");
    GameLanguage.selectMapText("invalid");need(GameLanguage.mapTextCode().equals("auto"),"Invalid setting did not return to default");
    GameLanguage.russianData=false;GameLanguage.selectMapText("auto");NativeBridge.runtime=false;
    System.out.println("PASS "+checks+" explicit charset checks; actual CP949 Hangul glyphs, UTF-8 priority, per-map live rows and archive isolation");
  }
}
