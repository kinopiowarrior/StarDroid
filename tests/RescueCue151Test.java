package org.openbw.androidtest;
import java.io.*;
import java.util.*;
import org.json.*;

/** Original expterran03's eight zero-wait rescue transmissions through the real presenter. */
public final class RescueCue151Test {
  static int checks;
  static void check(boolean b,String why){checks++;if(!b)throw new AssertionError(why);}
  static byte[] fixture() throws Exception {
    String[] strings={"Caption", "staredit\\wav\\TRescue.wav", "sound\\Misc\\PRESCUE.WAV", "Sound/Misc/ZRescue.wav", "sound/terran/voice.wav", "sound/misc/other-trescue.wav"};
    ByteArrayOutputStream data=new ByteArrayOutputStream();int size=2+2*strings.length;data.write(strings.length);data.write(0);
    for(String s:strings){data.write(size&255);data.write(size>>8);size+=s.length()+1;}
    for(String s:strings){data.write(s.getBytes("US-ASCII"));data.write(0);}
    ByteArrayOutputStream chk=new ByteArrayOutputStream();chk.write("STR ".getBytes("US-ASCII"));for(int i=0;i<4;i++)chk.write(data.size()>>(8*i));chk.write(data.toByteArray());return chk.toByteArray();
  }
  static void events(NativeCampaign c,int sound,int count){StringBuilder b=new StringBuilder();for(int i=0;i<count;i++)b.append("7\t0\t").append(sound).append("\t0\t0\n");NativeBridge.events=b.toString();c.poll();}
  public static void main(String[] args)throws Exception {
    NativeCampaign c=new NativeCampaign(fixture(),0);c.enterMission();NativeBridge.starts=0;
    check(c.rescueCue151(2)&&c.rescueCue151(3)&&c.rescueCue151(4),"Case/slash/race rescue identity mismatch");check(!c.rescueCue151(0)&&!c.rescueCue151(5)&&!c.rescueCue151(6),"Ordinary recordings classified as rescue");
    events(c,2,8);check(NativeBridge.starts==8&&c.pendingSpeech.isEmpty(),"Ruins of Tarsonis lost scripted rescue sounds");
    events(c,3,2);check(NativeBridge.starts==10&&NativeBridge.lastSound==3,"A different rescue sound lost during playback");
    c.enterMission();NativeBridge.starts=0;NativeBridge.events="7\t1\t5\t0\t16\n7\t1\t6\t0\t17";c.poll();
    check(NativeBridge.starts==2 && c.portraits[0]==17 && c.pendingSpeech.isEmpty(),"Short authored waits failed to change speaker immediately");
    NativeCampaign.Action old=new NativeCampaign.Action();old.sound=2;old.unit=0;c.pendingSpeech.add(old);
    NativeCampaign.Action line=new NativeCampaign.Action();line.sound=5;line.unit=1;c.pendingSpeech.add(line);
    JSONObject saved=c.save();NativeCampaign loaded=new NativeCampaign(fixture(),0);loaded.restore(saved);
    check(loaded.pendingSpeech.size()==2,"Legacy pending actions lost");int before=NativeBridge.starts;loaded.poll();
    check(NativeBridge.starts==before+2 && loaded.portraits[0]==1 && loaded.pendingSpeech.isEmpty(),"Legacy announcements failed to resume in order");
    c.enterMission();NativeBridge.starts=0;NativeCampaign.Action briefing=new NativeCampaign.Action();briefing.type=2;briefing.sound=2;c.actions.clear();c.actions.add(briefing);c.replay();c.tick(0);check(NativeBridge.starts==1,"Authored briefing rescue sound swallowed");
    System.out.println("PASS "+checks+" NativeCampaign rescue checks: eight-event handover, overlap, immediate portrait, legacy save and briefing");
  }
}
final class NativeArt {static String normal(String s){return s.replace('\\','/').toLowerCase(Locale.ROOT);}}
final class LaunchTiming205 {static long begin(String a,String b){return 0;}static void end(String a,String b,long start){}}
final class GameLocales149 {static String code(String s){return s;}static String campaignCode(){return "en";}}
final class NativeBridge {
  static String events="";static int starts,lastSound;static boolean audio;
  static int value(int query,int arg){return query==8?100:query==41?0:query==19?(audio?0:-1):-1;}
  static String text(int query){if(query==5){String s=events;events="";return s;}return "0\t0";}
  static boolean playing(int channel){return audio;}
  static int campaignSound(int sound){audio=true;lastSound=sound;starts++;return 1000;}
  static void campaignEffect(int sound){}
  static void sound(byte[] data,int channel,boolean loop){audio=false;}
  static void seekSound(int channel,int position){}
  static byte[] archiveText(String path){return null;}
}
