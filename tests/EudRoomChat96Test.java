package org.openbw.androidtest;

/** Chat reaches canonical input only on the sending device during UMS play. */
public final class EudRoomChat96Test {
  static int checks;
  static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  public static void main(String[] args)throws Exception {
    RoomMatchTest.Network net=new RoomMatchTest.Network(3,null,null);net.lobby();
    net.games[1].say("lobby message");net.until(()->net.games[0].chat.toString().contains("lobby message"),500,"lobby chat");
    for(RoomMatchTest.Engine engine:net.engines)check(engine.mapChat.isEmpty(),"Lobby chat entered simulation");
    net.start();net.games[1].say("ordinary game");net.until(()->net.games[0].chat.toString().contains("ordinary game"),500,"ordinary chat");
    for(RoomMatchTest.Engine engine:net.engines)check(engine.mapChat.isEmpty(),"Non-UMS chat entered EUD input");
    // This test isolates the room's routing contract; native map and command
    // semantics are exercised by native_eud_chat96 on real EUD fixtures.
    for(RoomMatch game:net.games){game.setup.useMapSettings=true;game.setup.heroMode=false;game.setup.teamGame=false;}
    net.games[1].say("  training 한글\ncommand  ");
    check(net.engines[1].mapChat.size()==1,"Sender did not enqueue exactly once");
    check(net.engines[1].mapChat.get(0).equals("training 한글 command"),"Simulation and room chat sanitize differently");
    net.until(()->net.games[0].chat.toString().contains("training 한글 command"),500,"UMS chat");
    for(int i:new int[]{0,2})check(net.engines[i].mapChat.isEmpty(),"Relayed chat duplicated simulation input");
    net.games[0].say("host command");
    check(net.engines[0].mapChat.size()==1,"Host did not enqueue once");
    net.until(()->net.games[2].chat.toString().contains("host command"),500,"host chat");
    check(net.engines[1].mapChat.size()==1&&net.engines[2].mapChat.isEmpty(),"Host relay entered recipient input");
    net.games[1].say(" \n\t ");check(net.engines[1].mapChat.size()==1,"Empty chat queued");
    net.games[1].closed=true;net.games[1].say("after close");check(net.engines[1].mapChat.size()==1,"Closed room queued chat");
    System.out.println("PASS EudRoomChat96Test "+checks+" checks: local-only framed UMS chat, UTF-8, unchanged room relay");
  }
}
