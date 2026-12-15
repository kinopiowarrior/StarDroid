package org.openbw.androidtest;

import java.util.Arrays;
import java.util.Collections;

/** Exact provider targets, text limits and physical lobby rows without game data or a network. */
public final class ScrLobby202Test {
    private static int cases;
    private static void expect(boolean result,String detail){
        if(!result)throw new AssertionError(detail);
        cases++;
    }
    private static final int[] SLOTS={3,0,1,-1,-1,-1,-1,-1};
    private static final String[] NAMES={"Desktop PC","Android","Desktop",null,null,null,null,null};
    private static ScrLanPeer200.ChatSend send(boolean game,String text,int last) {
        return ScrLanPeer200.addressedChat(game,text,1,last,SLOTS,NAMES);
    }
    private static void packet(boolean game,String input,int reply,int target,int kind,String body) {
        ScrLanPeer200.ChatSend send=send(game,input,reply);
        expect(send!=null && send.target==target && send.packet[0]==kind &&
            body.equals(ScrLanPeer200.chatText(game,send.packet)),"Wrong recipient or payload for "+input);
    }
    private static void chat(){
        packet(false,"Lobby ✓",-1,-1,0x4c,"Lobby ✓");
        packet(true,"Game ✓",-1,-2,0,"Game ✓");
        packet(true,"/w desktop pc secret",2,0,1,"secret");
        packet(true,"/whisper 2 private",0,2,1,"private");
        packet(true,"/R reply",2,2,1,"reply");
        packet(true," /RePlY hello",0,0,1,"hello");
        for(String input:Arrays.asList("/w A test","/WHISPER 4 test"," /R confidential","/reply test","/w","/w\tDesktop PC secret"))
            expect(send(false,input,-1)==null,"A private command would leak to lobby "+input);
        for(String input:Arrays.asList("/w Missing test","/w 7 test","/w Android test","/w 1 test","/w Desktop PC","/r","/reply secret"))
            expect(send(true,input,-1)==null,"Unresolved address "+input);
        String[] duplicate=NAMES.clone();duplicate[2]=duplicate[0];
        expect(ScrLanPeer200.addressedChat(true,"/w Desktop PC test",1,-1,SLOTS,duplicate)==null,"Ambiguous names leaked");
        String limit=String.join("",Collections.nCopies(40,"é"));
        packet(true,"/w Desktop PC "+limit,-1,0,1,limit);
        expect(send(true,limit+"x",-1)==null,"Game byte limit");
        String lobby=String.join("",Collections.nCopies(119,"x"));
        packet(false,lobby,-1,-1,0x4c,lobby);
        expect(send(false,lobby+"x",-1)==null,"Lobby byte limit");
        expect(send(false,"x\nline",-1)==null && send(true,"\u0001",-1)==null,"Control characters");
        expect(ScrLanPeer200.chatText(true,new byte[]{0,0,65})==null,"Unterminated text");
        expect(ScrLanPeer200.chatText(false,new byte[]{0x4c,(byte)0xff,0})==null,"Invalid UTF-8");
        expect(ScrLanPeer200.chatText(true,new byte[]{2,0,65,0})==null,"Non-chat class 1 payload");
    }
    private static void lobby()throws Exception{
        ScrLanPeer200.RoomSetup room=new ScrLanPeer200.RoomSetup();
        byte[] settings=new byte[63];settings[0]=0x4a;settings[7]=6;settings[8]=6;settings[9]=6;
        room.message(true,settings);
        room.hostTurn(10,new byte[]{0x3e,0,0,2,2,1});
        room.hostTurn(10,new byte[]{0x3e,1,-1,6,7,1});
        room.hostTurn(11,new byte[]{0x3e,2,1,2,7,2});
        room.hostTurn(12,new byte[]{0x68,2,20});
        room.progress(1,47);
        ScrLanPeer200.LobbyView old=room.snapshot(1,-1,NAMES);
        expect(old.localPeer==1 && old.localSlot==2 && old.seats[0].host && old.seats[2].name.equals("Android"),"Physical roster mapping");
        expect(old.seats[1].peer==-1 && old.seats[1].type==6 && !old.seats[1].mapReady && old.seats[3].type==0,"Empty and open rows");
        expect(old.seats[2].color==20 && old.seats[2].team==2 && old.seats[2].race==7,"Race, color and team");
        expect(old.seats[0].mapReady && old.seats[2].downloadPercent==47 && !old.seats[2].mapReady,"Download in progress");
        expect(Arrays.equals(old.colorRequest(2,19),new byte[]{0x67,2,19}),"Guest requests retail color change");
        expect(old.colorRequest(0,19)==null && old.colorRequest(8,19)==null,"Guest owns only its assigned slot");
        expect(old.colorRequest(2,14)==null && old.colorRequest(2,23)==null && old.colorRequest(2,22)!=null,"Reserved and random colors");
        room.hostTurn(12,new byte[]{0x68,0,1});
        ScrLanPeer200.LobbyView occupied=room.snapshot(1,-1,NAMES);
        expect(occupied.colorRequest(2,1)==null && occupied.colorRequest(2,18)==null,"Host color and its similar colors unavailable");
        expect(occupied.seats[2].color==20,"Sending a request preserves the host's displayed color");
        room.hostTurn(12,new byte[]{0x68,2,19});
        expect(room.snapshot(1,-1,NAMES).seats[2].color==19,"Host confirmation updates displayed color");
        byte[] locked=new byte[154];locked[0]=0x69;locked[1+9+2]=1;locked[1+17+2]=19;
        room.hostTurn(12,locked);
        expect(room.snapshot(1,-1,NAMES).colorRequest(2,5)==null,"Host locked local color");
        locked[1+9+2]=0;room.hostTurn(12,locked);
        settings[1]=6;room.message(true,settings);
        expect(room.snapshot(1,-1,NAMES).colorRequest(2,6)==null,"Ice forbids white");
        expect(room.snapshot(1,3,NAMES).colorRequest(2,19)==null,"Countdown locks local color");
        room.progress(1,100);room.hostTurn(13,new byte[]{0x3e,2,1,2,1,2});room.hostTurn(14,new byte[]{0x3c});
        ScrLanPeer200.LobbyView now=room.snapshot(1,5,NAMES);
        expect(room.countdown && now.countdownSeconds==5 && now.seats[2].mapReady && now.seats[2].race==1,"Host updates");
        expect(old.seats[2].downloadPercent==47 && old.seats[2].race==7,"Snapshot mutated");
        room.left(1);
        ScrLanPeer200.LobbyView after=room.snapshot(1,4,NAMES);
        expect(after.localSlot==-1 && after.seats[2].type==6 && after.seats[2].peer==-1,"Departed lobby row");
        expect(ScrLanClient200.refusal(2).contains("slot") && ScrLanClient200.refusal(7).contains("version"),"Refusal reasons");
    }
    // Exercise the actual receive loop callbacks without depending on UDP
    // scheduling. Provider messages and roster turns use independent channels.
    private static java.lang.reflect.Field member(Class<?> type,String name)throws Exception{
        java.lang.reflect.Field field=type.getDeclaredField(name);
        field.setAccessible(true);
        return field;
    }
    private static void earlyChat(boolean hostFirst)throws Exception{
        java.util.ArrayList<String> lines=new java.util.ArrayList<>();
        ScrLanClient200.Listener listener=new ScrLanClient200.Listener(){
            public void status(String text){}
            public void ended(String text){}
            public byte[] localTurn(int update){return null;}
            public void lobby202(ScrLanPeer200.LobbyView view){if(view.localSlot>=0)lines.add("ready");}
            public void chat202(int peer,String name,String text){lines.add(peer+" "+text);}
        };
        ScrLanClient200 client=new ScrLanClient200(java.net.InetAddress.getByName("127.0.0.1"),6112,
                "Android",null,listener);
        org.openbw.androidtest.scrprovider.ProviderSession provider=
            new org.openbw.androidtest.scrprovider.ProviderSession((address,packet)->{},()->0);
        member(provider.getClass(),"localIdentifier").setInt(provider,1);
        member(client.getClass(),"provider").set(client,provider);
        ScrLanPeer200.RoomSetup room=(ScrLanPeer200.RoomSetup)member(client.getClass(),"room").get(client);
        java.lang.reflect.Method chat=client.getClass().getDeclaredMethod("receiveChat",int.class,byte[].class);
        java.lang.reflect.Method publish=client.getClass().getDeclaredMethod("publishLobby");
        chat.setAccessible(true);publish.setAccessible(true);
        byte[] settings=new byte[63];settings[0]=0x4a;settings[7]=6;settings[8]=6;
        room.message(true,settings);
        byte[] h={0x3e,0,0,2,2,1},g={0x3e,1,1,2,7,2};
        chat.invoke(client,0,new byte[]{0x4c,(byte)0xff,0});
        chat.invoke(client,7,ScrLanPeer200.chatPacket(false,"unknown"));
        chat.invoke(client,0,ScrLanPeer200.chatPacket(false,"first"));
        room.hostTurn(10,hostFirst?h:g);
        publish.invoke(client);
        chat.invoke(client,0,ScrLanPeer200.chatPacket(false,"second"));
        expect(!lines.contains("0 first")&&!lines.contains("0 second"),"Chat before both slots were ready");
        room.hostTurn(11,hostFirst?g:h);publish.invoke(client);
        room.rosterChanged=true;publish.invoke(client);
        chat.invoke(client,0,ScrLanPeer200.chatPacket(false,"third"));
        expect(lines.get(0).equals("ready"),"Message delivered before the lobby listener");
        lines.removeAll(Collections.singleton("ready"));
        expect(lines.equals(Arrays.asList("0 first","0 second","0 third")),"Early lobby chat lost, reordered or replayed "+lines);
        client.close();
    }
    public static void main(String[] args)throws Exception {
        chat();lobby();earlyChat(false);earlyChat(true);System.out.println("PASS "+cases+" lobby/room and private/public chat cases");
    }
}
