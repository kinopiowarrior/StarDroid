package org.openbw.androidtest;

import java.util.Arrays;
import org.json.JSONObject;
import static org.openbw.androidtest.RoomMatchTest.check;

public class RoomObserver204Test {
  static RoomMatchTest.Network network(int players,int viewers)throws Exception{
    MatchSetup setup=new MatchSetup(true);
    setup.starts=8;
    Arrays.fill(setup.controllers,0);
    for(int i=0;i<players;++i)setup.controllers[i]=1;
    if(players<8)setup.controllers[7]=2;
    RoomMatchTest.Network n=new RoomMatchTest.Network(players+viewers,null,setup);
    n.games[0].allowObservers204(true);
    for(int i=players;i<players+viewers;++i)check(n.games[i].requestObserver204(true),"Request before joining");
    for(int i=1;i<players+viewers;++i)n.connect(i);
    n.until(()->{
      for(RoomMatch r:n.games)if(!r.ready)return false;
      for(RoomMatch r:n.games)if(viewers>0&&!r.observerRoster204().contains("Player "+(n.games.length-1)))return false;
      return true;
    },3000,"pre-game player and guest admission");
    // Deliver the end of the observer map transfer and its readiness to the host.
    for(int i=0;i<30;i++)n.step();
    return n;
  }
  static void rosterAndGame()throws Exception{
    RoomMatchTest.Network n=network(8,2);
    for(int i=0;i<10;++i){
      RoomMatch room=n.games[i];
      check(room.activeHumanPlayers204()==8&&room.joined()==8,"Everyone sees eight combatants");
      check(room.observing204()==(i>=8)&&room.observerRoster204().contains("Player 8"),"Role and independent roster");
      check(i<8||room.localSlot==-1,"Viewer has no native player slot");
    }
    n.games[8].say("watching");n.games[1].say("/w 1 a private lobby message");
    for(int i=0;i<50;++i)n.step();
    check(n.games[0].chat.toString().contains("Player 8: watching"),"Viewer can use lobby chat");
    check(!n.games[8].chat.toString().contains("private lobby message"),"Whisper did not reach a watcher");
    n.start();n.runFrames(90);
    n.games[8].say("observer spam");n.games[8].say("/w 1 observer spy");
    n.pause[8]=true;n.runFrames(40);
    check(!n.games[0].chat.toString().contains("observer spam")&&!n.games[0].chat.toString().contains("observer spy"),"Viewer cannot message combatants in game");
    check(n.engines[8].collect==0&&n.engines[9].collect==0&&!n.games[0].transportPaused203(),"Viewer sends no gameplay or pause");
    final byte[][] snapshot={null};n.games[0].save(bytes->snapshot[0]=bytes);n.until(()->snapshot[0]!=null,1000,"save");
    n.games[0].reload(n.map,"restored",true,n.setup,snapshot[0]);
    n.until(()->n.games[0].ready&&n.games[8].ready&&n.games[9].ready&&!n.games[9].playing,2000,"restore");
    for(int i=0;i<40;i++)n.step();n.start();n.runFrames(90);
    check(n.games[8].localSlot==-1&&n.games[8].activeHumanPlayers204()==8,"Host save restored without assigning observer");
    int epoch=0; // A viewer cannot submit player input in any epoch.
    n.games[0].receive(8,RoomProtocol.pack(RoomProtocol.INPUT,epoch,8,0,new byte[0]));
    n.online[8]=false;
    check(!n.games[0].closed&&n.games[0].slotOf(8)<0&&!n.games[0].observerRoster204().contains("Player 8"),"Rejected forged player input only from observer");
    n.runFrames(40);
    n.games[0].disconnected(9);n.online[9]=false;n.runFrames(40);
    check(n.games[0].activeHumanPlayers204()==8,"Leaving the observers does not remove a player");
  }
  static void admission()throws Exception{
    RoomMatchTest.Network full=network(2,4);
    check(!full.games[0].acceptingJoins204(),"All observer places and player slots filled");
    full.games[0].disconnected(2);full.online[2]=false;
    check(full.games[0].acceptingJoins204(),"Observer departure reopens advertising");

    RoomMatchTest.Network mixed=network(2,2);
    mixed.games[0].allowObservers204(false);
    mixed.online[2]=mixed.online[3]=false;
    for(int i=0;i<40;++i)mixed.step();
    check(!mixed.games[1].closed&&!mixed.games[1].observersAllowed204()&&mixed.games[1].observerRoster204().isEmpty(),"Disabling two observers preserves the player roster");

    RoomMatchTest.Network n=network(2,0);RoomMatch host=n.games[0];host.allowObservers204(false);
    host.connected(100,"Watcher");
    JSONObject hello=new JSONObject().put("name","Watcher").put("build",RoomProtocol.BUILD)
       .put("observerCapability204",true).put("observe204",true);
    host.receive(100,RoomProtocol.pack(RoomProtocol.HELLO,0,0,0,hello.toString().getBytes("UTF-8")));
    check(host.slotOf(100)<0&&host.observerRoster204().isEmpty(),"Disabled admission is fail closed");
    n.queue.removeIf(p->p.to==100);host.disconnected(100);
    check(!host.acceptingJoins204(),"Full players and no observer consent withdraw advertising");
    host.allowObservers204(true);check(host.acceptingJoins204(),"Full player roster still open to observers");n.start();
    check(!host.acceptingJoins204(),"Match in progress not advertised");
    host.connected(101,"Late");host.receive(101,RoomProtocol.pack(RoomProtocol.HELLO,0,0,0,hello.toString().getBytes("UTF-8")));
    check(host.slotOf(101)<0&&host.observerRoster204().isEmpty(),"No late joins");
  }
  static void compatibilityAndDepartures()throws Exception{
    RoomMatchTest.Network n=new RoomMatchTest.Network(2,null,null);
    n.connect(1);
    // A 1.9.22 guest advertises only the original HELLO fields.
    for(RoomMatchTest.Packet p:new java.util.ArrayList<>(n.queue))if(p.from==1){
      RoomProtocol.Message m=RoomProtocol.read(p.data);
      if(m.type!=RoomProtocol.HELLO)continue;
      JSONObject old=new JSONObject(new String(m.data,"UTF-8"));old.remove("observerCapability204");
      n.queue.remove(p);n.schedule(1,0,RoomProtocol.pack(m.type,m.epoch,m.number,m.hash,old.toString().getBytes("UTF-8")));
    }
    final RoomMatchTest.Network legacy=n;
    n.until(()->legacy.games[0].ready&&legacy.games[1].ready,2000,"legacy player admission");
    n.games[0].allowObservers204(true);
    for(RoomMatchTest.Packet p:n.queue)check(p.to!=1||RoomProtocol.read(p.data).type!=RoomProtocol.OBSERVERS204,"No new roster messages sent to legacy clients");
    n.start();n.runFrames(32);

    n=network(2,1);n.start();n.runFrames(16);
    check(n.games[2].activeHumanPlayers204()==2,"Two human combatants observed");
    n.games[0].disconnected(1);n.online[1]=false;n.runFrames(40);
    check(n.games[2].activeHumanPlayers204()==1&&n.games[0].activeHumanPlayers204()==1,"Disconnected human removed while observer and computer remain");
  }
  public static void main(String[] args)throws Exception{
    rosterAndGame();admission();compatibilityAndDepartures();
    RoomFeatures198Test.integratedLan(true,true);
    RoomFeatures198Test.pairedFullRoom204(true);
    System.out.println("PASS full eight-player room, two slotless observers, player privacy, read-only network role, pause isolation, host-save restore, departure, late join and encrypted live LAN observer");
  }
}
