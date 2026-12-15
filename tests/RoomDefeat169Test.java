package org.openbw.androidtest;
import java.util.Arrays;

/** Defeat changes local presentation, not transport participation. */
public final class RoomDefeat169Test {
 static void check(boolean value,String message){RoomMatchTest.check(value,message);}
 static RoomMatchTest.Network match()throws Exception{
  MatchSetup setup=new MatchSetup(true);setup.starts=3;Arrays.fill(setup.controllers,0);
  setup.controllers[0]=setup.controllers[1]=1;setup.controllers[2]=2;
  setup.races[0]=setup.races[1]=1;setup.races[2]=2;setup.freeForAll=true;
  RoomMatchTest.Network n=new RoomMatchTest.Network(2,null,setup);n.lobby();n.start();n.runFrames(64);return n;
 }
 static void defeat(int which)throws Exception{
  RoomMatchTest.Network n=match();int other=1-which;
  n.pause[which]=true;for(int i=0;i<80;i++)n.step();int paused=n.engines[0].frame;
  for(int i=0;i<40;i++)n.step();check(n.engines[0].frame==paused,"Defeat fixture did not pause");
  n.games[which].finish();int commands=n.engines[which].collect;
  n.runFrames(180);check(n.engines[which].collect==commands,"Eliminated peer kept collecting orders");
  check(n.engines[other].collect>commands,"Live peer stopped collecting orders");
  check(n.games[0].setup.controllers[2]==2,"Computer was removed on local defeat");
  check(n.games[which].finished()&&!n.games[other].finished(),"Defeat propagated as the other player's finish");
  n.games[which].finish();n.runFrames(48);check(n.engines[which].collect==commands,"Repeated defeat restarted input");
  // Both humans can be out while computer sides still fight; finishing every
  // human must not silently stop their deterministic simulation transport.
  n.games[other].finish();n.pause[other]=true;n.runFrames(96);
  check(n.games[0].playing&&n.games[1].playing,"Finished viewers stopped simulation transport");
  n.compare();
 }
 static void disconnect()throws Exception{
  RoomMatchTest.Network n=match();n.games[1].finish();n.runFrames(32);
  n.games[0].disconnected(1);n.online[1]=false;n.runFrames(96);
  check(!n.games[0].closed&&n.games[0].playing,"Defeated guest departure ended host/computer match");
 }
 static void hostLoss()throws Exception{
  RoomMatchTest.Network n=match();n.games[1].finish();n.runFrames(32);
  n.games[1].disconnected(0);n.online[0]=false;
  check(n.games[1].closed&&n.engines[1].stopped.contains("Host disconnected"),"Defeated guest ignored host loss");
 }
 public static void main(String[] args)throws Exception{
  defeat(0);defeat(1);disconnect();hostLoss();
  System.out.println("RESULT {\"passed\":true,\"checks\":"+RoomMatchTest.checks+",\"roles\":[\"host\",\"guest\"],\"physicalRadioTested\":false}");
 }
}
