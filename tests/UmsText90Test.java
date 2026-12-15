package org.openbw.androidtest;
import java.io.*;
import java.nio.charset.*;
import java.util.*;
import org.json.*;

public final class UmsText90Test {
 static int checks;
 static void check(boolean okay,String why){checks++;if(!okay)throw new AssertionError(why);}
 static void word(byte[] b,int p,int n){b[p]=(byte)n;b[p+1]=(byte)(n>>>8);}
 static void dword(byte[] b,int p,int n){word(b,p,n);word(b,p+2,n>>>16);}
 static byte[] scenario(String... values)throws Exception {
  ByteArrayOutputStream body=new ByteArrayOutputStream();byte[] offsets=new byte[2+2*values.length];word(offsets,0,values.length);
  for(int i=0;i<values.length;i++){word(offsets,2+i*2,offsets.length+body.size());body.write(values[i].getBytes("UTF-8"));body.write(0);}
  byte[] all=new byte[8+offsets.length+body.size()];System.arraycopy("STR ".getBytes("US-ASCII"),0,all,0,4);dword(all,4,all.length-8);
  System.arraycopy(offsets,0,all,8,offsets.length);System.arraycopy(body.toByteArray(),0,all,8+offsets.length,body.size());return all;
 }
 static NativeCampaign make(String... values)throws Exception{NativeCampaign c=new NativeCampaign(scenario(values),0);c.textClock=()->NativeBridge.frame*42L;return c;}
 static void poll(NativeCampaign c,int frame,String events){NativeBridge.frame=frame;NativeBridge.events=events;c.poll();}
 static List<String> draw(String text,int width){Canvas c=new Canvas();new NativeArt.Font().draw(c,text,0,0,width,0,2,12);return c.drawn;}
 public static void main(String[] args)throws Exception {
  NativeCampaign c=make("Old panel","\n\n\n\n\n\n\n\n\n\n\nNew panel","\f\f\f\f\f\f\f\f\f\f\fFinal panel","\u0003Élite 第三隊","A\tB\nC\rD\fE");
  poll(c,0,"9\t1\t0\t0\t0");check(c.message.equals("Old panel"),"Initial text missing");
  poll(c,1,"9\t2\t0\t0\t0");check(!c.message.contains("Old")&&c.message.endsWith("New panel")&&c.messages.size()==11,"Blank-line refresh failed to evict prior text");
  poll(c,2,"9\t3\t0\t0\t0");check(!c.message.contains("New panel")&&c.message.endsWith("Final panel"),"Form-feed refresh failed");
  for(int i=0;i<30;i++)c.appendMessage("Row "+i,999);
  poll(c,3,"");check(c.messages.size()==11&&c.messages.get(0).equals("Row 19")&&c.messages.get(10).equals("Row 29"),"Message queue kept old instead of newest lines");
  JSONObject saved=c.save();NativeCampaign restored=make("unused");restored.restore(saved);
  check(restored.messages.equals(c.messages)&&restored.message.equals(c.message)&&restored.messageEnds.equals(c.messageEnds),"Eleven-line save roundtrip failed");
  JSONArray legacy=new JSONArray().put("First\nSecond"),ends=new JSONArray().put(1000);
  saved.put("messages",legacy).put("messageEnds",ends);restored.restore(saved);
  check(restored.messages.size()==2&&restored.message.equals("First\nSecond"),"Old whole-message save migration lost lines");
  c.enterMission();poll(c,10,"9\t1\t0\t2147483647\t0");poll(c,106,"");check(c.message.isEmpty(),"Display Text incorrectly used unused CHK duration field");
  check(make("short").strings.displayDuration(1)==4000,"Short display timer changed");
  char[] longLine=new char[100];Arrays.fill(longLine,'x');check(make(new String(longLine)).strings.displayDuration(1)==5000,"Long display timer did not extend");
  char[] padding=new char[100];Arrays.fill(padding,'\r');check(make(new String(padding)).strings.displayDuration(1)==5000,"CR timer padding was discarded");
  poll(c,110,"12\t1\t0\t0\t0");check(c.objectives.equals("Old panel"),"Objective set did not update");
  poll(c,111,"12\t0\t0\t0\t0");check(c.objectives.isEmpty(),"Explicit empty objective did not clear");
  c.enterMission();poll(c,120,"7\t2\t1\t4000\t16");poll(c,400,"");check(c.message.endsWith("New panel"),"Multiline transmission expired while speech playing");
  NativeBridge.audio=false;poll(c,401,"");check(c.message.isEmpty(),"Transmission text did not expire after speech");
  HudNames90 hud=new HudNames90();hud.scenarioText=c.strings;hud.names[0]="Marine";NativeBridge.indices[0]=4;
  check(hud.unitName(0,"fallback").equals("\u0003Élite 第三隊"),"Custom localized name replaced by stock stat_txt or corrupted encoding");
  NativeBridge.indices[0]=5;check(hud.unitName(0,"fallback").equals("A B C D E"),"Name delimiters leaked into UI fields");
  NativeBridge.indices[0]=0;check(hud.unitName(0,"fallback").equals("Marine"),"Default name fallback failed");
  NativeBridge.indices[0]=999;check(hud.unitName(0,"fallback").equals("Marine"),"Invalid string ID did not fall back");
  NativeBridge.indices[0]=4;hud.scenarioText=null;check(hud.unitName(0,"fallback").equals("Marine"),"Melee inherited prior scenario names");
  check(hud.unitName(-1,"Unknown").equals("Unknown")&&hud.unitName(228,"Unknown").equals("Unknown"),"Invalid type bounds failed");
  hud.scenarioText=c.strings;NativeBridge.indices[0]=4;
  check(hud.commandUnitLabel(new String[]{"m","Old unit name","1","0"}).equals("\u0003Élite 第三隊"),"Production tooltip lost custom map name");
  for(String label:new String[]{"Select Larva","Build Nydus Exit","Build Interceptor","Build Scarab","Merge Archon","Merge Heroes","Dark Archon"})
    check(hud.commandUnitLabel(new String[]{"x",label,"1","0"}).equals(label),"Unit icon replaced action label: "+label);
  check(hud.commandUnitLabel(new String[]{"a","Attack","1","-1"}).equals("Attack"),"Ordinary command label changed");
  check(draw("A\u000bB\u0004C\nD",0).equals(Arrays.asList("65:2:0:0","68:2:0:12")),"0B invisibility leaked or survived newline");
  check(draw("A\u0014B\u0003C\nD",0).equals(Arrays.asList("65:2:0:0","68:2:0:12")),"14 invisibility ignored");
  check(draw("\u0005A\u0006B\nC",0).equals(Arrays.asList("65:5:0:0","66:5:1:0","67:2:0:12")),"Grey lock or default newline color incorrect");
  check(draw("\u0003A\nB",0).equals(Arrays.asList("65:3:0:0","66:2:0:12")),"Classic line color leaked");
  check(draw("A\rB\u001aC",0).equals(Arrays.asList("65:2:0:0","66:2:1:0","67:2:2:0")),"CR/EOF changed color or width");
  check(draw("\u0012\u0013A",20).equals(Arrays.asList("65:2:19:0")),"Center incorrectly overrides right alignment");
  check(draw("\u0003A\u0004B\u0001C",0).equals(Arrays.asList("65:3:0:0","66:4:1:0","67:3:2:0")),"Mimic color does not restore previous color");
  System.out.println("PASS "+checks+" UMS90 message refresh/name/font checks");
 }
}
final class NativeBridge {
 static int frame;static String events="",status="0\t0";static boolean audio;static int[] indices=new int[228];
 static int value(int query,int n){return query==8?frame:query==34&&n>=0&&n<228?indices[n]:-1;}
 static String text(int query){if(query==5){String out=events;events="";return out;}return status;}
 static boolean playing(int channel){return audio;}
 static int campaignSound(int id){audio=true;return 1000;}
 static void campaignEffect(int id){}
 static void sound(byte[] b,int channel,boolean loop){audio=false;}
 static void seekSound(int channel,int position){}
 static byte[] archiveText(String path){return null;}
}
