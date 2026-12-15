package org.openbw.androidtest;
import java.util.*;
import org.json.*;
public final class CinematicSkip111Test {
 static int checks;
 static void check(boolean b,String why){++checks;if(!b)throw new AssertionError(why);}
 static NativeCampaign campaign()throws Exception {
  byte[] old="Caption".getBytes("US-ASCII");byte[] chk=new byte[8+4+old.length+1];System.arraycopy("STR ".getBytes("US-ASCII"),0,chk,0,4);chk[4]=(byte)(chk.length-8);chk[8]=1;chk[10]=4;System.arraycopy(old,0,chk,12,old.length);return new NativeCampaign(chk,0);
 }
 public static void main(String[] args)throws Exception {
  NativeCampaign c=campaign();NativeBridge.eud=false;NativeBridge.frame=20;
  NativeBridge.events="9\t1\t0\t4000\t0";c.poll();check(c.message.equals("Caption"),"Ordinary text missing");
  NativeBridge.events="7\t1\t1\t9000\t16\n7\t1\t2\t9000\t17";c.poll();check(NativeBridge.audio&&c.pendingSpeech.size()==1&&c.portraits[0]==16,"Voice queue setup failed");
  c.objectives="Mission goal";c.next="next.scx";
  NativeBridge.events="216\t0\t0\t0\t0";c.poll();
  check(c.message.isEmpty()&&c.messages.isEmpty()&&c.messageEnds.isEmpty(),"Skip retained on-screen text");
  check(!NativeBridge.audio&&c.missionVoice==0&&c.missionText==0&&c.pendingSpeech.isEmpty(),"Skip retained speech or queue");
  check(c.talking==-1&&!c.portraitSpeaking&&Arrays.equals(c.portraits,new int[]{-1,-1,-1,-1}),"Skip retained portrait");
  check(c.objectives.equals("Mission goal")&&c.next.equals("next.scx"),"Skip erased persistent objectives/next mission");
  JSONObject saved=c.save();NativeCampaign restored=campaign();NativeBridge.lastSound=0;restored.restore(saved);restored.poll();
  check(!NativeBridge.audio&&NativeBridge.lastSound==0&&restored.pendingSpeech.isEmpty()&&restored.message.isEmpty(),"Saved skip resurrected voice/text");
  NativeBridge.events="7\t1\t3\t9000\t18\n216\t0\t0\t0\t0\n9\t1\t0\t4000\t0";c.poll();
  check(!NativeBridge.audio&&c.message.equals("Caption")&&c.messages.size()==1,"Skip lost a later ordered DisplayText event");
  NativeBridge.events="216\t0\t0\t0\t0\n7\t1\t4\t9000\t19";c.poll();
  check(NativeBridge.audio&&NativeBridge.lastSound==4&&c.portraits[0]==19&&c.pendingSpeech.isEmpty(),"Skip blocked later trigger speech");
  System.out.println("RESULT {\"build\":111,\"passed\":true,\"checks\":"+checks+",\"productionCampaignPoll\":true,\"savedSkipRoundtrip\":true,\"orderedEvents\":true}");
 }
}
final class NativeArt {static String normal(String s){return s.replace('\\','/').toLowerCase(Locale.ROOT);}}
final class NativeBridge {
  static int frame,lastSound,availability,cursor,commandCount,lastCommand,lastKey,lastScan;static String card="";static boolean eud,audio;static String events="",runtime="";
  static int value(int query,int argument){return query==62?availability:query==0?cursor:query==8?frame:query==41?(eud?1:0):-1;}
  static String text(int query){if(query==5){String v=events;events="";return v;}if(query==0)return card;return query==16?runtime:"0\t0";}
  static void command(int op,int key,int scan,int c,int d){++commandCount;lastCommand=op;lastKey=key;lastScan=scan;}
  static boolean playing(int channel){return audio;}
  static int campaignSound(int id){lastSound=id;audio=true;return 1000;}
  static void campaignEffect(int id){}
  static void sound(byte[] bytes,int channel,boolean loop){audio=false;}
  static void seekSound(int channel,int position){}
  static byte[] archiveText(String path){return null;}
}
