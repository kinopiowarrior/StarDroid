package org.openbw.androidtest;

import java.nio.charset.StandardCharsets;
import java.util.*;

final class GameChat203Test {
  static void check(boolean ok,String label){if(!ok)throw new AssertionError(label);}
  static void spans(){
    String[] rows=new String[13];Arrays.fill(rows,"");
    rows[8]="Twin:\u0002 same text";
    rows[9]="T:win:\u0002 same text";
    rows[10]="Other:\u0007 own\u0006body";
    GameChat203.Line whisper=GameChat203.Line.player(3,"[Whisper] ","Mu\u0308😀r","body\u0006here");
    GameChat203 chat=new GameChat203(String.join("\n",Arrays.copyOf(rows,11)),rows,"00000000023",Collections.singletonList(whisper));
    check(chat.text.contains("[Whisper] Mü😀r: body here"),"normalize player input and remove user color commands");
    check(chat.text.contains("Other:\u0007 own body"),"retain canonical default body color only");
    for(int i=0;i<chat.text.length();i++){
      int expected=-1;
      for(Object[] pair:new Object[][]{{"T:win",1},{"Other",2},{"Mü😀r",3}}){
        String name=(String)pair[0];int from=chat.text.indexOf(name);
        if(i>=from&&i<from+name.length())expected=(int)pair[1];
      }
      check(chat.slotAt(i)==expected,"wrong glyph color at "+i);
    }
    check(!chat.needsColor(0)&&chat.needsColor(1)&&chat.needsColor(2)&&chat.needsColor(3),"color lookup for displayed slots only");
    GameChat203.Line unsafe=GameChat203.Line.player(-1,"","","Someone: text");
    GameChat203 legacy=new GameChat203("",null,"",Collections.singletonList(unsafe));
    check(legacy.text.equals("Someone: text")&&legacy.slotAt(0)==-1,"unknown attribution stays neutral");
  }
  static void transport()throws Exception{
    RoomMatchTest.Network net=new RoomMatchTest.Network(3,null,null);net.lobby();net.delay=false;
    net.games[2].say("lobby");net.until(()->net.games[1].chat.toString().contains("lobby"),100,"lobby delivery");
    for(RoomMatchTest.Engine engine:net.engines)check(engine.gameLines203.isEmpty(),"no lobby tint");
    net.start();
    int slot=net.games[0].slotOf(2);String name=net.games[0].names[slot];
    net.games[2].say("Public");
    net.until(()->net.engines[2].gameLines203.size()==1,100,"public sender echo");
    for(RoomMatchTest.Engine engine:net.engines)check(engine.gameLines203.equals(Collections.singletonList(slot+"||"+name+"|Public")),"host relay did not resolve sender seat");
    net.games[2].say("/w 1 Private");
    net.until(()->net.engines[0].gameLines203.size()==2,100,"private to host");
    check(net.engines[1].gameLines203.size()==1,"private message leaked to bystander");
    check(net.engines[0].gameLines203.get(1).equals(slot+"|[Whisper] |"+name+"|Private"),"whisper recipient saw wrong name");
    check(net.engines[2].gameLines203.get(1).equals(slot+"|[Whisper to Player 0] |"+name+"|Private"),"whisper sender saw wrong name");
    net.games[0].say("/r Reply");net.until(()->net.engines[2].gameLines203.size()==3,100,"reply");
    check(net.engines[2].gameLines203.get(2).equals(net.games[0].localSlot+"|[Whisper] |Player 0|Reply"),"reply sender slot");
    net.engines[1].nativeChatTest203=true;net.games[0].say("From host");
    net.until(()->net.engines[2].gameLines203.size()==4,100,"host chat");
    check(net.engines[1].gameLines203.size()==1,"native map chat duplicated into generic HUD");
    RoomMatchTest.Packet sample=null;
    net.games[0].say("epoch");for(RoomMatchTest.Packet p:net.queue)if(p.to==1&&RoomProtocol.read(p.data).type==RoomProtocol.CHAT)sample=p;
    check(sample!=null,"relay format");int epoch=RoomProtocol.read(sample.data).epoch;
    net.engines[1].nativeChatTest203=false;
    net.games[1].receive(0,RoomProtocol.pack(RoomProtocol.CHAT,epoch,0,0,"Player 2: legacy".getBytes(StandardCharsets.UTF_8)));
    check(net.engines[1].gameLines203.get(1).equals(slot+"||Player 2|legacy"),"unambiguous legacy text");
    net.games[1].names[net.games[1].localSlot]="Player 2";
    net.games[1].receive(0,RoomProtocol.pack(RoomProtocol.CHAT,epoch,0,0,"Player 2: legacy".getBytes(StandardCharsets.UTF_8)));
    check(net.engines[1].gameLines203.get(2).equals("-1|||Player 2: legacy"),"ambiguous legacy message incorrectly colored");
  }
  public static void main(String[] args)throws Exception{
    spans();transport();System.out.println("PASS sender spans, literal text, public chat, whisper privacy, legacy rooms and map chat deduplication");
  }
}
