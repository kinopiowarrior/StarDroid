import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import org.fogofwarlabs.sc4j.scr.data.format.chk.ChkFile;
import org.fogofwarlabs.sc4j.scr.data.format.mpq.MpqArchive;
import org.fogofwarlabs.sc4j.scr.data.format.replay.ReplayFile;
import org.fogofwarlabs.sc4j.scr.data.format.replay.ReplayHeaderBuilder;
import org.fogofwarlabs.sc4j.scr.game.replay.ReplayRuntime;
import org.fogofwarlabs.sc4j.scr.game.session.SyncChecksumUtils;
import org.fogofwarlabs.sc4j.scr.game.state.GameData;
import org.fogofwarlabs.sc4j.scr.net.lan.LanGameOptions;

/** Compares turn-boundary world state against the upstream live runtime using the identical resolved game seats. */
public final class RoomSimulationOracle201 {
    static void room(String name,int[] peers,int mode,int speed,int rate,GameData data,
                     byte[] scenario,ChkFile chk,ReplayFile defaults) throws Exception {
        int[] races={2,0,1,0,0,0,0,0},teams={1,2,1,2},colors={5,7,12,7,0,19,15,20};
        boolean[] occupied=new boolean[8];
        for(int p:peers)occupied[p]=true;
        var opts = mode==15?LanGameOptions.TOP_VS_BOTTOM_1:mode==3?LanGameOptions.FREE_FOR_ALL:LanGameOptions.MELEE;
        var header=new ReplayHeaderBuilder().setEngine(1).setFrames(4096).setSeed(0x12345678)
            .setMapSize(chk.getWidth(),chk.getHeight()).setCounts(peers.length,4,speed,1).setTurnRate(rate)
            .setGameType(mode,1).setTileset(chk.getTileset(),1,0).setGameOptions(opts.createTemplate().encode())
            .setColors(colors).setMeleeUnitPlayers(occupied);
        for(int p=0;p<12;p++){
            int id=-1;
            for(int i=0;i<peers.length;i++)if(peers[i]==p)id=i;
            int type=id>=0?2:p==11?7:0;
            header.setPlayer(p,p,id,type,id>=0?races[p]:0,mode==15&&p<4?teams[p]:0,id>=0?"Peer"+id:"");
        }
        var replay=ReplayFile.create(header.build(),new ArrayList<>(),scenario,defaults.getLimits().getRequestedValues(),
                                     defaults.getGameVersion().getBlock(),defaults.getGameVersion().getFlags());
        var live=ReplayRuntime.createLiveGame(replay,chk,data,peers[0],true,640,480,100000);
        live.start(0,0); if(live.getFailure()!=null)throw live.getFailure();
        var game=live.getGame(); var timing=live.getFrameTiming();
        timing.startSession(1,rate,24);
        for(int turn=0;turn<64;turn++){
            int update=turn+3;
            int res=SyncChecksumUtils.calculateResourceHash(game),units=SyncChecksumUtils.calculateUnitHash(game);
            int tile=SyncChecksumUtils.calculateTileRowHash(game.getMap(),update-1);
            int word=SyncChecksumUtils.calculateRecordWord((update&1)==1?res:units,tile,SyncChecksumUtils.SLOT_MASKS);
            System.out.printf("DATA %s %d %d %08x %08x %08x %04x%n",name,turn,game.getCurrentFrame(),res,units,tile,word);
            do{
                live.step(timing.getFrameDuration(),0);
                if(live.getFailure()!=null)throw live.getFailure();
            }while(timing.getTurnBudget()>1000);
        }
    }
    public static void main(String[] args)throws Exception {
        byte[] map=MpqArchive.open(Path.of(args[1])).readFile("staredit\\scenario.chk");
        var chk=ChkFile.parseTolerant(map);
        var defaults=ReplayFile.parse(Files.readAllBytes(Path.of(args[2])));
        try(var data=GameData.loadFrom(Path.of(args[0]))){
            room("melee-sparse",new int[]{2,0},2,6,24,data,map,chk,defaults);
            room("ffa-four",new int[]{3,2,0,1},3,3,0,data,map,chk,defaults);
            room("tvb-four",new int[]{2,1,0,3},15,4,24,data,map,chk,defaults);
            room("melee-twelve-tps",new int[]{3,1},2,6,12,data,map,chk,defaults);
            room("melee-eight-tps",new int[]{1,3},2,3,8,data,map,chk,defaults);
        }
    }
}
