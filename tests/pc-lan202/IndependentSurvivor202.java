import java.net.InetSocketAddress;
import java.nio.file.*;
import java.util.List;
import org.fogofwarlabs.sc4j.engine.net.lobby.MapFolders;
import org.fogofwarlabs.sc4j.scr.data.format.chk.ChkFile;
import org.fogofwarlabs.sc4j.scr.data.format.mpq.MpqArchive;
import org.fogofwarlabs.sc4j.scr.data.format.replay.ReplayFile;
import org.fogofwarlabs.sc4j.scr.game.frame.GameSpeed;
import org.fogofwarlabs.sc4j.scr.game.replay.ReplayRuntime;
import org.fogofwarlabs.sc4j.scr.game.session.LiveGame;
import org.fogofwarlabs.sc4j.scr.game.state.GameData;
import org.fogofwarlabs.sc4j.scr.net.discovery.*;
import org.fogofwarlabs.sc4j.scr.net.lan.*;

/** Normal SC4J-SCR joining player which independently simulates after the original host quits. */
public final class IndependentSurvivor202 {
    public static void main(String[] args)throws Exception {
        Path map=Path.of(args[0]),core=Path.of(args[1]);
        int hostPort=Integer.parseInt(args[2]),target=Integer.parseInt(args[4]);
        var packet=MulticastDnsMessage.parse(Files.readAllBytes(Path.of(args[3])));
        var dataRecord=packet.getAllRecords().stream().filter(r->r.getType()==66).findFirst().orElseThrow();
        var meta=LanGameInformation.of(LanRecord.parse(dataRecord.getData()));
        var entry=new LanDiscovery.Game(meta,new InetSocketAddress("127.0.0.1",hostPort),0);
        byte[] mapBytes=MpqArchive.open(map).readFile("staredit\\scenario.chk");
        var parsed=ChkFile.parseTolerant(mapBytes);
        try(GameData data=GameData.loadFrom(core);LanClient client=LanClient.open("SecondDesktop",
                new MapFolders(List.of(map.getParent()),map.getParent().resolve("unused")))){
            client.join(entry,0);
            long deadline=System.nanoTime()+60_000_000_000L;
            while((client.getLobby()==null || client.getLobby().getState()!=LanLobby.STATE_GAME) && System.nanoTime()<deadline){
                client.update();Thread.sleep(2);
            }
            var lobby=client.getLobby();
            if(lobby==null || lobby.getState()!=LanLobby.STATE_GAME)throw new AssertionError("Independent guest could not join");
            int me=client.getSession().getLocalIdentifier();
            var live=new LiveGame(lobby.createGameSetup(mapBytes,GameSpeed.FASTEST,true),lobby.getSeed(),me);
            live.attachNetwork(client.createTurnTransport(),3,false);
            var runtime=ReplayRuntime.createLiveGame(live.getReplay(),parsed,data,live.getLocalPlayer(),640,480,100000);
            runtime.start(0,0);
            live.startSession(runtime.getGame(),runtime.getFrameTiming());live.setSyncSource(runtime.getGame(),()->0);
            live.attachReplaySession(runtime.getSession());
            int departure=-1;
            long nextStep=0;
            while(runtime.getGame().getCurrentFrame()<target && System.nanoTime()<deadline){
                client.pump();
                long now=System.nanoTime();
                if(now>=nextStep && live.exchangeTurn(runtime.getGame().getCurrentFrame())){
                    runtime.step(42,0);
                    if(runtime.getFailure()!=null)throw runtime.getFailure();
                    nextStep=now+41_666_667L;
                    if(client.getSession().getCurrentPlayers()==2 && departure<0){
                        departure=runtime.getGame().getCurrentFrame();System.out.println("INDEPENDENT_HOST_LEFT frame="+departure);
                    }
                }
                Thread.sleep(1);
            }
            var rec=ReplayFile.parse(live.writeReplay(runtime.getGame().getCurrentFrame(),1780000000L));
            var leaves=rec.getCommands().stream().filter(c->c.getTypeId()==0x57 && c.getPlayerId()==0).toList();
            System.out.printf("SURVIVING_DESKTOP me=%d frame=%d afterHostLeft=%d syncMismatches=%d hostLeaveRecords=%d%n",
                    me,runtime.getGame().getCurrentFrame(),target-departure,live.getSyncMismatches(),leaves.size());
            if(runtime.getGame().getCurrentFrame()!=target || live.getSyncMismatches()!=0 || departure<0 || target-departure<80 || leaves.size()!=1)
                throw new AssertionError("Remaining independent desktop after original host leaves");
        }
    }
}
