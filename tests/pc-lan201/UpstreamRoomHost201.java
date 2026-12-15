import java.nio.file.Path;
import java.nio.file.Files;
import org.fogofwarlabs.sc4j.scr.net.discovery.MulticastDnsMessage;
import java.util.List;
import org.fogofwarlabs.sc4j.scr.data.format.replay.ReplayFile;

import org.fogofwarlabs.sc4j.engine.net.lobby.MapFolders;
import org.fogofwarlabs.sc4j.scr.data.format.chk.ChkFile;
import org.fogofwarlabs.sc4j.scr.data.format.mpq.MpqArchive;
import org.fogofwarlabs.sc4j.scr.game.frame.GameSpeed;
import org.fogofwarlabs.sc4j.scr.game.replay.ReplayRuntime;
import org.fogofwarlabs.sc4j.scr.game.session.LiveGame;
import org.fogofwarlabs.sc4j.scr.game.state.GameData;
import org.fogofwarlabs.sc4j.scr.net.discovery.LanGameInformation;
import org.fogofwarlabs.sc4j.scr.net.lan.LanClient;
import org.fogofwarlabs.sc4j.scr.net.lan.LanGameOptions;
import org.fogofwarlabs.sc4j.scr.net.lan.LanLobby;


/** Independent desktop peer. All networking, map sharing, lobby and simulation use SC4J-SCR. */
public final class UpstreamRoomHost201 {
    private static int workerCount(ReplayRuntime runtime, int slot) {
        int count=0;
        var pool=runtime.getGame().getUnitSystem().getUnitPool();
        for(int i=pool.getFirstCreatedIndex(true);i!=0;i=pool.getNextCreatedIndex(i)) {
            var u=pool.getUnit(i);
            if(u.getOwnerIndex()==slot && (u.getUnitId()==7 || u.getUnitId()==41 || u.getUnitId()==64)) ++count;
        }
        return count;
    }
    public interface Scenario {
        default boolean lobby(LanClient client,int guestSlot,boolean ready)throws Exception{return true;}
        default void tick(LanClient client,LiveGame live,ReplayRuntime world)throws Exception{}
        default void complete(LanClient client,LiveGame live,ReplayRuntime world)throws Exception{}
        default boolean finished(){return false;}
        default boolean checkEconomy(){return true;}
        default long minimumTimeoutSeconds(){return 110;}
    }
    public static void main(String[] args) throws Exception { run(args,new Scenario(){}); }
    public static void run(String[] args,Scenario scenarioTest) throws Exception {
        Path map = Path.of(args[0]).toAbsolutePath(), dataPath = Path.of(args[1]);
        int port = Integer.parseInt(args[2]), frames = Integer.parseInt(args[4]);
        boolean rearrange = Boolean.parseBoolean(args[5]);
        boolean thirdGuest=args.length>9 && args[9].equals("three-peers");
        LanGameOptions options = switch(args[3]) {
            case "melee" -> LanGameOptions.MELEE;
            case "ffa" -> LanGameOptions.FREE_FOR_ALL;
            case "tvb" -> LanGameOptions.TOP_VS_BOTTOM_1;
            default -> throw new IllegalArgumentException(args[3]);
        };
        byte[] scenario = MpqArchive.open(map).readFile("staredit\\scenario.chk");
        ChkFile parsed = ChkFile.parseTolerant(scenario);
        String title = "Opposing City States '98";
        try (GameData data = GameData.loadFrom(dataPath);
             LanClient client = LanClient.open("Desktop201", new MapFolders(List.of(map.getParent()), map.getParent().resolve("unused")))) {
            if(args.length>6 && !args[6].equals("default")) client.setTurnRate(Integer.parseInt(args[6]));
            client.host("PC201-" + args[3], LanClient.HostedMap.read(map, parsed, title), options, GameSpeed.FASTEST, port);
            LanGameInformation info = client.getGameInformation();
            LanLobby lobby = client.getLobby();
            System.out.printf("ADVERTISED %d/%d map=%s mapfile=%s dimensions=%dx%d templateType=%d subtype=%d rate=%d flags=%d%n",
                info.getPlayersCurrent(),info.getPlayersMaximum(),info.getMapName(),info.getMapFileName(),parsed.getWidth(),parsed.getHeight(),
                info.getGameType(), info.getSubtype(),info.getNetworkTurnRate(),client.getGameFlags());
            if (info.getPlayersCurrent()!=1 || info.getPlayersMaximum()!=4) throw new AssertionError("Room capacity");
            if(args.length>7 && !args[7].equals("-")) {
                // Local tests can have only a loopback NIC. Save the upstream advertisement
                // with its DNS-SD PTR, SRV and Blizzard records for the production parser.
                String name=MulticastDnsMessage.escapeLabel(info.getName())+"._blizzard._udp.local.";
                var ptr=MulticastDnsMessage.Record.createPointer("_sexpe9._sub._blizzard._udp.local.",1,60,name);
                var blizzard=MulticastDnsMessage.Record.createData(name,66,0x8001,60,info.toRecord(0).encode());
                var srv=MulticastDnsMessage.Record.createService(name,0x8001,60,Short.toUnsignedInt(Short.reverseBytes((short)port)),"desktop201.local.");
                Files.write(Path.of(args[7]),MulticastDnsMessage.create(0x8400,List.of(),List.of(ptr),List.of(),List.of(blizzard,srv)).encode());
            }
            lobby.setSeedSource(() -> 0x6abcbee2);
            if (args[3].equals("tvb")) lobby.changeRace(0);
            long deadline = System.nanoTime() + Math.max(scenarioTest.minimumTimeoutSeconds()*1_000_000_000L,frames*60_000_000L+45_000_000_000L);
            long readyAt = 0;
            boolean swapped = false, started = false;
            while (lobby.getState()!=LanLobby.STATE_GAME && System.nanoTime()<deadline) {
                client.update();
                int joinSlot = lobby.getPlayerSlot(1);
                boolean thirdReady=!thirdGuest || (lobby.getPlayerSlot(2)>=0 && lobby.getDownloadPercent(2)>=100);
                boolean ready=joinSlot>=0 && lobby.getDownloadPercent(1)>=100 && thirdReady;
                boolean permit=scenarioTest.lobby(client,joinSlot,ready);
                if(scenarioTest.finished())return;
                if(ready && permit) {
                    if (readyAt==0) {
                        System.out.printf("READY guestProvider=1 guestLobbySlot=%d map=%d%%%n",joinSlot,lobby.getDownloadPercent(1));
                        readyAt=System.nanoTime();
                    }
                    if(rearrange && !swapped && System.nanoTime()-readyAt>150_000_000L) {
                        lobby.swapSlots(joinSlot,3);
                        swapped=true;
                    }
                    if(!started && System.nanoTime()-readyAt>700_000_000L && (!rearrange || lobby.getPlayerSlot(1)==3)) {
                        System.out.printf("START hostLobbySlot=%d guestLobbySlot=%d races=%d,%d%n",
                            lobby.getPlayerSlot(0),joinSlot,lobby.getRecord(lobby.getPlayerSlot(0)).getRace(),lobby.getRecord(joinSlot).getRace());
                        started=lobby.startGame();
                    }
                }
                Thread.sleep(2);
            }
            if(lobby.getState()!=LanLobby.STATE_GAME) throw new AssertionError("Lobby failed to start");
            LiveGame live = new LiveGame(lobby.createGameSetup(scenario, GameSpeed.FASTEST,true),lobby.getSeed(),0);
            live.attachNetwork(client.createTurnTransport(),3,false);
            ReplayRuntime runtime = ReplayRuntime.createLiveGame(live.getReplay(),parsed,data,live.getLocalPlayer(),640,480,100000);
            runtime.start(0,0);
            if(runtime.getFailure()!=null) throw runtime.getFailure();
            live.startSession(runtime.getGame(),runtime.getFrameTiming());
            live.setSyncSource(runtime.getGame(),()->0);
            live.attachReplaySession(runtime.getSession());
            System.out.printf("SIM hostResolvedSlot=%d seed=%08x gold=%d%n",live.getLocalPlayer(),lobby.getSeed(),frames);
            int beforeWorkers=workerCount(runtime,live.findSlot(1));
            long nextStep = 0;
            while(runtime.getGame().getCurrentFrame()<frames && System.nanoTime()<deadline) {
                client.pump();
                scenarioTest.tick(client,live,runtime);
                if(scenarioTest.finished())return;
                long now=System.nanoTime();
                if(now>=nextStep && live.exchangeTurn(runtime.getGame().getCurrentFrame())) {
                    runtime.step(42,0);
                    if(runtime.getFailure()!=null) throw runtime.getFailure();
                    nextStep=now+41_666_667L;
                }
                Thread.sleep(1);
            }
            System.out.printf("ORACLE frames=%d syncMismatches=%d%n",runtime.getGame().getCurrentFrame(),live.getSyncMismatches());
            if(runtime.getGame().getCurrentFrame()<frames || live.getSyncMismatches()!=0) throw new AssertionError("Independent simulation");
            var recording=ReplayFile.parse(live.writeReplay(runtime.getGame().getCurrentFrame(),1780000000L));
            var actions=recording.getCommands().stream().filter(command -> command.getTypeId()==0x63 || command.getTypeId()==0x60 || command.getTypeId()==0x23 || command.getTypeId()==0x1f).toList();
            System.out.printf("INDEPENDENT_COMMANDS %s%n",actions.stream().map(c->c.getPlayerId()+"/"+Integer.toHexString(c.getTypeId())).toList());
            if((args.length<9 || !args[8].equals("no-order-check")) && actions.size()<2)throw new AssertionError("Desktop did not record the guest worker commands");
            if(thirdGuest) {
                for(int owner=1;owner<=2;++owner) {
                    int requiredOwner=owner;
                    long moves=actions.stream().filter(c->c.getPlayerId()==requiredOwner && c.getTypeId()==0x60).count();
                    if(moves<1)throw new AssertionError("Missing guest "+owner+" worker movement");
                }
            }
            if(frames>400 && scenarioTest.checkEconomy()) {
                boolean trained=actions.stream().anyMatch(c->c.getTypeId()==0x23 || c.getTypeId()==0x1f);
                long clicks=actions.stream().filter(c->c.getTypeId()==0x60).count();
                if(!trained || clicks<2)throw new AssertionError("Independent host did not record both economic inputs");
                int guestSlot=live.findSlot(1);
                var player=runtime.getGame().getPlayerTable().getPlayer(guestSlot);
                int afterWorkers=workerCount(runtime,guestSlot);
                System.out.printf("ECONOMY independentGuestSlot=%d workersBefore=%d workersAfter=%d mineralsAfterTraining=%d%n",guestSlot,beforeWorkers,afterWorkers,player.getMinerals());
                if(beforeWorkers!=4 || afterWorkers!=5 || player.getMinerals()<=0)throw new AssertionError("Worker or mineral production failed");
            }
            scenarioTest.complete(client,live,runtime);
            Thread.sleep(400);
        }
    }
}
