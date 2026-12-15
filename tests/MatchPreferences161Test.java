package org.openbw.androidtest;

import java.util.Arrays;
import org.json.JSONObject;

public final class MatchPreferences161Test {
  static int checks;
  static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  static MatchSetup applied(String encoded){MatchSetup s=new MatchSetup(false);MatchPreferences161.read(encoded).apply(s);return s;}
  public static void main(String[] args)throws Exception{
    for(int speed=0;speed<7;speed++)for(int difficulty=0;difficulty<4;difficulty++)for(int rotation=0;rotation<12;rotation++){
      MatchSetup s=new MatchSetup(false);s.speed=speed;s.difficulty=difficulty;for(int i=0;i<8;i++)s.colors[i]=(i+rotation)%12;
      MatchPreferences161 p=MatchPreferences161.read("");p.capture(s);String json=p.serialize();MatchSetup next=applied(json);
      check(next.speed==speed&&next.difficulty==difficulty&&Arrays.equals(next.colors,s.colors),"Choice round trip failed");
      JSONObject fields=new JSONObject(json);check(fields.length()==4&&!fields.has("controllers")&&!fields.has("races")&&!fields.has("teams")&&!fields.has("localObserver159"),"Preferences captured match state");
      MatchSetup ums=new MatchSetup(false);ums.useMapSettings=true;ums.speed=6;ums.difficulty=0;Arrays.fill(ums.colors,9);int[] controllers=ums.controllers.clone(),teams=ums.teams.clone(),races=ums.races.clone();p.apply(ums);
      check(ums.speed==speed&&ums.difficulty==0&&ums.colors[0]==9,"Preferences replaced UMS rules");
      check(Arrays.equals(controllers,ums.controllers)&&Arrays.equals(teams,ums.teams)&&Arrays.equals(races,ums.races),"Preferences replaced roster");
      ums.speed=4;p.capture(ums);next=applied(p.serialize());check(next.speed==4&&next.difficulty==difficulty&&Arrays.equals(next.colors,s.colors),"UMS capture erased custom defaults");
    }
    for(String invalid:new String[]{null,"","no json","[]","{\"version\":2}","{\"version\":\"1\"}","{\"version\":1.5}",new String(new char[2049]).replace('\0','x')}){MatchSetup s=applied(invalid);check(s.speed==6&&s.difficulty==2&&s.colors[7]==7,"Corrupt preference failed safe");}
    for(String invalid:new String[]{"-1","7","1.5","\"3\"","null","true","{}","[]"}){MatchSetup s=applied("{\"version\":1,\"speed\":"+invalid+",\"difficulty\":1,\"colors\":[11,10,9,8,7,6,5,4]}");check(s.speed==6&&s.difficulty==1&&s.colors[0]==11,"Bad speed contaminated other choices");}
    for(String invalid:new String[]{"-1","4","1.5","\"3\"","null","false","{}","[]"}){MatchSetup s=applied("{\"version\":1,\"difficulty\":"+invalid+",\"speed\":1}");check(s.speed==1&&s.difficulty==2,"Bad difficulty contaminated speed");}
    for(String invalid:new String[]{"[]","[0,1,2,3,4,5,6,6]","[0,1,2,3,4,5,6,12]","[0,1,2,3,4,5,6,-1]","[0,1,2,3,4,5,6,2.5]","[0,1,2,3,4,5,6,\"7\"]","{}","null"}){MatchSetup s=applied("{\"version\":1,\"speed\":2,\"difficulty\":3,\"colors\":"+invalid+"}");check(s.speed==2&&s.difficulty==3&&Arrays.equals(s.colors,new int[]{0,1,2,3,4,5,6,7}),"Bad colors contaminated or partially applied");}
    MatchPreferences161 p=MatchPreferences161.read("");MatchSetup bad=new MatchSetup(false);bad.speed=-100;bad.difficulty=42;Arrays.fill(bad.colors,0);p.capture(bad);p.rememberSpeed(7);MatchSetup next=applied(p.serialize());check(next.speed==6&&next.difficulty==2&&next.colors[7]==7,"Invalid capture accepted");
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+"}");
  }
}
