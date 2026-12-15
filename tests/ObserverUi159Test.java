package org.openbw.androidtest;

import java.io.IOException;
import java.util.Arrays;
import org.json.*;

/** Actual setup / saved metadata and statistics wire regressions, without Android. */
public final class ObserverUi159Test {
  static int checks;
  interface Checked {void run() throws Exception;}
  static void check(boolean yes,String why){checks++;if(!yes)throw new AssertionError(why);}
  static void rejects(Checked task,String why)throws Exception{
    try{task.run();throw new AssertionError(why);}catch(IOException|IllegalArgumentException expected){checks++;}
  }
  static MatchSetup roundtrip(MatchSetup value)throws Exception{return MatchSetup.read(new JSONObject(value.json().toString()),false);}
  static String player(int slot){return "R\t"+slot+"\t"+(slot%3)+"\t"+slot+"\t500\t100\t51\t100\t20\t7\tPlayer "+slot+"\n";}
  public static void main(String[] args)throws Exception{
    MatchSetup normal=new MatchSetup(false);
    check(!normal.json().has("localObserver159"),"Ordinary save format changed");
    check(!roundtrip(normal).localObserver159&&roundtrip(normal).firstHumanSlot()==0,"Ordinary role changed");
    for(int starts=2;starts<=8;starts++)for(int race=0;race<3;race++){
      MatchSetup s=new MatchSetup(false);s.limit(starts);s.races[0]=race;s.setLocalObserver159(true);
      check(s.localObserver159&&s.controllers[0]==2&&s.firstHumanSlot()==-1,"Observer consumed a combat slot");
      check(s.races[0]==race&&s.localSlot159()==0,"Observer invented a fourth race or invalid local index");
      check(s.hasOpponents(),"Two-start observer cannot watch a match");
      for(int i=0;i<starts;i++)s.controllers[i]=2;
      MatchSetup read=roundtrip(s),copy=s.copy();
      check(read.localObserver159&&copy.localObserver159,"Save/copy lost observer");
      check(Arrays.equals(read.controllers,s.controllers)&&Arrays.equals(copy.controllers,s.controllers),"Observer slot assignments changed");
      for(int i=0;i<starts;i++)check(read.controllers[i]==2,"An AI combatant disappeared");
      check(read.json().toString().equals(s.json().toString()),"Save roundtrip changed other match settings");
      s.validateRestoredObserver159(true);checks++;rejects(()->s.validateRestoredObserver159(false),"Mismatched native metadata accepted");
      rejects(()->MatchSetup.read(s.json(),true),"Local observer accepted by multiplayer");
      s.setLocalObserver159(false);check(s.firstHumanSlot()==0&&!s.localObserver159,"Returning to play lost local slot");
      check(!roundtrip(s).localObserver159,"Playing save retained observer");
    }
    MatchSetup closedZero=new MatchSetup(false);closedZero.limit(8);closedZero.setLocalObserver159(true);closedZero.controllers[0]=0;closedZero.controllers[2]=2;
    check(roundtrip(closedZero).controllers[0]==0,"Observer presentation index requires a fake active slot");
    MatchSetup team=new MatchSetup(false);team.setLocalObserver159(true);team.teamGame=true;team.teams[0]=team.teams[1]=1;
    rejects(()->roundtrip(team),"Same-team-only match accepted");team.teams[1]=2;check(roundtrip(team).hasOpponents(),"Opposing teams rejected");
    team.controllers[1]=0;rejects(()->roundtrip(team),"Only one AI accepted");
    MatchSetup empty=new MatchSetup(false);empty.limit(1);empty.setLocalObserver159(true);rejects(()->roundtrip(empty),"One-start observer accepted");
    MatchSetup invalid=new MatchSetup(false);invalid.setLocalObserver159(true);invalid.controllers[2]=1;rejects(()->roundtrip(invalid),"Hidden human observer accepted");
    JSONObject noRole=new MatchSetup(false).json();noRole.getJSONArray("controllers").put(0,2);rejects(()->MatchSetup.read(noRole,false),"Ordinary game accepted without human");
    for(Object bad:new Object[]{"true",1,0,JSONObject.NULL}){JSONObject j=normal.json();j.put("localObserver159",bad);rejects(()->MatchSetup.read(j,false),"Malformed observer role accepted");}
    JSONObject falseRole=normal.json().put("localObserver159",false);check(!MatchSetup.read(falseRole,false).localObserver159,"Explicit false role rejected");
    int[] owners={0,0,6,0,0,0,5,0},races={1,1,2,1,1,1,0,1},forces={0,0,1,0,0,0,2,0};
    MatchSetup ums=new MatchSetup(false);ums.setMapSettings(owners,races,forces,false,2);
    check(ums.firstHumanSlot()==2&&roundtrip(ums).controllers[6]==2,"Sparse UMS slots changed");
    JSONObject badUms=ums.json().put("localObserver159",true);rejects(()->MatchSetup.read(badUms,false),"UMS observer accepted");
    try{ums.setLocalObserver159(true);throw new AssertionError("UMS UI role enabled");}catch(IllegalStateException expected){checks++;}
    MatchSetup reset=new MatchSetup(false);reset.setLocalObserver159(true);reset.setMapSettings(owners,races,forces,false,2);check(!reset.localObserver159,"Mode switch retained observer");
    normal.validateRestoredObserver159(false);rejects(()->normal.validateRestoredObserver159(true),"Observer payload loaded as normal");

    String header="1000\t-1\n",units="P\t0\t1\t0\t30\t60\t4\t3\t0\t0\n",tech="P\t0\t2\t10\t60\t120\t0\t1\t235\t100\n",upgrade="P\t1\t3\t60\t120\t300\t0\t2\t300\t200\n";
    ObserverStats159 snapshot=ObserverStats159.parse(header+player(0)+units+tech+player(1)+upgrade);
    check(snapshot.frame==1000&&snapshot.view==-1&&snapshot.players.size()==2&&snapshot.production.size()==3,"Snapshot shape lost");
    check(snapshot.player(0).supply().equals("25.5/50"),"Half supply rounded away");
    check(snapshot.production(0).size()==2&&snapshot.production(1).size()==1,"Production owners mixed");
    check(snapshot.production.get(0).queued==4&&snapshot.production.get(0).active==3&&snapshot.production.get(0).progress()==.5f,"Production aggregation lost");
    check(snapshot.production.get(1).icon==235&&snapshot.production.get(1).labelIndex==100,"Research label/icon lost");
    check(snapshot.production.get(2).kind==3&&snapshot.production.get(2).id==60,"Upgrade row lost");
    ObserverStats159 queue=ObserverStats159.parse(header+player(0)+"P\t0\t1\t37\t0\t0\t10\t0\t37\t0\n");
    check(queue.production.get(0).active==0&&queue.production.get(0).progress()==0,"Queued-only jobs fabricated progress");
    StringBuilder full=new StringBuilder(header);for(int p=0;p<8;p++){full.append(player(p));for(int kind=1;kind<=3;kind++)for(int id=0;id<(kind==1?228:kind==2?44:61);id++)full.append("P\t").append(p).append('\t').append(kind).append('\t').append(id).append("\t10\t20\t1\t1\t0\t0\n");}
    check(ObserverStats159.parse(full.toString()).production.size()==ObserverStats159.MAX_PRODUCTION,"All eight players/production types do not fit");
    for(String bad:new String[]{"",header+player(0)+player(0),header+player(0)+units+units,header+units,header+player(0)+"P\t0\t4\t0\t1\t2\t0\t1\t0\t0",header+player(0)+"P\t0\t1\t228\t1\t2\t0\t1\t0\t0",header+player(0)+"P\t0\t1\t0\t1\t2\t1\t0\t0\t0",header+player(0)+"P\t0\t1\t0\t0\t0\t0\t0\t0\t0",header+player(0)+"bad", "1\t8\n", "-1\t0\n",header+player(0).replace("\t500\t","\t2147483648\t")})rejects(()->ObserverStats159.parse(bad),"Malformed snapshot accepted");
    char[] huge=new char[ObserverStats159.MAX_WIRE+1];Arrays.fill(huge,'x');rejects(()->ObserverStats159.parse(new String(huge)),"Unbounded snapshot accepted");
    try{snapshot.players.clear();throw new AssertionError("Mutable snapshot");}catch(UnsupportedOperationException expected){checks++;}
    check(MatchOutcome.scoreLabel159(4).equals("Match ended")&&MatchOutcome.scoreLabel159(1).equals("Victory!")&&MatchOutcome.scoreLabel159(2).equals("Defeat")&&MatchOutcome.scoreLabel159(3).equals("Draw"),"Score screen result label changed");
    check(MatchOutcome.label(4).equals("Match ended")&&MatchOutcome.sound(4).isEmpty(),"Observer incorrectly won or lost");
    check(MatchOutcome.label(1).equals("Victory")&&MatchOutcome.sound(1).equals("youwin")&&MatchOutcome.label(2).equals("Defeat")&&MatchOutcome.label(3).equals("Draw"),"Ordinary results changed");
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+"}");
  }
}
