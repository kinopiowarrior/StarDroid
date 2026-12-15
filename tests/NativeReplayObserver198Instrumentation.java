package org.openbw.androidtest;

import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.RectF;
import android.os.Build;
import android.os.Bundle;
import android.os.SystemClock;
import android.view.MotionEvent;
import java.io.File;
import java.util.List;
import org.json.JSONArray;
import org.json.JSONObject;

/** Runs on a test device with core imports and a replay already available in the app. */
public final class NativeReplayObserver198Instrumentation extends NativeInstrumentation {
  private String replayName;
  @Override public void onCreate(Bundle args) {
    replayName = args.getString("replayName", "ums-same-force-build195");
    super.onCreate(args);
  }
  private void checkMapInput() throws Exception {
    int width=(Integer)field(game,"logicalWidth");
    List<?> buttons=(List<?>)field(game,"buttons");
    for(int dx:new int[]{125,44}){
      for(Object button:buttons)check(!((RectF)field(button,"rect")).contains(width-dx,74),"An observer control covers the map");
      check((Boolean)call(game,"gamepadWorld",new Class<?>[]{float.class,float.class},(float)(width-dx),74f),"Desktop input cannot reach the map");
    }
  }
  private void send(int action, float x, float y, long start) {
    MotionEvent event = MotionEvent.obtain(start,SystemClock.uptimeMillis(),action,x,y,0);
    try { runOnMainSync(() -> game.onTouchEvent(event)); }
    finally { event.recycle(); }
  }
  private void tapStatistic(float x,float y) throws Exception {
    float[] pos=new float[2];
    task(() -> {
      int w=(Integer)field(game,"physicalWidth"),h=(Integer)field(game,"physicalHeight"),lw=(Integer)field(game,"logicalWidth");
      float scale=Math.min(w/(float)lw,h/480f);
      pos[0]=(w-lw*scale)/2+x*scale;pos[1]=(h-480*scale)/2+y*scale;
    });
    long start=SystemClock.uptimeMillis();
    send(MotionEvent.ACTION_DOWN,pos[0],pos[1],start);
    SystemClock.sleep(55);
    send(MotionEvent.ACTION_UP,pos[0],pos[1],start);
    task(() -> {});
  }
  private void mouse(float x,float y) throws Exception {
    task(() -> {
      set(game,"desktopInside",true);set(game,"desktopX",x);set(game,"desktopY",y);
      long now=SystemClock.uptimeMillis();
      call(game,"desktopPrimary",new Class<?>[]{boolean.class,long.class},true,now);
      call(game,"desktopPrimary",new Class<?>[]{boolean.class,long.class},false,now+50);
    });
  }
  private void devicePacing(byte[] replay) throws Exception {
    Bitmap target=(Bitmap)field(game,"world");
    JSONArray runs=new JSONArray();
    for (boolean throttle:new boolean[]{false,true,true,false}) {
      NativeBridge.replayOpen(replay);
      check(NativeBridge.value(26,0)>=120,"Replay needs at least 120 frames");
      ReplayPresent198 policy=new ReplayPresent198();
      int draws=0;
      long started=SystemClock.elapsedRealtimeNanos();
      for(int tick=0;tick<30;tick++) {
        double now=tick*1000.0/60;
        if(policy.due(throttle,false,now)) {
          NativeBridge.frame(target,4,now);draws++;
        } else for(int n=0;n<4;n++)NativeBridge.step();
      }
      long elapsed=SystemClock.elapsedRealtimeNanos()-started;
      check(draws==(throttle?15:30) && NativeBridge.value(8,0)==120,"Skipped device simulation or redundant presents");
      runs.put(new JSONObject().put("presentCount",draws).put("elapsedMs",elapsed/1e6).put("finalFrame",NativeBridge.value(8,0)));
    }
    report.put("androidCpuPacing",runs);
  }
  @Override public void onStart() {
    Bundle result = new Bundle();
    try {
      output = new File(getTargetContext().getExternalFilesDir(null), "native-replay198");
      output.mkdirs();
      recordPackageHashes();
      report.put("abi",Build.SUPPORTED_ABIS[0]).put("android",Build.VERSION.RELEASE);
      MainActivity activity=(MainActivity)startActivitySync(
          new Intent(getTargetContext(),MainActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
      game=(NativeSurface)field(activity,"game");
      check(game!=null,"Import the original core data into StarDroid before running");
      settle();
      final File[] source=new File[1];
      task(() -> {
        NativeReplays replays=(NativeReplays)field(game,"replays");
        File selected=null;
        for (File file:replays.list()) if (NativeReplays.label(file).equals(replayName)) {selected=file;break;}
        check(selected!=null,"Import the requested replay into StarDroid before running");
        source[0]=selected;
        call(game,"startReplay",new Class<?>[]{File.class},selected);
        check((Boolean)field(game,"replayGame") && NativeBridge.value(25,0)==1,"Replay did not open");
        if(NativeBridge.value(46,0)==0)NativeBridge.command(41,0,0,0,0);
      });
      settle();
      final int[] width=new int[1];
      task(() -> {width[0]=(Integer)field(game,"logicalWidth");checkMapInput();});
      tapStatistic(width[0]-80,462);
      task(() -> check(field(game,"modal").equals("observer-stats159"),"Statistics touch failed"));
      screenshot("statistics");
      int[] selected=new int[1];
      task(() -> {
        ObserverStats159 stats=(ObserverStats159)field(game,"observerStats159");
        check(stats!=null && stats.players.size()>=2,"Use a replay with two players");
        selected[0]=stats.players.get(1).slot;
        check(NativeBridge.value(73,0)<0,"Local practice alert exposed during replay");
      });
      tapStatistic(width[0]/2f,123);
      task(() -> check((Integer)field(game,"observerDetail159")==selected[0] && NativeBridge.value(72,selected[0])>=0,"Player selection or replay APM failed"));
      mouse((width[0]-588)/2f+500,430);
      task(() -> check(field(game,"modal").equals(""),"Mouse could not close Statistics"));
      settle();task(this::checkMapInput);
      mouse(width[0]-80,462);
      task(() -> check(field(game,"modal").equals("observer-stats159"),"Statistics mouse click failed"));
      tapStatistic((width[0]-588)/2f+500,430);
      task(() -> check(field(game,"modal").equals(""),"Touch could not close Statistics"));
      task(() -> devicePacing(((NativeReplays)field(game,"replays")).read(source[0])));
      report.put("replay",replayName).put("passed",true);save();
      result.putString("result","PASS map input, replay Statistics by touch and mouse, player selection, APM and pacing");
    } catch(Throwable error) {
      try {report.put("passed",false).put("error",android.util.Log.getStackTraceString(error));save();}
      catch(Exception ignored) {}
      result.putString("error",error.toString());
    }
    finish(report.optBoolean("passed")?0:1,result);
  }
}
