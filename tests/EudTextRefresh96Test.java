package org.openbw.androidtest;
import java.io.*;
import java.nio.charset.*;
import java.util.*;

public final class EudTextRefresh96Test {
  static int checks;
  static void check(boolean condition,String why){++checks;if(!condition)throw new AssertionError(why);}
  static String wire(String... rows){
    StringBuilder b=new StringBuilder("EUD96");
    for(int r=0;r<13;r++){b.append('\n');String value=r<rows.length?rows[r]:"";for(byte v:value.getBytes(StandardCharsets.UTF_8))b.append(String.format(Locale.ROOT,"%02x",v&255));}
    return b.toString();
  }
  static String fixed(String... rows){String[] all=new String[11];Arrays.fill(all,"");System.arraycopy(rows,0,all,0,Math.min(11,rows.length));return String.join("\n",all);}
  static NativeCampaign campaign()throws Exception{
    byte[] old="Cached old caption".getBytes("US-ASCII");byte[] chk=new byte[8+4+old.length+1];System.arraycopy("STR ".getBytes("US-ASCII"),0,chk,0,4);chk[4]=(byte)(chk.length-8);chk[8]=1;chk[10]=4;System.arraycopy(old,0,chk,12,old.length);return new NativeCampaign(chk,0);
  }
  public static void main(String[] args)throws Exception{
    check(NativeCampaign.runtimeMessage96(wire("Live","","\u0003Color\r")).equals(fixed("Live","","\u0003Color")),"Fixed ring rows/CR/color controls changed");
    check(NativeCampaign.runtimeMessage96(wire("Misión 第三波")).equals(fixed("Misión 第三波")),"UTF8 runtime bytes were not decoded");
    String legacy=wire("x").replaceFirst("78","e9");check(NativeCampaign.runtimeMessage96(legacy).equals(fixed("é")),"Legacy byte fallback failed");
    check(NativeCampaign.runtimeMessage96(wire()).isEmpty(),"Empty ring produced visible blank text");
    for(String bad:new String[]{null,"EUD96","EUD95\n",wire("x").replaceFirst("78","7"),wire("x").replaceFirst("78","gg"),wire("x").replaceFirst("78","00"),wire(new String(new char[219]).replace('\0','x'))})check(NativeCampaign.runtimeMessage96(bad).isEmpty(),"Malformed runtime text was accepted");
    NativeCampaign c=campaign();c.textClock=()->NativeBridge.frame*42L;NativeBridge.eud=true;NativeBridge.runtime=wire("Live caption");NativeBridge.events="9\t1\t0\t4000\t0";c.poll();
    check(c.message.equals(fixed("Live caption"))&&c.messages.isEmpty(),"EUD event used cached CHK text or duplicated output");
    NativeBridge.runtime=wire("Direct edit");c.poll();check(c.message.equals(fixed("Direct edit")),"Direct edit without event did not refresh");
    NativeBridge.runtime=wire();c.poll();check(c.message.isEmpty(),"Direct clear/expiry left stale text");
    NativeBridge.runtime=wire("Transmission caption");NativeBridge.events="7\t1\t1\t9000\t16\n7\t1\t2\t9000\t17";c.poll();
    check(c.message.equals(fixed("Transmission caption"))&&c.messages.isEmpty(),"Transmission caption used stale CHK text");
    check(c.pendingSpeech.size()==1&&NativeBridge.lastSound==1&&c.portraits[0]==16,"Runtime caption broke native voice/portrait queue");
    NativeBridge.audio=false;c.poll();check(c.pendingSpeech.isEmpty()&&NativeBridge.lastSound==2&&c.portraits[0]==17,"Queued EUD transmission no longer plays in order");
    String[] special=new String[13];Arrays.fill(special,"");special[11]="Top status";special[12]="Canonical error";NativeBridge.runtime=wire(special);c.poll();
    check(c.message.isEmpty()&&c.runtimeHint96.equals("Top status")&&c.runtimeStatus96.equals("Canonical error"),"Special rows were lost or duplicated in ordinary ring");
    NativeBridge.runtime=wire();c.poll();check(c.runtimeHint96.isEmpty()&&c.runtimeStatus96.isEmpty(),"Special row expiry did not clear presentation");
    c.enterReplay();check(c.message.isEmpty()&&c.runtimeHint96.isEmpty()&&c.runtimeStatus96.isEmpty(),"Replay seek retained old special rows");
    NativeBridge.eud=false;NativeBridge.audio=false;NativeBridge.events="9\t1\t0\t4000\t0";c.poll();check(c.message.equals("Cached old caption")&&c.messages.size()==1,"Ordinary nonEUD DisplayText changed");
    NativeBridge.frame=96;c.poll();check(c.message.isEmpty(),"Ordinary nonEUD text lifetime changed");
    System.out.println("PASS "+checks+" EUD text refresh96 Java checks (native bytes, direct edits, special rows, deadlines, transmission, legacy nonEUD)");
  }
}
final class NativeArt {static String normal(String s){return s.replace('\\','/').toLowerCase(Locale.ROOT);}}
final class NativeBridge {
  static int frame,lastSound;static boolean eud,audio;static String events="",runtime="";
  static int value(int query,int argument){return query==8?frame:query==41?(eud?1:0):-1;}
  static String text(int query){if(query==5){String v=events;events="";return v;}return query==16?runtime:"0\t0";}
  static boolean playing(int channel){return audio;}
  static int campaignSound(int id){lastSound=id;audio=true;return 1000;}
  static void campaignEffect(int id){}
  static void sound(byte[] bytes,int channel,boolean loop){audio=false;}
  static void seekSound(int channel,int position){}
  static byte[] archiveText(String path){return null;}
}
