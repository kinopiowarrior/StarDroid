package org.openbw.androidtest;

import java.nio.file.*;
import java.util.*;

/** Supplied, unchanged Enslavers CHKs and independent portrait/wait clocks. */
public final class Briefing140Test {
  static int checks,lines;
  static void check(boolean b,String why){checks++;if(!b)throw new AssertionError(why);}
  static NativeCampaign.Action action(int type,int slot,int duration){NativeCampaign.Action a=new NativeCampaign.Action();a.type=type;a.slot=slot;a.duration=duration;return a;}
  static void map(Path path)throws Exception{
    byte[] chk=Files.readAllBytes(path);
    for(int player:new int[]{0,3,7}){
      NativeCampaign c=new NativeCampaign(chk,player,true);c.replay();c.tick(0);
      check(c.message.startsWith("EMPEROR MENGSK:"),"Portrait-speaking action blocked first authored text: "+path);
      check(c.briefingSpeaking140(0),"Portrait did not speak while first line was visible");
      check(c.remaining>0&&c.textRemaining>0,"Authored Wait/Text duration missing");
      LinkedHashSet<String> expected=new LinkedHashSet<>(),observed=new LinkedHashSet<>();
      for(NativeCampaign.Action a:c.actions)if(a.type==3&&!c.text(a.text).isEmpty())expected.add(c.text(a.text));
      for(int t=0;t<300000;t+=100){
        if(!c.message.isEmpty())observed.add(c.message);
        NativeBridge.audio=false;c.tick(100);
        if(c.index==c.actions.size()&&c.remaining<=0&&c.textRemaining<=0)break;
      }
      check(observed.equals(expected),"Authored lines missing or out of order in "+path+": "+observed.size()+" / "+expected.size());
      check(observed.stream().anyMatch(x->x.contains("End of Briefing")),"End of Briefing never shown");
      lines+=observed.size();c.replay();c.tick(0);check(c.message.startsWith("EMPEROR MENGSK:"),"Replay did not restart text");
      c.enterMission();for(int i=0;i<4;i++)check(!c.briefingSpeaking140(i),"Speaking animation survived mission start");
    }
  }
  public static void main(String[] args)throws Exception{
    for(String path:args)map(Paths.get(path));
    NativeCampaign c=new NativeCampaign(new byte[0],0);
    c.actions.add(action(7,0,1000));c.actions.add(action(7,2,2000));c.actions.add(action(1,0,5000));
    c.replay();c.tick(0);check(c.index==3&&c.remaining==5000,"Speaking actions blocked independent Wait");
    check(c.briefingSpeaking140(0)&&c.briefingSpeaking140(2),"Concurrent authored portrait animations lost");
    c.tick(1001);check(!c.briefingSpeaking140(0)&&c.briefingSpeaking140(2)&&c.remaining==3999,"Portrait durations coupled to script wait");
    c.tick(1000);check(!c.briefingSpeaking140(2)&&c.remaining==2999,"Portrait timer did not expire independently");
    c.replay();for(int i=0;i<4;i++)check(!c.briefingSpeaking140(i),"Replay retained a portrait timer");
    NativeCampaign.Action speech=action(8,1,500);speech.sound=0;c.actions.clear();c.actions.add(speech);c.replay();c.tick(0);
    check(c.briefingSpeaking140(1)&&!c.briefingSpeaking140(0),"Transmission portrait regressed");
    c.tick(501);check(!c.briefingSpeaking140(1),"Transmission portrait never stopped");
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"authoredLinesObserved\":"+lines+"}");
  }
}
