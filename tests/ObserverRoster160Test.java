package org.openbw.androidtest;
import java.util.*;import org.json.*;
public final class ObserverRoster160Test {
 static int checks;static void check(boolean yes,String why){checks++;if(!yes)throw new AssertionError(why);}
 static int active(MatchSetup s){int n=0;for(int c:s.controllers)if(c!=0)n++;return n;}
 static void roster(MatchSetup s){check(s.localRosterRows160()<=8,"More than eight rows");Set<Integer>seen=new HashSet<>();for(int row=0;row<s.localRosterRows160();row++){int slot=s.localRosterSlot160(row);if(s.localObserver159&&row==0){check(slot==-1,"Observer not first");continue;}check(slot>=0&&slot<s.starts&&seen.add(slot),"Invalid or duplicate engine slot mapping");}for(int i=0;i<s.starts;i++)if(s.controllers[i]!=0)check(seen.contains(i),"Active combatant hidden");}
 static void invalid(MatchSetup s)throws Exception{try{MatchSetup.read(s.json(),false);throw new AssertionError("Invalid observer started");}catch(java.io.IOException expected){checks++;}}
 public static void main(String[]args)throws Exception{
  for(int starts:new int[]{2,4,8})for(int mask=0;mask<(1<<(starts-1));mask++){
   MatchSetup s=new MatchSetup(false);s.limit(starts);for(int i=1;i<starts;i++)s.controllers[i]=(mask&(1<<(i-1)))!=0?2:0;
   for(int i=0;i<8;i++){s.races[i]=i%3;s.teams[i]=i+1;s.colors[i]=i;}
   int[]before=s.controllers.clone(),races=s.races.clone(),teams=s.teams.clone(),colors=s.colors.clone();
   for(int repeat=0;repeat<3;repeat++){
    s.setLocalObserver159(true);roster(s);check(s.firstHumanSlot()==-1&&active(s)<=Math.min(starts,7),"Observer retained human or exceeds cap");
    for(int i=1;i<starts;i++)if(before[i]==2)check(s.controllers[i]==2,"Existing opponent displaced");
    s.prepareObserverLobby160();roster(s);check(Arrays.equals(races,s.races)&&Arrays.equals(teams,s.teams)&&Arrays.equals(colors,s.colors),"Combat identity changed");
    if(starts>=2)check(s.hasOpponents(),"Selection did not provide AIvAI");
    s.setLocalObserver159(false);check(Arrays.equals(before,s.controllers),"Toggle back changed opponents");roster(s);
   }
  }
  MatchSetup full=new MatchSetup(false);full.limit(8);Arrays.fill(full.controllers,2);full.controllers[0]=1;full.teamGame=true;full.setLocalObserver159(true);check(full.controllers[0]==0&&full.localRosterSlot160(1)==1&&active(full)==7,"Full map did not preserve opponents1–7");invalid(full);full.teams[1]=1;check(MatchSetup.read(full.json(),false).hasOpponents(),"Team editing cannot start valid observer");
  full.limit(4);roster(full);check(full.controllers[0]==2&&full.localRosterRows160()==5,"Smaller map lost former local AI");full.limit(8);roster(full);check(full.localRosterRows160()==8&&active(full)==4,"Larger map invented computers");
  MatchSetup sparse=new MatchSetup(false);sparse.limit(8);sparse.controllers[2]=0;sparse.setLocalObserver159(true);check(sparse.localRosterSlot160(1)==0&&sparse.controllers[0]==2,"Closed row not reused");sparse.toggleLocalComputer160(2);check(sparse.controllers[2]==0,"Reserved row interactive");for(int row=1;row<sparse.localRosterRows160();row++){int slot=sparse.localRosterSlot160(row);if(sparse.controllers[slot]==0)sparse.toggleLocalComputer160(slot);}check(active(sparse)==7,"Opening visible rows exceeded cap");
  sparse.setLocalObserver159(false);check(sparse.controllers[0]==1&&sparse.controllers[2]==0,"Leaving observer changed reserved closed slot");
  MatchSetup legacy=new MatchSetup(false);legacy.limit(8);legacy.setLocalObserver159(true);Arrays.fill(legacy.controllers,2);String saved=legacy.json().toString();MatchSetup restored=MatchSetup.read(new JSONObject(saved),false);check(active(restored)==8&&restored.json().toString().equals(saved),"Legacy eight-AI save mutated");check(Arrays.equals(restored.copy().controllers,restored.controllers),"Copy mutated legacy save");restored.prepareObserverLobby160();check(active(restored)==7,"New lobby did not cap legacy configuration");
  MatchSetup single=new MatchSetup(false);single.limit(1);single.setLocalObserver159(true);invalid(single);
  System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+"}");
 }
}
