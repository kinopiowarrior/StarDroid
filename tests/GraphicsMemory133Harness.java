package org.openbw.androidtest;

import android.graphics.*;
import android.app.ActivityManager;
import android.content.Context;
import java.io.*;
import java.lang.reflect.*;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.*;

/** Production cache owners with deterministic native/Android boundary adapters. */
public class GraphicsMemory133Harness {
  static final long MIB = 1L << 20, GIB = 1L << 30;
  static int checks;
  static long peakFrames, peakCompressed, peakArt;
  static final Canvas canvas = new Canvas();
  static final Paint paint = new Paint();
  static File root;
  static void need(boolean value, String why) { checks++; if (!value) throw new AssertionError(why); }
  static Field field(Class<?> type, String name) throws Exception {
    Field f = type.getDeclaredField(name); f.setAccessible(true); return f;
  }
  static Object get(Object owner, String name) throws Exception { return field(owner.getClass(), name).get(owner); }
  static long bytes(Class<?> type, String name) throws Exception { return field(type, name).getLong(null); }
  interface Condition { boolean test() throws Exception; }
  static void await(Condition f, String why) throws Exception {
    long end = System.nanoTime() + TimeUnit.SECONDS.toNanos(8);
    while (!f.test() && System.nanoTime() < end) Thread.sleep(2);
    need(f.test(), why);
  }
  static File clip(String name, long size) throws Exception {
    File f = new File(root, name + ".webm"); f.getParentFile().mkdirs();
    try (RandomAccessFile out = new RandomAccessFile(f, "rw")) { out.setLength(size); }
    return f;
  }
  static boolean draw(Hd2Movie m, long t) { return m.draw(canvas, 0, 0, 240, 240, t, true, paint); }
  static void ready(Hd2Movie m, long t) throws Exception {
    await(() -> draw(m,t) && canvas.last.stamp == t % 1000 / 100 * 100, "HD frame did not reload");
    peakFrames = Math.max(peakFrames, bytes(Hd2Movie.class,"bufferBytes"));
    peakCompressed = Math.max(peakCompressed, bytes(Hd2Movie.class,"compressedBytes"));
  }
  static void drained() throws Exception {
    await(() -> NativeVideo.paths.isEmpty() && bytes(Hd2Movie.class,"bufferBytes") == 0
        && bytes(Hd2Movie.class,"compressedBytes") == 0, "HD resources did not drain");
  }
  static void u32(byte[] data, int at, int value) { for(int i=0;i<4;i++) data[at+i]=(byte)(value>>>(i*8)); }
  static Bitmap texture(String path) throws Exception {
    Method m=RemasteredArt.class.getDeclaredMethod("texture",String.class,int.class); m.setAccessible(true);
    return (Bitmap)m.invoke(null,path,-1);
  }
  static void policies() throws Exception {
    need(GraphicsMemory133.select(false,false,false,8*GIB,4*GIB,512*MIB)==0,"Classic selected HD budget");
    need(GraphicsMemory133.select(true,false,false,6*GIB,2*GIB,256*MIB)==2,"Expanded boundary rejected");
    need(GraphicsMemory133.select(true,true,false,8*GIB,4*GIB,512*MIB)==1,"Low RAM got expanded");
    need(GraphicsMemory133.select(true,false,true,8*GIB,4*GIB,512*MIB)==1,"Low memory got expanded");
    need(GraphicsMemory133.select(true,false,false,6*GIB-1,2*GIB,256*MIB)==1,"Total RAM threshold ignored");
    need(GraphicsMemory133.select(true,false,false,6*GIB,2*GIB-1,256*MIB)==1,"Available RAM threshold ignored");
    need(GraphicsMemory133.select(true,false,false,6*GIB,2*GIB,256*MIB-1)==1,"Heap threshold ignored");
    Context context = new Context();
    context.manager = new ActivityManager(); context.manager.memory.totalMem=8*GIB; context.manager.memory.availMem=4*GIB;
    need(GraphicsMemory133.select(context,true)==2,"Actual Context selection failed");
    context.manager.memory.lowMemory=true; need(GraphicsMemory133.select(context,true)==1,"MemoryInfo.lowMemory ignored");
    context.manager=null; need(GraphicsMemory133.select(context,true)==1,"Missing manager did not use base");
    context.failure=true; need(GraphicsMemory133.select(context,true)==1,"Manager failure did not use base");
    need(GraphicsMemory133.select(context,false)==0,"Classic queried failing manager");
    GraphicsMemory133.apply(2);
    need(GraphicsMemory133.currentProfile()==2,"Profile publication failed");
    need(bytes(RemasteredArt.class,"cacheLimit")==96*MIB && bytes(Hd2Movie.class,"frameLimit")==48*MIB
        && bytes(Hd2Movie.class,"compressedLimit")==96*MIB,"Expanded ceilings wrong");
    need(bytes(Hd2Movie.class,"bufferBytes")==0 && bytes(Hd2Movie.class,"compressedBytes")==0,"Profile preallocated movies");
  }
  static void artwork() throws Exception {
    RemasteredArt.configure(root);
    byte[] dds=new byte[128+1024*1024/2]; u32(dds,0,0x20534444);u32(dds,4,124);u32(dds,8,0x1007);
    u32(dds,12,1024);u32(dds,16,1024);u32(dds,76,32);u32(dds,80,4);u32(dds,84,0x31545844);
    for(int i=128;i<dds.length;i+=8){dds[i]=(byte)0xff;dds[i+1]=(byte)0xff;}
    for(int i=0;i<25;i++) {
      Files.write(new File(root,"art"+i+".dds").toPath(),dds);
      Bitmap b=texture("art"+i+".dds");need(b!=null && b.getWidth()==1024,"Actual DDS failed");
      long used=bytes(RemasteredArt.class,"textureBytes");peakArt=Math.max(peakArt,used);need(used<=96*MIB,"Art LRU exceeded expanded limit");
    }
    need(peakArt==96*MIB,"Expanded art budget not exercised");
    Bitmap classic=Bitmap.createBitmap(8,8,Bitmap.Config.ARGB_8888),hd=texture("art24.dds");
    RemasteredArt.register(classic,hd);GraphicsMemory133.trim();
    need(bytes(RemasteredArt.class,"textureBytes")==0,"Trim retained art LRU");
    need(RemasteredArt.replacement(classic)==hd,"Pressure trim flashed an active screen to Classic");
    need(texture("art24.dds")!=null,"Trim could not reload artwork");
    GraphicsMemory133.apply(0);
    need(RemasteredArt.replacement(classic)==null && bytes(RemasteredArt.class,"textureBytes")==0,"Classic retained HD artwork");
    need(texture("art24.dds")==null,"Classic decoded HD artwork");
    RemasteredArt.configure(null);GraphicsMemory133.apply(1);RemasteredArt.configure(root);
    need(texture("art24.dds")!=null,"HD artwork did not reload after Classic");
    need(bytes(RemasteredArt.class,"cacheLimit")==48*MIB,"Base art limit not restored");
  }
  static void frameBudgets() throws Exception {
    GraphicsMemory133.apply(2);List<Hd2Movie> full=new ArrayList<>();
    for(int i=0;i<6;i++){Hd2Movie m=new Hd2Movie(clip("budget-"+i,3),1024,1024);ready(m,0);full.add(m);}
    need(bytes(Hd2Movie.class,"bufferBytes")==48*MIB,"Expanded frame budget not exercised");
    Hd2Movie waiting=new Hd2Movie(clip("budget-waiting",3),1024,1024);draw(waiting,0);
    await(()->!(boolean)get(waiting,"decoding"),"Over-budget worker did not finish");
    need(!waiting.failed()&&!waiting.hasFrame(),"Temporary full budget became failure");
    for(Hd2Movie m:full)need(draw(m,0),"Budget exhaustion discarded visible HD");
    GraphicsMemory133.apply(1);drained();need(bytes(Hd2Movie.class,"frameLimit")==32*MIB,"Base frame cap not restored");
    ready(waiting,200);need(bytes(Hd2Movie.class,"bufferBytes")==8*MIB,"Reset owner did not lazy reload");
    for(Hd2Movie m:full)m.close();waiting.close();drained();
    GraphicsMemory133.apply(2);List<Hd2Movie> large=new ArrayList<>();
    for(int i=0;i<10;i++){Hd2Movie m=new Hd2Movie(clip("large-"+i,9*MIB),240,240);ready(m,0);large.add(m);
      need(bytes(Hd2Movie.class,"compressedBytes")<=96*MIB,"Compressed budget exceeded");need(NativeVideo.paths.size()<=8,"Decoder count exceeded");}
    need(peakCompressed==72*MIB,"Expanded compressed working set not exercised");
    for(Hd2Movie m:large)m.close();drained();
  }
  static void inFlight() throws Exception {
    GraphicsMemory133.apply(2);Hd2Movie held=new Hd2Movie(clip("held",3),240,240);ready(held,0);held.hold();
    await(()->NativeVideo.paths.isEmpty(),"Held decoder remained live");need(held.hasFrame(),"Held picture disappeared in HD");
    NativeVideo.entered=new CountDownLatch(1);NativeVideo.gate=new CountDownLatch(1);
    Hd2Movie slow=new Hd2Movie(clip("slow-generation",3),240,240);draw(slow,0);
    need(NativeVideo.entered.await(5,TimeUnit.SECONDS),"Worker did not enter barrier");long closes=NativeVideo.closes.get();
    GraphicsMemory133.apply(0);
    need(NativeVideo.closes.get()==closes,"Classic closed a busy decoder");
    need(!held.hasFrame()&&!held.drawLastFrame(canvas,0,0,240,240,paint),"Classic kept held HD fallback");
    need(!draw(slow,0),"Classic displayed in-flight HD");
    NativeVideo.gate.countDown();drained();
    need(!slow.hasFrame(),"Stale generation published after Classic");long opens=NativeVideo.opens.get(),allocations=Bitmap.allocations;
    for(int i=0;i<20;i++){need(!draw(slow,i*100),"Classic drew HD");need(!draw(held,i*100),"Classic drew held HD");}
    need(NativeVideo.opens.get()==opens&&Bitmap.allocations==allocations,"Classic allocated HD movie resources");
    GraphicsMemory133.apply(2);ready(slow,300);need(!slow.failed(),"Classic permanently disabled movie owner");
    GraphicsMemory133.trim();drained();ready(slow,500);need(!slow.failed(),"Background trim permanently failed owner");
    held.close();slow.close();drained();
    // A queued task cannot revive the old profile after both workers unblock.
    CountDownLatch entered=new CountDownLatch(2),gate=new CountDownLatch(1);
    ExecutorService pool=(ExecutorService)field(Hd2Movie.class,"WORKERS").get(null);
    for(int i=0;i<2;i++)pool.execute(()->{entered.countDown();try{gate.await();}catch(InterruptedException e){throw new RuntimeException(e);}});
    need(entered.await(5,TimeUnit.SECONDS),"Workers did not gate");
    Hd2Movie queued=new Hd2Movie(clip("queued-generation",3),240,240);draw(queued,0);opens=NativeVideo.opens.get();
    GraphicsMemory133.apply(0);GraphicsMemory133.apply(2);gate.countDown();
    await(()->!(boolean)get(queued,"decoding"),"Stale queued job did not exit");
    need(NativeVideo.opens.get()==opens&&!queued.hasFrame(),"Stale queued job opened after re-enable");
    ready(queued,600);queued.close();drained();
  }
  static void portraits() throws Exception {
    GraphicsMemory133.apply(2);RemasteredArt.configure(root);
    clip("hd2/portrait/tmarine/tmafid00",3);clip("hd2/portrait/tmarine/tmatlk00",3);
    byte[] data=new byte[12];u32(data,0,1);u32(data,4,2);data[8]=100;
    NativePortrait p=new NativePortrait(new NativeArt(),data,new String[]{"tmarine/tmafid0","tmarine/tmatlk0"});
    p.selection(77);p.target(0,false);
    await(()->{p.draw(canvas,0,0,240,224,0,true,true);return ((Hd2Movie)get(p,"remastered")).hasFrame();},"Portrait did not load");
    Hd2Movie old=(Hd2Movie)get(p,"remastered");p.target(0,true);need(get(p,"previousHd")==old,"Talking change did not hold HD");
    GraphicsMemory133.apply(0);RemasteredArt.configure(null);p.refreshGraphics(new NativeArt());
    need(get(p,"previousHd")==null&&get(p,"remastered")==null&&!old.hasFrame(),"Classic kept stale held portrait");
    int draws=NativeArt.draws;p.draw(canvas,0,0,240,224,0,true,true);need(NativeArt.draws==draws+1,"Classic portrait missing");
    need((int)get(p,"selection")==77&&(boolean)get(p,"talking"),"Style change reset portrait identity");
    GraphicsMemory133.apply(2);RemasteredArt.configure(root);p.refreshGraphics(new NativeArt());draws=NativeArt.draws;
    final int classicDraws=draws;
    await(()->{p.draw(canvas,0,0,240,224,0,true,true);return ((Hd2Movie)get(p,"remastered")).hasFrame();},"Portrait did not resume HD");
    need(NativeArt.draws==classicDraws,"HD reload flashed Classic");
    GraphicsMemory133.trim();drained();
    await(()->{p.draw(canvas,0,0,240,224,0,true,true);return ((Hd2Movie)get(p,"remastered")).hasFrame();},"Trimmed portrait did not reload");
    need(NativeArt.draws==classicDraws,"Trimmed portrait flashed Classic");p.close();drained();
    need(NativeArt.opened==NativeArt.closed,"Classic portrait owner leaked");
    GraphicsMemory133.apply(0);RemasteredArt.configure(null);
  }
  public static void main(String[] args) throws Exception {
    root=new File(args[0]);root.mkdirs();policies();artwork();frameBudgets();inFlight();portraits();
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"peakJavaArtCacheBytes\":"+peakArt
      +",\"peakJavaMovieFramesBytes\":"+peakFrames+",\"peakJavaCompressedVideoBytes\":"+peakCompressed
      +",\"finalMovieFramesBytes\":"+bytes(Hd2Movie.class,"bufferBytes")+",\"finalCompressedVideoBytes\":"+bytes(Hd2Movie.class,"compressedBytes")+"}");
  }
}
