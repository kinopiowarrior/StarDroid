package org.openbw.androidtest;

import java.io.IOException;
import java.util.Arrays;
import org.json.JSONObject;

/** Scenario player identities survive local setup, wire configuration and saves. */
public final class UmsSetup89Test {
  static int checks;
  interface Throwing {void run() throws Exception;}
  static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  static void denied(Throwing action,String message)throws Exception {
    try{action.run();throw new AssertionError(message);}catch(IOException expected){checks++;}
  }
  static MatchSetup scenario(boolean multiplayer)throws Exception {
    int[] owners=new int[12],races=new int[12],forces=new int[8];
    Arrays.fill(races,7);
    // Deliberately leave P1 empty: the human positions are P2 and P7.
    owners[1]=6;races[1]=2;owners[6]=2;races[6]=5;
    owners[4]=5;races[4]=0;owners[7]=3;races[7]=1;
    Arrays.fill(forces,1);
    MatchSetup setup=new MatchSetup(multiplayer);
    setup.setMapSettings(owners,races,forces,multiplayer,-1);
    return setup;
  }
  static JSONObject json(MatchSetup setup)throws Exception{return new JSONObject(setup.json().toString());}
  public static void main(String[] args)throws Exception {
    MatchSetup solo=scenario(false);
    check(solo.useMapSettings&&solo.mode().equals("Use Map Settings"),"explicit scenario mode");
    check(solo.starts==8&&solo.firstHumanSlot()==1,"P2 stays P2 rather than becoming P1");
    check(solo.controllers[0]==0&&solo.controllers[1]==1&&solo.controllers[4]==2&&solo.controllers[6]==0&&solo.controllers[7]==0,"scenario owner roles preserved");
    check(solo.humanSlots()==2&&!solo.humanSlot(0)&&solo.humanSlot(6),"available scenario human positions");
    check(!solo.raceSelectable(1)&&solo.raceSelectable(6)&&!solo.raceSelectable(4),"fixed and user-selectable race locks");
    solo.selectSoloSlot(6);check(solo.firstHumanSlot()==6&&solo.controllers[1]==0,"single player can choose P7");
    solo.selectSoloSlot(4);check(solo.firstHumanSlot()==6&&solo.controllers[4]==2,"cannot take a scripted computer slot");
    solo.limit(2);check(solo.starts==8&&solo.controllers[6]==1,"melee start-location count cannot truncate UMS slots");
    MatchSetup restored=MatchSetup.read(json(solo),false);
    check(restored.firstHumanSlot()==6&&restored.useMapSettings&&restored.controllers[4]==2,"single-player save settings round trip");
    check(Arrays.equals(restored.mapOwners,solo.mapOwners)&&Arrays.equals(restored.mapRaces,solo.mapRaces)&&Arrays.equals(restored.mapForces,solo.mapForces),"map constraints serialize completely");
    MatchSetup copy=solo.copy();copy.mapOwners[0]=6;copy.races[6]=2;
    check(solo.mapOwners[0]==0&&solo.races[6]!=copy.races[6],"copy does not alias setup arrays");
    solo.checkMapSettings(solo.mapOwners.clone(),solo.mapRaces.clone(),solo.mapForces.clone());checks++;
    int[] otherOwners=solo.mapOwners.clone();otherOwners[1]=5;
    denied(()->solo.checkMapSettings(otherOwners,solo.mapRaces,solo.mapForces),"settings for another map accepted");
    JSONObject bad=json(solo);bad.getJSONArray("races").put(1,1);
    final JSONObject changedRace=bad;denied(()->MatchSetup.read(changedRace,false),"fixed scenario race overwritten");
    bad=json(solo);bad.getJSONArray("controllers").put(4,0);
    final JSONObject closedComputer=bad;denied(()->MatchSetup.read(closedComputer,false),"scripted computer closed");
    bad=json(solo);bad.getJSONArray("controllers").put(1,2);
    final JSONObject botHuman=bad;denied(()->MatchSetup.read(botHuman,false),"human scenario position replaced by melee AI");
    bad=json(solo);bad.getJSONArray("controllers").put(1,1);
    final JSONObject twoSoloHumans=bad;denied(()->MatchSetup.read(twoSoloHumans,false),"two local human players accepted");
    bad=json(solo);bad.getJSONArray("teams").put(1,3);
    final JSONObject forceChanged=bad;denied(()->MatchSetup.read(forceChanged,false),"force changed by melee team settings");
    for(String flag:new String[]{"heroMode","teamGame","ffa"}) {
      final JSONObject conflict=json(solo).put(flag,true);
      denied(()->MatchSetup.read(conflict,false),"conflicting UMS mode accepted: "+flag);
    }
    final JSONObject shortened=json(solo).put("starts",2);denied(()->MatchSetup.read(shortened,false),"noncontiguous slots truncated by configuration");
    final JSONObject badOwners=json(solo);badOwners.getJSONArray("mapOwners").put(0,255);
    denied(()->MatchSetup.read(badOwners,false),"invalid owner bytes accepted");
    denied(()->new MatchSetup(false).setMapSettings(new int[8],new int[8],new int[8],false,0),"map without a human accepted");
    MatchSetup random=scenario(true);int[] raw=random.mapRaces.clone();raw[6]=6;
    random.setMapSettings(random.mapOwners.clone(),raw,random.mapForces.clone(),true,-1);
    int resolved=random.races[6];check(resolved>=0&&resolved<=2&&!random.raceSelectable(6)&&random.raceLabel(6).equals("Random"),"random scenario race is resolved and locked");
    for(int i=0;i<20;i++)check(MatchSetup.read(json(random),true).races[6]==resolved,"random race rerolled during network serialization");
    MatchSetup melee=new MatchSetup(false);JSONObject legacy=json(melee);legacy.remove("ums");
    check(!MatchSetup.read(legacy,false).useMapSettings,"legacy melee saves remain readable");
    for(int i=0;i<3;i++)melee.cycleMode();
    check(melee.mode().equals("Melee")&&!melee.useMapSettings,"legacy mode cycling never creates a scenario without map metadata");
    solo.cycleMode();check(solo.useMapSettings&&solo.firstHumanSlot()==6,"generic mode cycling cannot discard scenario player constraints");
    MatchSetup noForce=scenario(false);int[] forceSlots=noForce.mapForces.clone();forceSlots[6]=-1;
    noForce.setMapSettings(noForce.mapOwners.clone(),noForce.mapRaces.clone(),forceSlots,false,6);
    check(MatchSetup.read(json(noForce),false).mapForces[6]==-1,"protected map player without a valid force remains selectable");

    MatchSetup network=scenario(true);
    RoomMatchTest.Network net=new RoomMatchTest.Network(2,null,network);net.lobby();
    check(net.games[0].localSlot==1&&net.games[1].localSlot==6,"network peers use the map's P2/P7 positions");
    check(net.games[0].ready&&net.games[1].ready&&network.hasOpponents(),"cooperative map starts without opposing team requirement");
    int[] originalRace=net.games[0].setup.races.clone(),originalForce=net.games[0].setup.teams.clone();
    net.games[0].changeRace(1);check(net.games[0].setup.races[1]==2,"host cannot change a fixed map race");
    net.games[0].setSlot(4,0);check(net.games[0].setup.controllers[4]==2,"host cannot close the map computer");
    net.games[0].move(1,4);check(net.games[0].localSlot==1,"host cannot occupy the map computer");
    net.games[0].move(1,6);net.until(()->net.games[0].ready&&net.games[1].localSlot==1,4000,"UMS slot swap");
    check(net.games[0].localSlot==6&&net.games[1].localSlot==1,"occupants move between scenario human slots");
    check(Arrays.equals(net.games[0].setup.races,originalRace)&&Arrays.equals(net.games[0].setup.teams,originalForce),"map race/force identity stays with the scenario position");
    net.games[1].changeRace(1);for(int i=0;i<20;i++)net.step();
    check(net.games[0].setup.races[1]==2&&!net.games[0].closed,"guest UI respects fixed race without disconnecting");
    net.games[0].changeRace(6);net.until(()->net.games[0].ready&&net.games[1].setup.races[6]==(originalRace[6]+1)%3,4000,"selectable map race broadcast");
    net.start();net.runFrames(220);
    final byte[][] saved={null};net.games[0].save(bytes->saved[0]=bytes);
    net.until(()->saved[0]!=null,3000,"UMS synchronized save");
    MatchSetup savedSetup=net.games[0].savedSetup();
    check(savedSetup.useMapSettings&&savedSetup.controllers[4]==2,"network save retains scenario mode and computers");
    RoomMatchTest.Network loaded=new RoomMatchTest.Network(2,saved[0],savedSetup);loaded.lobby();loaded.start();loaded.runFrames(150);
    check(loaded.games[0].localSlot==6&&loaded.games[1].localSlot==1,"UMS network restore preserves moved host position");
    check(Arrays.equals(loaded.games[0].setup.mapOwners,network.mapOwners),"restored map owner constraints preserved");

    RoomMatchTest.Network oldPeer=new RoomMatchTest.Network(2,null,network);
    oldPeer.games[0].connected(1,"Old version");
    byte[] hello=("{\"build\":"+(RoomProtocol.BUILD-1)+",\"name\":\"Old version\"}").getBytes("UTF-8");
    oldPeer.games[0].receive(1,RoomProtocol.pack(RoomProtocol.HELLO,0,0,0,hello));
    check(oldPeer.games[0].closed&&oldPeer.games[0].status.contains("same StarDroid version"),"incompatible simulation payload rejected");
    System.out.println("PASS "+checks+" UMS setup checks; "+RoomMatchTest.checks+" deterministic lobby/save/network checks");
  }
}
