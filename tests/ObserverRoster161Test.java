package org.openbw.androidtest;

import java.util.Arrays;

public final class ObserverRoster161Test {
  static int checks,cases;
  static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  static int computers(MatchSetup s){int n=0;for(int c:s.controllers)if(c==2)n++;return n;}
  static void unique(MatchSetup s){boolean[] used=new boolean[12];for(int c:s.colors){check(!used[c],"Duplicate color after moving bot");used[c]=true;}}
  static void rows(MatchSetup s){boolean[] shown=new boolean[8];check(s.localRosterRows160()==Math.min(8,s.starts+1),"Observer row capacity");check(s.localRosterSlot160(0)==-1,"Observer is first row");for(int r=1;r<s.localRosterRows160();r++){int slot=s.localRosterSlot160(r);check(slot>=0&&slot<s.starts&&!shown[slot],"Duplicate or missing combat position");shown[slot]=true;}for(int i=0;i<s.starts;i++)check(shown[i]||s.controllers[i]==0,"Hidden active computer");}
  public static void main(String[] args)throws Exception{
    for(int starts=1;starts<=8;starts++)for(int mask=0;mask<(1<<(starts-1));mask++){
      cases++;MatchSetup s=new MatchSetup(false);Arrays.fill(s.controllers,0);s.controllers[0]=1;s.limit(starts);
      for(int i=1;i<starts;i++)s.controllers[i]=(mask&(1<<(i-1)))==0?0:2;
      for(int i=0;i<8;i++){s.races[i]=i%3;s.teams[i]=i+1;s.colors[i]=11-i;}
      int[] before=s.controllers.clone(),races=s.races.clone(),teams=s.teams.clone(),colors=s.colors.clone();int bots=computers(s);
      s.setLocalObserver159(true);check(s.localObserver159,"Observer role absent");
      check(computers(s)==Math.min(starts,Math.max(2,bots)),"Observer invented or removed extra bot");
      for(int i=1;i<starts;i++)if(before[i]==2)check(s.controllers[i]==2,"Existing bot closed entering observer");
      check(Arrays.equals(races,s.races)&&Arrays.equals(teams,s.teams)&&Arrays.equals(colors,s.colors),"Entering observer changed identities");
      check(computers(s)<8,"Observer roster exceeded eight participants");rows(s);unique(s);
      int[] observing=s.controllers.clone();s.setLocalObserver159(true);check(Arrays.equals(observing,s.controllers),"Repeated enable mutated roster");
      if(starts>=2){MatchSetup read=MatchSetup.read(s.json(),false);check(Arrays.equals(read.controllers,s.controllers)&&read.localObserver159,"Observer metadata round trip");}
      int wasBots=computers(s);boolean move=s.controllers[0]==2;int free=-1;for(int i=1;i<starts;i++)if(s.controllers[i]==0){free=i;break;}
      s.setLocalObserver159(false);check(!s.localObserver159&&s.controllers[0]==1,"Human role not restored");
      check(computers(s)==wasBots-(move&&free<0?1:0),"Leaving observer closed unnecessary computer");
      for(int i=1;i<starts;i++)if(observing[i]==2)check(s.controllers[i]==2,"Existing opponent closed returning human");
      if(move&&free>=0)check(s.controllers[free]==2&&s.races[free]==races[0]&&s.teams[free]==teams[0]&&s.colors[free]==colors[0],"Relocated bot lost identity");
      unique(s);MatchSetup restored=MatchSetup.read(s.json(),false);check(Arrays.equals(restored.controllers,s.controllers),"Player metadata round trip");
      int[] returned=s.controllers.clone();s.setLocalObserver159(false);check(Arrays.equals(returned,s.controllers),"Repeated disable mutated roster");
      // A second cycle must settle without filling every empty map position.
      s.setLocalObserver159(true);int count=computers(s);check(count==Math.min(starts,Math.max(2,wasBots-(move&&free<0?1:0))),"Role cycling accumulated bots");s.setLocalObserver159(false);
    }
    MatchSetup edited=new MatchSetup(false);edited.limit(4);edited.controllers[2]=2;edited.setLocalObserver159(true);
    check(edited.controllers[0]==0&&computers(edited)==2,"Two existing computers should not gain a third");
    edited.toggleLocalComputer160(1);edited.toggleLocalComputer160(3);edited.setLocalObserver159(false);
    check(edited.controllers[1]==0&&edited.controllers[2]==2&&edited.controllers[3]==2,"Explicit observer edits reverted");
    edited.setLocalObserver159(true);edited.limit(3);check(edited.controllers[0]==0&&edited.controllers[1]==0&&edited.controllers[2]==2,"Map resize invented computers");
    edited.prepareObserverLobby160();check(computers(edited)==1,"Preparation repaired user choices silently");
    MatchSetup team=new MatchSetup(false);team.teamGame=true;Arrays.fill(team.teams,2);team.setLocalObserver159(true);
    check(Arrays.equals(team.teams,new int[]{2,2,2,2,2,2,2,2}),"Observer silently changed teams");
    try{MatchSetup.read(team.json(),false);throw new AssertionError("Allied computers accepted");}catch(java.io.IOException expected){check(expected.getMessage().contains("opposing"),"Wrong team validation");}
    MatchSetup ums=new MatchSetup(false);ums.setMapSettings(new int[]{6,5,0,0,0,0,0,0},new int[]{2,1,0,0,0,0,0,0},new int[]{0,1,-1,-1,-1,-1,-1,-1},false,0);String authored=ums.json().toString();
    try{ums.setLocalObserver159(true);throw new AssertionError("UMS observer accepted");}catch(IllegalStateException expected){}
    check(ums.json().toString().equals(authored),"UMS authored rules changed");
    MatchSetup legacy=new MatchSetup(false);legacy.limit(8);legacy.localObserver159=true;Arrays.fill(legacy.controllers,2);
    MatchSetup load=MatchSetup.read(legacy.json(),false);check(computers(load)==8&&computers(load.copy())==8,"Legacy eight-AI save altered on read/copy");
    check(computers(MatchSetup.read(load.json(),false))==8,"Legacy eight-AI metadata altered");load.prepareObserverLobby160();check(computers(load)==7,"New lobby did not reserve eighth presentation row");rows(load);
    try{MatchSetup.read(legacy.json(),true);throw new AssertionError("Network observer accepted");}catch(java.io.IOException expected){}
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"controllerMasks\":"+cases+"}");
  }
}
