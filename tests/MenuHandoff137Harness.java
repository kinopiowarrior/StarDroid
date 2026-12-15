package org.openbw.androidtest;
import android.graphics.*;
import java.io.*;
import java.lang.reflect.*;
import java.util.*;
import java.util.concurrent.*;

public final class MenuHandoff137Harness {
 static int checks;static Canvas canvas=new Canvas();static Paint paint=new Paint();
 static void need(boolean b,String why){checks++;if(!b)throw new AssertionError(why);}
 interface Condition{boolean test()throws Exception;}
 static void await(Condition c,String why)throws Exception{long end=System.nanoTime()+8_000_000_000L;while(!c.test()&&System.nanoTime()<end)Thread.sleep(2);need(c.test(),why);}
 static Object field(Object o,String name)throws Exception{Field f=o.getClass().getDeclaredField(name);f.setAccessible(true);return f.get(o);}
 static NativeArt.Anim anim(String path){NativeArt.Anim a=new NativeArt.Anim();a.name=path;return a;}
 static NativeArt.Movie movie(String screen,String path)throws Exception{
  NativeArt.Movie m=new NativeArt.Movie(new byte[]{1},path);RemasteredMenu.Animation a=new RemasteredMenu(screen).animation(13,anim(path));
  need(a!=null,"Missing metadata mapping: "+path);m.menuGeometry(a.path,a.bounds);return m;
 }
 static void draw(NativeArt.Movie m,long time){canvas.last=null;m.drawMenu(canvas,417,240,6,3,time,true,paint);}
 static void ready(NativeArt.Movie m,long time)throws Exception{await(()->{draw(m,time);return canvas.last!=null&&canvas.last.stamp==time/100*100;},"HD did not become ready");}
 static void gate(){NativeVideo.entered=new CountDownLatch(1);NativeVideo.gate=new CountDownLatch(1);NativeVideo.block=true;}
 static void unblock(){NativeVideo.block=false;NativeVideo.gate.countDown();}
 static void closed()throws Exception{await(()->NativeVideo.paths.isEmpty(),"Movie decoder leak");}
 public static void main(String[]args)throws Exception{
  RemasteredArt.root=new File(args[0]);
  // Real imported metadata, with independently checked decoded canvas dimensions.
  RemasteredMenu.Animation t=new RemasteredMenu("glurdyt").animation(13,anim("glue/readyt/starton.smk"));
  need(t!=null&&t.path.equals("glue/readyt/starton.webm"),"Terran hover did not resolve its actual file");
  need(Arrays.equals(t.bounds,new float[]{28,-50,197,289}),"Terran hover lost companion registration");
  RemasteredMenu.Animation z=new RemasteredMenu("glurdyz").animation(13,anim("glue/readyz/starton.smk"));
  need(z!=null&&Arrays.equals(z.bounds,new float[]{.5f,-2,224,288}),"Zerg hover stretched its shared canvas");
  RemasteredMenu.Animation p=new RemasteredMenu("glurdyp").animation(13,anim("glue/readyp/glow.smk"));
  need(p!=null&&Arrays.equals(p.bounds,new float[]{26.5f,-11,160,180}),"Matching Protoss registration changed");
  // The active briefing warms only its first HD hover frame through the same
  // asynchronous, bounded decoder. It does not draw or advance Classic art.
  gate();NativeArt.Movie warm=movie("glurdyz","glue/readyz/starton.smk");
  int beforeClassic=NativeBridge.classicFrames;canvas.last=null;
  warm.prepareMenuFrame();need(NativeVideo.entered.await(5,TimeUnit.SECONDS),"Warm did not enter decoder");
  long opened=NativeVideo.next.get();
  for(int i=0;i<20;i++)warm.prepareMenuFrame();
  need(NativeVideo.next.get()==opened,"Warm queued duplicate decoders");
  need(canvas.last==null&&NativeBridge.classicFrames==beforeClassic,"Warm drew or decoded Classic art");
  Hd2Movie.setMemoryLimits(0,0);RemasteredArt.selected=false;
  need(!((Hd2Movie)field(warm,"hdMovie")).hasFrame(),"Classic retained warmed HD frame");
  unblock();closed();
  RemasteredArt.selected=true;Hd2Movie.setMemoryLimits(32L<<20,64L<<20);
  warm.prepareMenuFrame();need(NativeVideo.next.get()==opened,"Trim caused automatic hover rewarm");
  ready(warm,0);need(NativeVideo.next.get()>opened,"Actual hover did not resume after trim");
  need(warm.menuCenterX()==112.5f,"Zerg caption center lost resolved canvas");
  warm.close();closed();
  gate();NativeArt.Movie closing=movie("glurdyz","glue/readyz/starton.smk");closing.prepareMenuFrame();
  need(NativeVideo.entered.await(5,TimeUnit.SECONDS),"Close fixture did not enter warm decode");
  closing.close();need(!((Hd2Movie)field(closing,"hdMovie")).hasFrame(),"Closed hover retained frame");
  unblock();closed();need(!((Hd2Movie)field(closing,"hdMovie")).hasFrame(),"In-flight warm published after close");
  NativeArt.Movie base=movie("glurdyt","glue/readyt/start.smk");ready(base,0);Bitmap baseFrame=canvas.last;
  gate();NativeArt.Movie hover=movie("glurdyt","glue/readyt/starton.smk");int sd=NativeBridge.classicFrames;
  for(int i=0;i<20;i++){draw(hover,0);need(canvas.last==null,"Pending HD displayed a Classic frame");need(hover.waitingForHdFrame(),"Pending hover hid its ready base");}
  need(NativeVideo.entered.await(5,TimeUnit.SECONDS),"Lazy hover was never requested");
  need(NativeBridge.classicFrames==sd,"Pending hover advanced Classic decoder");
  draw(base,0);need(canvas.last==baseFrame,"Ready HD base disappeared while hover loaded");
  unblock();ready(hover,0);need(!hover.waitingForHdFrame(),"Ready hover still treated as pending");
  need(canvas.lastRect.left==445&&canvas.lastRect.top==190&&canvas.lastRect.right==642&&canvas.lastRect.bottom==479,"Terran hover not drawn at retail companion bounds");
  Bitmap held=canvas.last;gate();draw(hover,300);need(NativeVideo.entered.await(5,TimeUnit.SECONDS),"Next frame did not start");
  for(int i=0;i<20;i++){draw(hover,300);need(canvas.last==held,"Pending next frame lost retained HD");need(!hover.waitingForHdFrame(),"Held HD frame hidden by pending decode");}
  need(NativeBridge.classicFrames==sd,"Steady HD movie used Classic decoder");unblock();ready(hover,300);
  // A hidden hover can retain frame0 for seconds. That stale image must not
  // replace the current idle frame just because a buffer exists.
  ready(hover,0);gate();
  need(!hover.prepareMenuHandoff(700,true),"Stale prewarmed hover accepted at a different phase");
  need(NativeVideo.entered.await(5,TimeUnit.SECONDS),"Phase catch-up did not enter decoder");
  for(int i=0;i<20;i++)need(!hover.prepareMenuHandoff(700,true),"Stale hidden variant became ready before decode");
  unblock();await(()->hover.prepareMenuHandoff(700,true),"Hidden hover never consumed its pending frame");
  draw(hover,700);need(canvas.last.stamp==700,"Hover restarted rather than sharing the idle playhead");
  // Returning to an idle movie that was hidden follows the same handoff path.
  gate();need(!base.prepareMenuHandoff(700,true),"Stale idle accepted on hover exit");
  need(NativeVideo.entered.await(5,TimeUnit.SECONDS),"Idle catch-up did not enter decoder");
  unblock();await(()->base.prepareMenuHandoff(700,true),"Idle phase catch-up failed");
  draw(base,700);need(canvas.last.stamp==700,"Idle restarted on hover exit");
  need(NativeBridge.classicFrames==sd,"Phase handoff flashed Classic frames");
  ready(base,900);need(base.prepareMenuHandoff(1000,true),"Loop seam treated adjacent phases as stale");
  RemasteredArt.selected=false;Hd2Movie.setMemoryLimits(0,0);draw(hover,400);
  need(canvas.last==hover.bitmap&&NativeBridge.classicFrames==sd+1,"Classic mode did not retain original fallback");
  need(!hover.hasHdMovie()&&!hover.waitingForHdFrame(),"Classic mode marked HD pending");
  base.close();hover.close();closed();
  RemasteredArt.selected=true;Hd2Movie.setMemoryLimits(32L<<20,64L<<20);
  NativeArt.Movie absent=new NativeArt.Movie(new byte[]{1},"glue/missing/optional.smk");draw(absent,0);
  need(canvas.last==absent.bitmap&&!absent.hasHdMovie(),"Missing optional HD lost Classic movie");absent.close();
  // Open failure may fall back; a successfully loaded HD image stays visible
  // while its own next frame is pending, as checked above.
  NativeVideo.failOpen=true;NativeArt.Movie bad=movie("glurdyt","glue/readyt/starton.smk");draw(bad,0);
  await(()->((Hd2Movie)field(bad,"hdMovie")).failed(),"Injected optional open failure missing");draw(bad,0);
  need(canvas.last==bad.bitmap&&!bad.waitingForHdFrame(),"Failed optional HD removed Classic fallback");NativeVideo.failOpen=false;bad.close();closed();
  System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"pendingClassicFrames\":0,\"retainedHdFramesChecked\":20,\"actualMetadataMappings\":3}");
 }
}
