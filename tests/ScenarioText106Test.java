package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.*;
import java.nio.file.*;
import java.security.*;
import java.util.*;

/** Original bounded CHK fixtures; no private map or game asset bytes are embedded. */
final class ScenarioText106Test {
  static int checks;
  static void need(boolean value,String why){++checks;if(!value)throw new AssertionError(why);}
  static byte[] word(int value){return new byte[]{(byte)value,(byte)(value>>>8)};}
  static void put(ByteArrayOutputStream out,byte[] bytes){out.write(bytes,0,bytes.length);}
  static byte[] dword(int value){return new byte[]{(byte)value,(byte)(value>>>8),(byte)(value>>>16),(byte)(value>>>24)};}
  static byte[] section(String tag,byte[] data)throws Exception{
    ByteArrayOutputStream out=new ByteArrayOutputStream();put(out,tag.getBytes("US-ASCII"));put(out,dword(data.length));put(out,data);return out.toByteArray();
  }
  static byte[] table(boolean wide,String... values)throws Exception{
    int stride=wide?4:2;ByteArrayOutputStream offsets=new ByteArrayOutputStream(),body=new ByteArrayOutputStream();
    put(offsets,wide?dword(values.length):word(values.length));
    for(String value:values){int at=stride*(values.length+1)+body.size();put(offsets,wide?dword(at):word(at));put(body,value.getBytes("UTF-8"));body.write(0);}
    put(offsets,body.toByteArray());return offsets.toByteArray();
  }
  static byte[] scenario(int version,byte[]... extra)throws Exception{
    ByteArrayOutputStream out=new ByteArrayOutputStream();put(out,section("VER ",word(version)));put(out,section("DIM ",new byte[]{64,0,64,0}));
    put(out,section("ERA ",word(0)));put(out,section("SPRP",new byte[]{1,0,2,0}));byte[] forces=new byte[20];forces[8]=3;put(out,section("FORC",forces));
    for(byte[] value:extra)put(out,value);return out.toByteArray();
  }
  static void expect(byte[] chk,String expected)throws Exception{
    NativeMapInfo.Scan scan=NativeMapInfo.scan(chk);NativeScenarioText text=new NativeScenarioText(chk,scan,StandardCharsets.UTF_8);
    need(text.text(1).equals(expected),"Selected string differs: "+text.text(1)+" expected "+expected);
    need(text.text(0).isEmpty()&&text.text(-1).isEmpty()&&text.text(Integer.MAX_VALUE).isEmpty(),"Invalid IDs admitted");
    NativeMapInfo info=NativeMapInfo.parse(chk,StandardCharsets.UTF_8);need(info.title.equals(expected),"Metadata/parser selection differs");
    if(!expected.isEmpty()){need(info.description.equals(expected+" description"),"Description uses another table");need(info.forceNames[0].equals(expected+" force"),"Force name uses another table");}
  }
  static byte[] named(boolean wide,String name)throws Exception{return section(wide?"STRx":"STR ",table(wide,name,name+" description",name+" force"));}
  static void synthetic()throws Exception{
    for(int version:new int[]{59,63,64,205,206}){
      for(boolean wide:new boolean[]{false,true}){
        String tag=wide?"STRx":"STR ";int stride=wide?4:2;
        for(int shortLength=0;shortLength<stride;++shortLength){
          byte[] tiny=section(tag,new byte[shortLength]);
          byte[] chk=scenario(version,tiny,named(wide,"first"),named(wide,"last"),tiny);
          expect(chk,"last");NativeMapInfo.Scan scan=NativeMapInfo.scan(chk);
          need(scan.last.get(tag).length==shortLength,"Raw section inventory was normalized");
          expect(scenario(version,named(wide,"first"),section(tag,new byte[stride]),tiny),"");
          // A complete header with an unavailable offset table is admitted and
          // bounded to zero entries, rather than falling back to older strings.
          expect(scenario(version,named(wide,"first"),section(tag,wide?dword(-1):word(65535)),tiny),"");
        }
      }
      boolean extended=version==64||version==206;
      expect(scenario(version,named(false,"legacy"),named(true,"wide")),extended?"wide":"legacy");
      expect(scenario(version,named(true,"wide"),named(false,"legacy")),extended?"wide":"legacy");
      expect(scenario(version,named(false,"legacy"),section("STRx",new byte[3])),"legacy");
      expect(scenario(version,section("STR ",new byte[1]),named(true,"wide")),extended?"wide":"");
      expect(scenario(version,named(true,"wide"),section("STR ",new byte[1])),extended?"wide":"");
      expect(scenario(version,named(false,"legacy"),section("STRx",new byte[4])),extended?"":"legacy");
    }
    // Admitted tables preserve partial-count behavior, controls, UTF-8 and
    // legacy decoding. Invalid offsets never reveal an earlier table.
    byte[] truncated=table(false,"new","new description","new force");truncated[0]=(byte)255;truncated[1]=(byte)255;
    expect(scenario(205,named(false,"old"),section("STR ",truncated)),"new");
    byte[] invalid={1,0,(byte)255,(byte)255};expect(scenario(205,named(false,"old"),section("STR ",invalid)),"");
    String color="\u0003Élite 第三隊\r\n\u0006Visible";byte[] chk=scenario(205,section("STR ",table(false,color)));
    NativeScenarioText classic=new NativeScenarioText(chk,NativeMapInfo.scan(chk),StandardCharsets.UTF_8);
    need(classic.text(1).equals(color),"Controls/UTF-8 changed");
    for(int high:new int[]{0,0x00010000,0x7fff0000,0x80000000,0xffff0000}){
      need(classic.text(high|1).equals(color),"Classic low-WORD lookup rejected padding");need(classic.text(high).isEmpty(),"Classic zero-WORD lookup became nonzero");
    }
    byte[] wideChk=scenario(206,section("STRx",table(true,color)));NativeScenarioText wide=new NativeScenarioText(wideChk,NativeMapInfo.scan(wideChk),StandardCharsets.UTF_8);
    for(int high:new int[]{0x00010000,0x7fff0000,0x80000000,0xffff0000})need(wide.text(high|1).isEmpty(),"STRx lookup was narrowed");
    NativeCampaign status=new NativeCampaign(chk,0);NativeBridge.status=Integer.toString(0xffff0001)+"\t0";status.poll();need(status.objectives.equals(color),"Signed native objective status was dropped before lookup");
    need(status.save().getString("objectives").equals(color),"Padded objective text was lost in saved UI state");NativeBridge.status="0\t0";
    byte[] cp={(byte)0xc9,'l','i','t','e'};need(NativeScenarioText.decode(cp,0,cp.length,Charset.forName("windows-1252")).equals("Élite"),"Legacy charset changed");
    System.out.println("PASS "+checks+" duplicate string-table parser checks");
  }
  static String sha(byte[] data)throws Exception{StringBuilder out=new StringBuilder();for(byte b:MessageDigest.getInstance("SHA-256").digest(data))out.append(String.format(Locale.ROOT,"%02x",b&255));return out.toString();}
  static void original(Path path)throws Exception{
    byte[] chk=Files.readAllBytes(path);need(sha(chk).equals("3fa0f8a93e47daef0199b788f4675f6166a3749d59e9cb7b31230fcc0a8c2bf5"),"Original CHK changed");
    NativeMapInfo.Scan scan=NativeMapInfo.scan(chk);need(scan.last.get("STR ").length==1,"Original duplicate table witness changed");
    NativeCampaign campaign=new NativeCampaign(chk,0);String text=campaign.text(111);
    need(sha(text.getBytes(StandardCharsets.UTF_8)).equals("5cb96ff17c88b916e824ac1b8f1a60858d1fc2dd3c3305f2d1886a5b2ab2337c"),"Actual briefing bytes changed");
    need(text.contains("Defend the 'Square Zone'")&&text.contains("DarkGalaxy"),"Actual authored briefing absent");
    campaign.replay();campaign.tick(0);need(campaign.message.equals(text)&&campaign.messageDuration==5000,"Actual briefing action failed presentation");
    campaign.tick(4999);need(campaign.message.equals(text),"Briefing disappeared early");campaign.tick(1);need(campaign.message.isEmpty(),"Briefing did not expire");
    NativeMapInfo info=NativeMapInfo.parse(chk,Charset.forName("windows-1252"));need(!info.title.isEmpty()&&!info.description.isEmpty(),"Original map metadata remains blank");
    System.out.println("PASS unchanged Single Dark Defense briefing, original controls, timing and metadata");
  }
}
