package org.openbw.androidtest;
import java.nio.file.*;
import java.util.*;

/** Actual campaign presenter with a stub of the native optional-audio return contract. */
public final class AudioFlow102Test {
  static int checks;
  static void check(boolean ok,String reason){++checks;if(!ok)throw new AssertionError(reason);}
  static NativeCampaign.Action action(int type,int text,int sound,int duration){NativeCampaign.Action a=new NativeCampaign.Action();a.type=type;a.text=text;a.sound=sound;a.duration=duration;a.unit=0;return a;}
  public static void main(String[] args)throws Exception {
    byte[] chk=Files.readAllBytes(Paths.get(args[0]));NativeCampaign c=new NativeCampaign(chk,0);
    c.actions.clear();c.actions.add(action(2,0,12,0));c.actions.add(action(4,7,0,0));
    NativeCampaign.Action t=action(8,19,13,2300);t.modifier=8;t.adjustment=700;c.actions.add(t);
    c.actions.add(action(3,8,0,1000));c.replay();c.tick(0);
    check(c.objectives.equals(c.text(7)),"Missing briefing WAV stopped later actions");
    check(c.transmission&&c.remaining==3000&&c.message.equals(c.text(19)),"Missing recording lost authored briefing text/timer");
    c.tick(1000);check(c.transmission&&c.remaining==2000,"Silent transmission did not advance with clock");
    c.tick(2001);check(!c.transmission&&c.message.equals(c.text(8)),"Silent transmission blocked next briefing text");
    c.actions.clear();NativeCampaign.Action longVoice=action(8,19,99,1000);longVoice.modifier=7;longVoice.adjustment=1000;c.actions.add(longVoice);c.replay();c.tick(0);
    check(c.remaining==1000 && c.message.equals(c.text(19)),"Authored Set duration lost to recording length");
    NativeBridge.position=1000;c.tick(1000);check(!c.transmission,"Set duration did not expire");
    longVoice.modifier=8;c.replay();c.tick(0);check(c.remaining==2000,"Add duration used the recording length");
    c.tick(2001);check(!c.transmission,"Added authored wait never completed");
    c.enterMission();NativeBridge.events="8\t0\t14\t0\t0\n9\t7\t0\t0\t0\n7\t19\t13\t5000\t16";c.poll();
    check(NativeBridge.effects==1,"Missing trigger effect was not consumed");
    check(c.message.contains(c.text(7))&&c.message.contains(c.text(19)),"Bad effect/voice prevented later text events");
    check(c.portraits[0]==16&&c.messageUntil>=5000/42.,"Missing voice discarded transmission portrait/timing");
    check(!NativeBridge.audio,"Missing clip fabricated an active recording");
    c.enterMission();NativeBridge.events="7\t19\t10\t200\t16\n7\t19\t13\t3000\t17\n7\t19\t18\t200\t18";c.poll();
    check(NativeBridge.audio && NativeBridge.lastSound==18 && c.pendingSpeech.isEmpty(),"Missing middle file blocked the later voice");
    org.json.JSONObject saved=c.save();NativeBridge.audio=false;c.restore(saved);check(c.message.contains(c.text(19)),"Restored dialogue lost caption");
    System.out.println("PASS "+checks+" actual NativeCampaign optional-audio checks");
  }
}
final class NativeArt {static String normal(String value){return value.replace('\\','/').toLowerCase(Locale.ROOT);}}
final class NativeBridge {
  static String events="";static int frame,lastSound,effects,position;static boolean audio;
  static int value(int q,int p){return q==8?frame:q==41?0:q==19?(audio?position:-1):-1;}
  static String text(int q){if(q==5){String s=events;events="";return s;}return "0\t0";}
  static boolean playing(int ch){return audio;}
  static int campaignSound(int id){lastSound=id;position=0;audio=id==10||id==18||id==99;return id==99?Integer.MAX_VALUE:audio?200:0;}
  static void campaignEffect(int id){effects++;}
  static void sound(byte[] bytes,int channel,boolean loop){audio=false;}
  static void seekSound(int channel,int position){}
  static byte[] archiveText(String path){return null;}
}
