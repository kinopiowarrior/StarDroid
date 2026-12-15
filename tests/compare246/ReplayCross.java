import java.nio.file.*;
import java.io.*;
import org.fogofwarlabs.sc4j.scr.game.session.SyncChecksumUtils;
import org.fogofwarlabs.sc4j.scr.data.format.replay.ReplayFile;
import org.fogofwarlabs.sc4j.scr.game.replay.ReplayRuntime;
import org.fogofwarlabs.sc4j.scr.game.state.GameData;
import org.fogofwarlabs.sc4j.scr.data.format.chk.ChkFile;

import org.fogofwarlabs.sc4j.scr.game.unit.UnitQueries;

class ReplayCross{
 static void add(long[] h,int i,int v){h[i]=(h[i]^Integer.toUnsignedLong(v))*1099511628211L;}
 public static void main(String[] args)throws Exception{
   var f=ReplayFile.parse(Files.readAllBytes(Path.of(args[1])));
   var map=ChkFile.parseTolerant(f.getMapData());
   String extra=System.getenv("SD_EXTRA_TRACE");
   try(GameData d=GameData.loadFrom(Path.of(args[0]));
       DataOutputStream details=extra==null?null:new DataOutputStream(new BufferedOutputStream(Files.newOutputStream(Path.of(extra))))){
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
        if(details!=null){
          long[] h=new long[6];java.util.Arrays.fill(h,0xcbf29ce484222325L);
          for(int player=0;player<8;player++)add(h,0,g.getPlayerTable().getPlayer(player).getGas());
          var pool=g.getUnitSystem().getUnitPool();
          for(int k=pool.getFirstCreatedIndex(true);k!=0;k=pool.getNextCreatedIndex(k)){
            var u=pool.getUnit(k);
            add(h,1,k);add(h,1,u.getOwnerIndex());add(h,1,u.getUnitId());
            add(h,2,u.getHitPoints());add(h,2,u.getShieldPoints());add(h,2,u.getEnergy()&65535);
            add(h,3,u.getPrimaryOrder());add(h,3,u.getPrimaryOrderState());add(h,3,u.getRemainingBuildTime());
            add(h,3,u.getPrimaryOrderCountdown());add(h,3,u.getOrderTimer());
            add(h,3,u.getOrderTargetX());add(h,3,u.getOrderTargetY());
            add(h,4,u.getFixedPositionX());add(h,4,u.getFixedPositionY());
            add(h,4,u.getVelocityX());add(h,4,u.getVelocityY());add(h,4,u.getCurrentSpeed());add(h,4,u.getNextSpeed());
            add(h,4,u.getHeading()&255);add(h,4,u.getMovementDirection()&255);
            add(h,4,u.getDesiredMovementDirection()&255);add(h,4,u.getTargetHeading()&255);
            add(h,5,u.getMovementState());add(h,5,u.getMovementFlags());add(h,5,u.getStatus());
            add(h,5,u.getMovementDestinationX());add(h,5,u.getMovementDestinationY());
            add(h,5,u.getMovementWaypointX());add(h,5,u.getMovementWaypointY());
            add(h,5,u.getDirectionTargetX());add(h,5,u.getDirectionTargetY());
            add(h,5,u.getMovementDestinationCountdown());add(h,5,u.getPathRecalculationCountdown());add(h,5,u.getPathCollisionFlags());
          }
          for(long v:h)details.writeLong(v);
        }
        if (args.length > 3 && last >= Integer.parseInt(args[3])) {
          System.out.print("R "+last);
          for(int src=0;src<256;src++) {
            int calls=g.getRandom().getCallCount(src);
            if(calls!=0)System.out.print(" "+src+"="+calls);
          }
          System.out.println();
          var pool=g.getUnitSystem().getUnitPool();
          for(int k=pool.getFirstCreatedIndex(true);k!=0;k=pool.getNextCreatedIndex(k)){
            if (args.length > 4 && !("," + args[4] + ",").contains("," + k + ",")) continue;
            var u=pool.getUnit(k);
            System.out.println("D "+last+" "+u.getOwnerIndex()+" "+u.getUnitId()+" "+u.getPositionX()+" "+u.getPositionY()+" "+
              UnitQueries.getHitPoints(u)+" "+u.getShieldPoints()+" "+u.getEnergy()+" "+u.getPrimaryOrder()+" "+
              u.getPrimaryOrderState()+" "+u.getRemainingBuildTime()+" "+k+" "+
              u.getMovementState()+" "+u.getMovementFlags()+" "+(u.getHeading()&255)+" "+(u.getMovementDirection()&255)+" "+
              (u.getDesiredMovementDirection()&255)+" "+(u.getTargetHeading()&255)+" "+u.getCurrentSpeed()+" "+u.getNextSpeed()+" "+
              u.getMovementDestinationX()+" "+u.getMovementDestinationY()+" "+u.getMovementWaypointX()+" "+u.getMovementWaypointY()+" "+
              u.getDirectionTargetX()+" "+u.getDirectionTargetY()+" "+u.getFixedPositionX()+" "+u.getFixedPositionY()+" "+
              u.getVelocityX()+" "+u.getVelocityY()+" "+u.getStatus()+" "+u.getOrderTargetX()+" "+u.getOrderTargetY()+" "+
              u.getPrimaryOrderCountdown()+" "+u.getOrderTimer()+" "+u.getMovementDestinationCountdown()+" "+
              u.getPathRecalculationCountdown()+" "+u.getPathCollisionFlags()+" "+u.getPathIndex());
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
