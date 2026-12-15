import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.*;
import org.fogofwarlabs.sc4j.scr.data.format.replay.*;
import org.fogofwarlabs.sc4j.scr.game.unit.Unit;
import org.fogofwarlabs.sc4j.scr.game.replay.ReplayRuntime;
import org.fogofwarlabs.sc4j.scr.game.session.LiveGame;
import org.fogofwarlabs.sc4j.scr.game.session.SyncChecksumUtils;
import org.fogofwarlabs.sc4j.scr.net.lan.LanClient;
import org.fogofwarlabs.sc4j.scr.net.lan.LanLobby;
import org.fogofwarlabs.sc4j.scr.net.provider.ProviderPacket;
import org.fogofwarlabs.sc4j.scr.net.provider.ProviderSession;

/** Stock SC4J-SCR lobby, game, state and real UDP provider, run in a separate process. */
public final class GameplayHost202 implements UpstreamRoomHost201.Scenario {
    private final String scenario;
    private long allReady;
    private final Set<Integer> greeted=new HashSet<>();
    private final Set<String> lobbyLines=new HashSet<>(), gameLines=new HashSet<>();
    private boolean whisperSent, privateBarrier, rallySubmitted, rallyConfirmed, acknowledged,finished, lobbySent, hostRequested, resumeRequested, inPause, guestWasPresent;
    private int pauses, resumes, startSequence, startFrame, firstDeparture=-1, firstThree=-1;
    private String snapshot;
    private final List<Integer> guestRaces=new ArrayList<>();
    private long countdownStart=-1;
    private int countdownSeen=-1;
    private boolean hostRaceRequested,hostRaceConfirmed;
    private void observeLobby(LanLobby lobby,int slot){
        if(slot>=0){
            int race=lobby.getRecord(slot).getRace();
            if(guestRaces.isEmpty() || guestRaces.get(guestRaces.size()-1)!=race){
                guestRaces.add(race);
                System.out.printf("DESKTOP_GUEST_RACE slot=%d race=%d%n",slot,race);
            }
        }
        if(lobby.getState()>=LanLobby.STATE_COUNTDOWN){
            long time=System.nanoTime();
            if(countdownStart<0)countdownStart=time;
            long elapsed=(time-countdownStart)/1_000_000L;
            int seconds=Math.max(0,5-(int)(elapsed/1000));
            if(seconds!=countdownSeen){
                countdownSeen=seconds;
                System.out.printf("DESKTOP_COUNTDOWN remaining=%d elapsedMs=%d%n",seconds,elapsed);
            }
        }
    }
    GameplayHost202(String scenario){this.scenario=scenario;}
    private static void check(boolean ok,String reason){if(!ok)throw new AssertionError(reason);}
    private void done(String message){System.out.println("PASS_DESKTOP "+message); finished=true;}
    public boolean finished(){return finished;}
    public long minimumTimeoutSeconds(){return scenario.equals("ui")?720:110;}
    public boolean checkEconomy(){return !scenario.equals("device-play");}
    private static boolean signal(String name){
        String root=System.getProperty("stardroid.uiSignals");
        return root!=null && Files.isRegularFile(Path.of(root).resolve(name));
    }
    public boolean lobby(LanClient client,int slot,boolean ready) {
        LanLobby lobby=client.getLobby();
        if(scenario.equals("ui") || scenario.equals("race-countdown"))observeLobby(lobby,slot);
        if((scenario.equals("ui") || scenario.equals("race-countdown")) && lobby.getPlayerSlot(0)>=0){
            int hostSlot=lobby.getPlayerSlot(0);
            if(!hostRaceRequested){
                lobby.changeRace(6);
                hostRaceRequested=true;
            } else if(!hostRaceConfirmed && lobby.getRecord(hostSlot).getRace()==6){
                hostRaceConfirmed=true;
                System.out.printf("DESKTOP_HOST_RACE slot=%d race=6%n",hostSlot);
            }
        }
        for(var line=lobby.pollChat();line!=null;line=lobby.pollChat()) {
            System.out.printf("DESKTOP_LOBBY_CHAT player=%d %s%n",line.getPlayer(),line.getText());
            if(line.getPlayer()>0)lobbyLines.add(line.getText());
            if(line.getPlayer()>0 && line.getText().equals("Android lobby ✓"))greeted.add(line.getPlayer());
        }
        if(slot>=0)guestWasPresent=true;
        if((slot<0 || client.getSession().getCurrentPlayers()<2) && guestWasPresent && scenario.equals("guest-leave-lobby") && !lobbyLines.isEmpty()){
            done("guest left lobby before countdown");return false;
        }
        if(!ready)return false;
        if(scenario.equals("three-survive") || scenario.equals("original-host-exits")){
            // Wait until both joiners have received the room table before sending chat.
            if(allReady==0)allReady=System.nanoTime();
            if(System.nanoTime()-allReady<900_000_000L)return false;
            if(scenario.equals("three-survive") && !greeted.containsAll(List.of(1,2)))lobbySent=false;
        }
        if(scenario.equals("ui")) {
            if((lobbyLines.contains("guest lobby") || lobbyLines.contains("q")) && !lobbySent){check(lobby.sendChat("desktop hello"),"Desktop UI chat reply");lobbySent=true;}
            return lobbySent && hostRaceConfirmed && guestRaces.contains(6) && signal("ui-start");
        }
        if(!lobbySent){allReady=System.nanoTime();check(lobby.sendChat("Desktop lobby ✓"),"Stock lobby chat blocked");lobbySent=true;}
        if(!lobbyLines.contains("Android lobby ✓"))return false;
        if(!acknowledged){check(lobby.sendChat("Desktop lobby accepted"),"Lobby acknowledgment");acknowledged=true;}
        if(scenario.equals("host-leave-lobby")){client.leave();done("host left lobby before countdown");return false;}
        if(scenario.equals("race-countdown"))
            return lobby.getRecord(lobby.getPlayerSlot(0)).getRace()==6 &&
                Collections.indexOfSubList(guestRaces,List.of(6,0,1,2,6))>=0;
        return !scenario.equals("guest-leave-lobby");
    }
    private static void send(LanClient client,String line) { send(client,-2,0,line); }
    private static void send(LanClient client,int target,int kind,String line) {
        byte[] text=line.getBytes(StandardCharsets.UTF_8), packet=new byte[text.length+3];
        packet[0]=(byte)kind;System.arraycopy(text,0,packet,2,text.length);
        check(client.getSession().sendMessage(target,packet),"Reliable in-game chat send");
    }
    private static String world(ReplayRuntime runtime) {
        var g=runtime.getGame();
        return SyncChecksumUtils.calculateUnitHash(g)+"/"+g.getRandom().getState()+"/"+
            g.getPlayerTable().getPlayer(0).getMinerals()+"/"+g.getPlayerTable().getPlayer(3).getMinerals();
    }
    private static Unit nexus(ReplayRuntime runtime,int owner){
        var pool=runtime.getGame().getUnitSystem().getUnitPool();
        for(int i=pool.getFirstCreatedIndex(true);i!=0;i=pool.getNextCreatedIndex(i)){
            var unit=pool.getUnit(i);
            if(unit.getOwnerIndex()==owner && unit.getUnitId()==154)return unit;
        }
        throw new AssertionError("Seeded Protoss host lacks a Nexus");
    }
    private void rally(LiveGame live,ReplayRuntime runtime){
        var unit=nexus(runtime,live.getLocalPlayer());
        if(!rallySubmitted){
            var pool=runtime.getGame().getUnitSystem().getUnitPool();
            long id=Integer.toUnsignedLong(pool.getHandle(unit.getIndex()));
            byte[] select=ReplayCommandCodecs.encode(ReplayCommandCodecs.SELECT_121,
                    ReplaySelectionCommand.create(SelectionRequest.Operation.REPLACE,4,new long[]{id}));
            byte[] rally=ReplayCommandCodecs.encode(ReplayCommandCodecs.TARGETED_ORDER_121,
                    ReplayTargetCommand.createTargetedOrder(1992,3720,0,4,228,40,0));
            check(live.submit(ReplayCommandIds.SELECT_121,select) && live.submit(ReplayCommandIds.TARGETED_ORDER_121,rally),"Issuing desktop rally");
            rallySubmitted=true;
        } else if(!rallyConfirmed && unit.getRallyPositionX()==1992 && unit.getRallyPositionY()==3720) {
            rallyConfirmed=true;System.out.println("DESKTOP_RALLY nexus=1992,3720 frame="+runtime.getGame().getCurrentFrame());
        }
    }
    public void tick(LanClient client,LiveGame live,ReplayRuntime runtime) {
        ProviderSession session=client.getSession();
        int frame=runtime.getGame().getCurrentFrame();
        int sequence=session.getSelf().getChannel(ProviderPacket.TURN).getExpectedSequence();
        for(var m=session.receiveMessage();m!=null;m=session.receiveMessage()){
            byte[] data=m.getData();
            if(data.length<4 || (data[0]!=0 && data[0]!=1) || data[1]!=0 || data[data.length-1]!=0)continue;
            String text=new String(data,2,data.length-3,StandardCharsets.UTF_8);
            if(m.getSender()>0 && gameLines.add(text)){
                if(text.equals("Android private") || text.equals("Android named"))check(data[0]==1 && m.getSender()==1,"Whisper was broadcast or sent by the wrong peer");
                System.out.printf("DESKTOP_GAME_CHAT peer=%d private=%s text=%s%n",m.getSender(),data[0]==1,text);
            }
        }
        if(scenario.equals("three-survive")){
            if(frame>=36 && !whisperSent){send(client,1,1,"Desktop private");whisperSent=true;}
            if(!privateBarrier && gameLines.containsAll(List.of("Android private","Android named"))){
                send(client,"whisper check done");privateBarrier=true;
            }
        }
        if(scenario.equals("play") && frame>=1100)rally(live,runtime);
        int active=session.getCurrentPlayers();
        if(active>=3 && firstThree<0)firstThree=frame;
        if(firstThree>=0 && active==2 && firstDeparture<0){
            firstDeparture=frame;
            System.out.printf("DESKTOP_DEPARTURE firstThree=%d thenTwo=%d%n",firstThree,firstDeparture);
        }
        if(scenario.equals("ui")){
            if(active<2){done("device guest left at gameplay frame "+frame+" mismatches="+live.getSyncMismatches());return;}
            if(signal("ui-pause") && !hostRequested){live.requestPause();hostRequested=true;}
            if(signal("ui-resume") && hostRequested && !resumeRequested && live.isPaused()){live.requestResume();resumeRequested=true;}
            for(var notice:live.takePauseNotices())System.out.printf("DEVICE_CONTROL slot=%d paused=%s left=%d frame=%d%n",notice.getSlot(),notice.isPaused(),notice.getPausesLeft(),frame);
            return;
        }
        if((scenario.equals("host-leave-game") || scenario.equals("original-host-exits")) && frame>=60){live.leaveNetwork();done("host left running game at "+frame);return;}
        if(scenario.equals("guest-leave-game") && frame>=30 && active<2){done("guest left running game at "+frame);return;}
        if(!scenario.equals("play") && !scenario.equals("device-play"))return;
        if(frame>=240 && !hostRequested){live.requestPause();hostRequested=true;}
        for(var notice:live.takePauseNotices()) {
            System.out.printf("DESKTOP_CONTROL slot=%d pause=%s quota=%d frame=%d seq=%d%n",notice.getSlot(),notice.isPaused(),notice.getPausesLeft(),frame,sequence);
            if(notice.isPaused()){
                ++pauses;check(notice.getSlot()==live.findSlot(pauses==1?0:1),"Wrong pause origin");
                check(notice.getPausesLeft()==2,"Initial pause quota");
                inPause=true;startSequence=sequence;startFrame=frame;snapshot=world(runtime);
                send(client,"Desktop paused "+pauses);
            }else{
                ++resumes;check(notice.getSlot()==live.findSlot(resumes==1?0:1),"Wrong resume origin");
                int count=(sequence-startSequence)&65535;
                check(inPause && count>=8,"Fewer than 8 provider turns exchanged while paused: "+count);
                System.out.printf("DESKTOP_FROZEN pause=%d providerTurns=%d frameStart=%d frameEnd=%d world=%s%n",resumes,count,startFrame,frame,snapshot);
                inPause=false;
            }
        }
        if(inPause){
            check(snapshot.equals(world(runtime)),"Desktop world changed while paused");
            if(pauses==1 && !resumeRequested && ((sequence-startSequence)&65535)>=16){
                live.requestResume();resumeRequested=true;
            }
        }
    }
    public void complete(LanClient client,LiveGame live,ReplayRuntime world){
        if(scenario.equals("play")||scenario.equals("device-play")){
            if(scenario.equals("play")) check(rallyConfirmed,"Missing desktop rally effect");
            check(pauses==2 && resumes==2 && gameLines.containsAll(List.of("Android paused 1","Android paused 2")),"Missing either pause/resume or paused chat: "+gameLines);
            System.out.println("PASS_DESKTOP both pause origins, both resumes, both game chats, world frozen, resumed economy");
        }else if(scenario.equals("three-survive")){
            check(privateBarrier,"Private exchange not completed");
            check(firstDeparture>=0 && world.getGame().getCurrentFrame()-firstDeparture>=80 && client.getSession().getCurrentPlayers()==2,"Remaining players did not play on");
            System.out.printf("PASS_DESKTOP three-active to two-active framesAfterLeave=%d%n",world.getGame().getCurrentFrame()-firstDeparture);
        }
    }
    public static void main(String[] args)throws Exception{
        UpstreamRoomHost201.run(Arrays.copyOfRange(args,1,args.length),new GameplayHost202(args[0]));
    }
}
