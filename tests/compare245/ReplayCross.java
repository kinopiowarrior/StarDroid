import java.nio.file.*;
import java.io.*;
import org.fogofwarlabs.sc4j.scr.game.session.SyncChecksumUtils;
import org.fogofwarlabs.sc4j.scr.data.format.replay.ReplayFile;
import org.fogofwarlabs.sc4j.scr.game.replay.ReplayRuntime;
import org.fogofwarlabs.sc4j.scr.game.state.GameData;
import org.fogofwarlabs.sc4j.scr.data.format.chk.ChkFile;

import org.fogofwarlabs.sc4j.scr.game.unit.UnitQueries;

class ReplayCross{
 public static void main(String[] args)throws Exception{
   var f=ReplayFile.parse(Files.readAllBytes(Path.of(args[1])));
   var map=ChkFile.parseTolerant(f.getMapData());
   try(GameData d=GameData.loadFrom(Path.of(args[0]))){
    var runtime=new ReplayRuntime(f,map,d,640,480,100000);
    var g=runtime.getGame();
    runtime.start(42,0);if(runtime.getFailure()!=null)throw runtime.getFailure();
    int target=Integer.parseInt(args[2]);
    int last=-1;
    for(int i=0;i<target*3+3 && g.getCurrentFrame()<=target;i++){
      if(last!=g.getCurrentFrame()){
        last=g.getCurrentFrame();
        System.out.print(last+" "+Integer.toUnsignedString(SyncChecksumUtils.calculateUnitHash(g))+" "+Integer.toUnsignedString(g.getRandom().getState()));
        for(int j=0;j<8;++j)System.out.print(" "+g.getPlayerTable().getPlayer(j).getMinerals());
        System.out.println();
        if (args.length > 3 && last >= Integer.parseInt(args[3])) {
          var pool=g.getUnitSystem().getUnitPool();
          for(int k=pool.getFirstCreatedIndex(true);k!=0;k=pool.getNextCreatedIndex(k)){
            var u=pool.getUnit(k);
            System.out.println("D "+last+" "+u.getOwnerIndex()+" "+u.getUnitId()+" "+u.getPositionX()+" "+u.getPositionY()+" "+
              UnitQueries.getHitPoints(u)+" "+u.getShieldPoints()+" "+u.getEnergy()+" "+u.getPrimaryOrder()+" "+
              u.getPrimaryOrderState()+" "+u.getRemainingBuildTime()+" "+k);
          }
        }
      }
      runtime.step(42,i*42);
      if(runtime.getFailure()!=null)throw runtime.getFailure();
    }
    System.err.println("completed "+last);
   }
 }
}
