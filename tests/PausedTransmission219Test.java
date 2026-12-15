package org.openbw.androidtest;

import java.io.ByteArrayOutputStream;
import java.util.Locale;
import org.json.JSONObject;

public final class PausedTransmission219Test {
  private static final String[] STRINGS={
    "Raszagal\fBring the crystals", "staredit\\wav\\P8M00RAS.wav", "Orders", "Next", "staredit\\wav\\next.wav"
  };
  private static int checks, releasedText, releasedWav, releases;

  private static void check(boolean value,String reason) {
    checks++;
    if(!value)throw new AssertionError(reason);
  }

  private static NativeCampaign mission() throws Exception {
    ByteArrayOutputStream data=new ByteArrayOutputStream();
    int offset=2+2*STRINGS.length;
    data.write(STRINGS.length);data.write(0);
    for(String s:STRINGS){data.write(offset);data.write(offset>>8);offset+=s.length()+1;}
    for(String s:STRINGS){data.write(s.getBytes("US-ASCII"));data.write(0);}
    ByteArrayOutputStream chk=new ByteArrayOutputStream();
    chk.write("STR ".getBytes("US-ASCII"));for(int i=0;i<4;i++)chk.write(data.size()>>(8*i));
    data.writeTo(chk);
    releases=0;
    NativeCampaign c=new NativeCampaign(chk.toByteArray(),0,false,(text,wav)->{
      releases++;releasedText=text;releasedWav=wav;
    });
    c.textClock=()->NativeBridge.frame*42L;
    c.enterMission();NativeBridge.frame=5;NativeBridge.events="";NativeBridge.missing=false;
    return c;
  }

  private static void run(NativeCampaign c,String events) {
    NativeBridge.events=events;
    c.poll();
  }

  private static final String RASZAGAL="7\t1\t2\t10957\t98";
  private static final String ORDERS="9\t3\t0\t0\t0";
  private static final String SAME_CAPTION="9\t1\t0\t0\t0";
  private static final String NEXT="7\t4\t5\t3000\t16";

