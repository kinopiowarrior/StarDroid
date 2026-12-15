package org.openbw.androidtest;
import java.io.*;import java.nio.charset.*;import java.util.*;
final class EudKorean113Test {
 static int checks;static void need(boolean b,String w){checks++;if(!b)throw new AssertionError(w);}
 static void put(ByteArrayOutputStream o,byte[] b){o.write(b,0,b.length);}static byte[] w(int n){return new byte[]{(byte)n,(byte)(n>>8)};}static byte[] d(int n){return new byte[]{(byte)n,(byte)(n>>8),(byte)(n>>16),(byte)(n>>24)};}
 static byte[] section(String tag,byte[] b)throws Exception{ByteArrayOutputStream o=new ByteArrayOutputStream();put(o,tag.getBytes("US-ASCII"));put(o,d(b.length));put(o,b);return o.toByteArray();}
 static byte[] map(String text,Charset encoding,int mode)throws Exception{
  ByteArrayOutputStream o=new ByteArrayOutputStream(),str=new ByteArrayOutputStream();put(o,section("VER ",w(205)));put(o,section("DIM ",new byte[]{64,0,64,0}));put(o,section("SPRP",new byte[]{1,0,1,0}));byte[] f=new byte[20];f[8]=1;put(o,section("FORC",f));put(str,w(1));put(str,w(4));put(str,text.getBytes(encoding));str.write(0);put(o,section("STR ",str.toByteArray()));
  byte[] t=new byte[2400];t[2372]=1;if(mode==1||mode==3){t[15]=15;System.arraycopy(d(100000),0,t,4,4);if(mode==3)t[17]=2;}else if(mode==2||mode==4){t[346]=45;System.arraycopy(d(100000),0,t,336,4);if(mode==4)t[2368]=8;}put(o,section("TRIG",t));byte[] b=new byte[2400];b[2372]=1;b[346]=3;System.arraycopy(d(1),0,b,324,4);System.arraycopy(d(1000),0,b,332,4);put(o,section("MBRF",b));return o.toByteArray();
 }
 static String wire(byte[] b){StringBuilder s=new StringBuilder("EUD96");for(int i=0;i<13;i++){s.append('\n');if(i==8)for(byte a:b)s.append(String.format(Locale.ROOT,"%02x",a&255));}return s.toString();}
 public static void main(String[] args)throws Exception{
  String hangul="\u0003레이너: 한글 English 123",utf8="\u0004UTF-8 한글 ✓";
  for(boolean russian:new boolean[]{false,true})for(String pref:new String[]{"auto","western","ru","ko"})for(int mode:new int[]{1,2}){
   GameLanguage.russianData=russian;GameLanguage.selectMapText(pref);byte[] data=map(hangul,GameLanguage.KOREAN,mode);
   NativeMapInfo info=NativeMapInfo.parse(data,GameLanguage.mapCharset());need(info.usesEud,"EUD signature lost");need(info.title.equals(hangul.substring(1))&&info.description.equals(hangul.substring(1))&&info.forceNames[0].equals(hangul.substring(1)),"Metadata did not force CP949");
   NativeCampaign custom=new NativeCampaign(data,0,true);need(custom.textCharset.equals(GameLanguage.KOREAN)&&custom.text(1).equals(hangul),"Presenter did not force CP949");custom.tick(0);need(custom.message.contains(hangul),"Briefing consumer lost Korean");
   NativeCampaign archive=new NativeCampaign(data,0,false);need(archive.textCharset.equals(GameLanguage.charset()),"EUD policy leaked into archive campaigns");
   custom.enterMission();NativeBridge.runtime=true;NativeBridge.wire=wire(hangul.getBytes(GameLanguage.KOREAN));custom.poll();need(custom.message.contains(hangul),"Live EUD wire did not force CP949");
   StringBuilder names=new StringBuilder("PLAYERS105\n1");for(byte b:"레이너".getBytes(GameLanguage.KOREAN))names.append(String.format(Locale.ROOT,"%02x",b&255));for(int i=1;i<12;i++)names.append("\n0");need(EudPlayerNames105.parse(names.toString(),custom.textCharset)[0].equals("레이너"),"Player label charset differs");
   NativeCampaign unicode=new NativeCampaign(map(utf8,StandardCharsets.UTF_8,mode),0,true);need(unicode.text(1).equals(utf8),"UTF-8 priority lost");need(NativeCampaign.runtimeMessage96(wire(utf8.getBytes(StandardCharsets.UTF_8)),unicode.textCharset).contains(utf8),"UTF-8 live priority lost");
   NativeCampaign english=new NativeCampaign(map("Raynor English 123",StandardCharsets.US_ASCII,mode),0,true);need(english.text(1).equals("Raynor English 123"),"English changed");
  }
  for(int mode:new int[]{0,3,4})for(String pref:new String[]{"western","ru"}){
   GameLanguage.selectMapText(pref);Charset cs=GameLanguage.mapCharset();String label=pref.equals("ru")?"Рейнор":"Raynor café";byte[] data=map(label,cs,mode);need(!NativeMapInfo.parse(data,cs).usesEud,"Disabled/nonEUD trigger forced Korean");need(new NativeCampaign(data,0,true).text(1).equals(label),"Ordinary UMS language changed");
  }
  System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"build\":113}");
 }
}
