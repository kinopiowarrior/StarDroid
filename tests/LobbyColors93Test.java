package org.openbw.androidtest;
import java.util.*;import java.io.*;import java.lang.reflect.*;import org.json.*;
/** Exercises production setup/protocol/room code with ordered, delayed multi-peer links. */
public final class LobbyColors93Test {
 static int checks;static void check(boolean b,String s){checks++;if(!b)throw new AssertionError(s);}
 static void same(RoomMatchTest.Network n)throws Exception{for(RoomMatch game:n.games)check(Arrays.equals(game.setup.colors,n.games[0].setup.colors),"Colors differ across peers");}
 static int epoch(RoomMatch game)throws Exception{Field f=RoomMatch.class.getDeclaredField("epoch");f.setAccessible(true);return f.getInt(game);}
 static void invalid(JSONObject j)throws Exception{try{MatchSetup.read(j,true);throw new AssertionError("Invalid colors accepted");}catch(IOException expected){checks++;}}
 public static void main(String[] args)throws Exception {
  MatchSetup s=new MatchSetup(false);for(int i=0;i<8;i++)check(s.colors[i]==i,"Default palette changed");
  check(!s.setColor(0,1)&&s.colors[0]==0,"Occupied color stolen");check(!s.setColor(0,-1)&&!s.setColor(0,12),"Palette bounds accepted");
  check(s.setColor(0,2)&&s.colors[2]==0,"Closed slot color not exchanged");s.controllers[2]=2;check(!s.setColor(0,0),"Reopened slot duplicated");
  check(s.setColor(0,11),"Last valid color unavailable");MatchSetup copy=s.copy();check(Arrays.equals(s.colors,copy.colors),"Copy lost colors");copy.colors[0]=10;check(s.colors[0]==11,"Copy aliases palette");
  check(Arrays.equals(s.colors,MatchSetup.read(s.json(),false).colors),"Save/settings JSON lost colors");JSONObject legacy=s.json();legacy.remove("colors");for(int i=0;i<8;i++)check(MatchSetup.read(legacy,false).colors[i]==i,"Old save default colors changed");
  JSONObject bad=s.json();bad.put("colors",new JSONArray(new int[]{0,0,2,3,4,5,6,7}));invalid(bad);bad.put("colors",new JSONArray(new int[]{0,1,2,3,4,5,6,12}));invalid(bad);bad.put("colors",new JSONArray(new int[]{0,1}));invalid(bad);
  MatchSetup ums=new MatchSetup(true);ums.setMapSettings(new int[]{6,6,5,0,0,0,0,0},new int[]{5,5,1,0,0,0,0,0},new int[]{0,1,2,0,0,0,0,0},true,0);check(!ums.setColor(0,11)&&!ums.json().has("colors"),"UMS color override allowed");JSONObject uj=ums.json();uj.put("colors",new JSONArray(new int[]{11,11}));check(MatchSetup.read(uj,true).colors[0]==0,"UMS parsed external colors");
  for(int count=2;count<=8;count++){
   RoomMatchTest.Network n=new RoomMatchTest.Network(count,null,null);n.lobby();int guest=n.games[1].localSlot;int original=n.games[0].setup.colors[guest];
   n.games[1].changeColor(guest,11);n.until(()->n.games[0].ready&&n.games[1].setup.colors[guest]==11,4000,"Guest color broadcast");same(n);
   int[] before=n.games[0].setup.colors.clone();n.games[1].changeColor(0,10);n.games[0].changeColor(0,11);for(int k=0;k<30;k++)n.step();check(Arrays.equals(before,n.games[0].setup.colors),"Ownership/duplicate guard failed");
   n.games[0].changeColor(0,10);n.until(()->n.games[0].ready&&n.games[1].setup.colors[0]==10,4000,"Host color broadcast");same(n);
   int destination=count<8?6:count-1;n.games[0].move(0,destination);n.until(()->n.games[0].ready&&n.games[1].setup.colors[destination]==10,4000,"Moved color broadcast");same(n);check(n.games[0].setup.colors[destination]==10,"Player lost color moving slots");
   int[] colors=n.games[0].setup.colors.clone();n.games[0].start();n.games[0].changeColor(destination,9);n.games[1].changeColor(guest,9);check(Arrays.equals(colors,n.games[0].setup.colors),"Countdown allowed colors");n.until(()->n.games[0].playing,1500,"Countdown");n.games[0].changeColor(destination,9);check(Arrays.equals(colors,n.games[0].setup.colors),"Playing allowed colors");n.runFrames(24);
   final byte[][] saved={null};n.games[0].save(b->saved[0]=b);n.until(()->saved[0]!=null,3000,"Color save");MatchSetup stored=n.games[0].savedSetup();check(Arrays.equals(colors,MatchSetup.read(stored.json(),true).colors),"Saved metadata lost colors");
   RoomMatchTest.Network restore=new RoomMatchTest.Network(count,saved[0],stored);restore.lobby();same(restore);restore.games[0].changeColor(restore.games[0].localSlot,9);check(Arrays.equals(colors,restore.games[0].setup.colors),"Saved lobby allowed colors");restore.start();restore.runFrames(24);
  }
  RoomMatchTest.Network concurrent=new RoomMatchTest.Network(3,null,null);concurrent.lobby();concurrent.games[1].changeColor(concurrent.games[1].localSlot,11);concurrent.games[2].changeColor(concurrent.games[2].localSlot,11);concurrent.until(()->concurrent.games[0].ready&&(concurrent.games[0].setup.colors[1]==11||concurrent.games[0].setup.colors[2]==11),4000,"Concurrent colors");same(concurrent);int winners=0;for(int color:concurrent.games[0].setup.colors)if(color==11)winners++;check(winners==1&&concurrent.games[0].ready,"Concurrent color requests stole/duplicated color");
  RoomMatchTest.Network badPeer=new RoomMatchTest.Network(2,null,null);badPeer.lobby();badPeer.games[0].receive(1,RoomProtocol.pack(RoomProtocol.COLOR,epoch(badPeer.games[0]),0,11,new byte[0]));check(badPeer.games[0].closed,"Forged other-slot choice accepted");
  RoomMatchTest.Network stale=new RoomMatchTest.Network(2,null,null);stale.lobby();stale.games[0].receive(1,RoomProtocol.pack(RoomProtocol.COLOR,epoch(stale.games[0])-1,1,11,new byte[0]));check(!stale.games[0].closed&&stale.games[0].setup.colors[1]==1,"Stale revision changed color");
  RoomMatchTest.Network u=new RoomMatchTest.Network(2,null,ums);u.lobby();u.games[1].changeColor(u.games[1].localSlot,11);check(u.games[1].setup.colors[u.games[1].localSlot]!=11,"UMS guest color changed");
  System.out.println("PASS "+checks+" lobby color checks: 2–8 peers, host/guest ownership, unique palette, slot moves, simultaneous requests, stale/forged packets, JSON/copy/save/reload, countdown/play/resume locks, UMS preservation.");
 }
}