  public static void main(String[] args) throws Exception {
    NativeCampaign c=mission();
    run(c,ORDERS+"\n"+RASZAGAL+"\n"+SAME_CAPTION);
    check(c.messages.size()==5 && c.portraits[c.talking]==98,"starting portrait and caption");
    c.observeMissionPause();
    NativeBridge.finishVoice();
    check(c.talking==0 && c.messages.size()==5,"presentation stays intact until resume");
    c.poll();
    check(releases==1 && releasedText==1 && releasedWav==2,"exact IDs forwarded once to game audio");
    check(c.talking==-1 && c.message.equals("Orders\nRaszagal\nBring the crystals"),"finished voice clears only its own rows/portrait");

    c=mission();run(c,RASZAGAL);c.observeMissionPause();c.poll();
    check(releases==0,"early resume keeps scripted speech suppression");
    check(c.talking==0 && c.messages.size()==2,"early resume keeps the actual speaking portrait and both lines");
    c.observeMissionPause();c.poll();NativeBridge.finishVoice();c.poll();
    check(c.talking==-1 && c.message.isEmpty(),"early resume then audio completion retires the same line");

    c=mission();run(c,RASZAGAL);NativeBridge.finishVoice();c.observeMissionPause();c.poll();
    check(c.talking==-1 && c.message.isEmpty(),"final block between pause input and first paused draw");
    c=mission();run(c,RASZAGAL);NativeBridge.finishVoice();c.poll();c.observeMissionPause();c.poll();
    check(c.talking==0 && c.messages.size()==2,"already-observed unpaused completion retains authored display time");
    NativeBridge.frame=500;c.poll();
    check(c.talking==-1 && c.message.isEmpty(),"normal authored expiry");

    c=mission();run(c,RASZAGAL+"\n"+NEXT);c.observeMissionPause();
    check(c.pendingSpeech.isEmpty() && NativeBridge.voice==5 && c.portraits[c.talking]==16,"successor starts and owns the portrait immediately");
    NativeBridge.finishVoice();c.poll();
    check(releases==1 && releasedText==4 && releasedWav==5,"paused completion releases the latest voice");
    check(c.talking==-1 && !c.message.contains("Next") && c.message.contains("crystals"),"only the finished speaker's caption is removed");

    c=mission();run(c,RASZAGAL+"\n29\t0\t0\t20000\t9");c.observeMissionPause();
    NativeBridge.finishVoice();c.poll();
    check(c.message.isEmpty() && c.talking==0 && c.portraitSpeaking && c.portraits[0]==9,"independent Talking Portrait survives");

    c=mission();run(c,RASZAGAL+"\n7\t3\t0\t10000\t7");c.observeMissionPause();
    NativeBridge.finishVoice();c.poll();
    check(c.message.equals("Orders") && c.talking==0 && c.portraits[0]==7,"unvoiced Transmission keeps its caption and portrait");

    c=mission();NativeBridge.missing=true;run(c,RASZAGAL);c.observeMissionPause();c.poll();
    check(releases==0,"missing audio cannot release a scripted mute");
    check(c.talking==0 && c.messages.size()==2,"missing WAV keeps its reading time");

    c=mission();run(c,ORDERS+"\n"+RASZAGAL);
    for(int i=0;i<10;i++)run(c,ORDERS);
    check(c.messages.size()==11 && c.messages.get(0).equals("Bring the crystals"),"capacity evicts only the first voice row");
    c.observeMissionPause();NativeBridge.finishVoice();c.poll();
    check(c.talking==-1 && c.messages.size()==10 && !c.message.contains("crystals"),"capacity eviction preserves ownership");

    c=mission();run(c,RASZAGAL);c.observeMissionPause();NativeBridge.finishVoice();
    JSONObject completed=c.save();c=mission();c.restore(completed);c.poll();
    check(c.message.isEmpty() && c.talking==-1,"save made after paused completion");
    c=mission();run(c,RASZAGAL);c.observeMissionPause();NativeBridge.position=420;
    JSONObject partial=c.save();c=mission();c.restore(partial);c.poll();
    check(c.messages.size()==2 && c.talking==0 && NativeBridge.position==420,"partial saved voice resumes at its mixer position");
    NativeBridge.finishVoice();c.poll();
    check(c.message.isEmpty() && c.talking==-1,"restored paused voice cleans up at its end");

    for(String field:new String[]{"voiceCaptionFirst","voiceCaptionEnd","voiceOwnsPortrait","voiceCrossedPause"})partial.remove(field);
    c=mission();c.restore(partial);c.observeMissionPause();NativeBridge.finishVoice();c.poll();
    check(c.message.isEmpty() && c.talking==-1,"legacy save with identifiable voice caption");

    c=mission();run(c,RASZAGAL);c.observeMissionPause();run(c,"216\t0\t0\t0\t0\n"+NEXT);
    NativeBridge.finishVoice();c.poll();
    check(c.message.equals("Next") && c.talking==0,"Escape and replacement dialogue reset ownership");
    System.out.println("PASS "+checks+" campaign pause presentation checks");
  }
}

final class NativeArt {
  static String clean(String s){return s;}
  static String normal(String path){return path.replace('\\','/').toLowerCase(Locale.ROOT);}
}
final class GameLocales149 {static String campaignCode(){return "en";} static String code(String s){return s;}}
final class NativeBridge {
  static String events="";
  static int frame, voice, position=-1;
  static boolean missing;
  static void finishVoice(){voice=0;position=-1;}
  static int value(int q,int arg){return q==8?frame:q==19?position:0;}
  static String text(int q) {
    if(q==5){String result=events;events="";return result;}
    return "0\t0";
  }
  static boolean playing(int channel){return channel==62 && position>=0;}
  static int campaignSound(int sound) {
    finishVoice();if(missing)return 0;
    voice=sound;position=0;return 1000;
  }
  static void campaignEffect(int sound){}
  static void sound(byte[] bytes,int channel,boolean loop){if(channel==62)finishVoice();}
  static void seekSound(int channel,int ms){if(channel==62)position=ms;}
  static byte[] archiveText(String path){return null;}
}

final class LaunchTiming205 {
  static long begin(String a,String b){return 0;}
  static void end(String a,String b,long start){}
}
