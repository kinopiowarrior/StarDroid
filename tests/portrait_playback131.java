package org.openbw.androidtest;
import android.graphics.*;
import java.io.*;
import java.lang.reflect.*;
import java.nio.*;
import java.util.*;
import java.util.concurrent.*;

/** Real imported portrait clips through the unmodified Java owner and JNI decoder. */
public class PortraitPlayback131 {
  static int checks,presented,pendingDraws;static PrintWriter trace;static final Canvas canvas=new Canvas();
  static final Set<String> clips=new TreeSet<>();static final Set<Long> rasters=new HashSet<>();
  static void need(boolean value,String why){checks++;if(!value)throw new AssertionError(why);}
  static Field field(Class<?> type,String name)throws Exception{Field f=type.getDeclaredField(name);f.setAccessible(true);return f;}
  static Object get(Object owner,String name)throws Exception{return field(owner.getClass(),name).get(owner);}
  static void set(Object owner,String name,Object value)throws Exception{field(owner.getClass(),name).set(owner,value);}
  static Hd2Movie current(NativePortrait portrait)throws Exception{return (Hd2Movie)get(portrait,"remastered");}
  static long budget(String name)throws Exception{return field(Hd2Movie.class,name).getLong(null);}
  static Map<?,?> sessions()throws Exception{return (Map<?,?>)field(Hd2Movie.class,"SESSIONS").get(null);}
  interface Condition{boolean test()throws Exception;}
  static void await(Condition test,String message)throws Exception{long end=System.nanoTime()+20_000_000_000L;while(!test.test()&&System.nanoTime()<end)Thread.sleep(2);need(test.test(),message);}
  static long hash(Bitmap bitmap){ByteBuffer b=bitmap.buffer.duplicate();long hash=0xcbf29ce484222325L;while(b.hasRemaining()){hash^=b.get()&255;hash*=1099511628211L;}return hash;}
  static Bitmap draw(NativePortrait p,double elapsed)throws Exception{set(p,"elapsed",elapsed);canvas.last=null;p.draw(canvas,0,0,240,224,2000,true,true);return canvas.last;}
  static long target(Hd2Movie m,long time)throws Exception{int interval=field(Hd2Movie.class,"interval").getInt(m);long duration=m.durationMs();return duration>0?Math.min(time,duration-1)/interval*interval:-1;}
  static Bitmap ready(NativePortrait p,long time,String stage)throws Exception{
    Hd2Movie expected=current(p);need(expected!=null,"Missing HD owner: "+stage);
    await(()->{Bitmap b=draw(p,time);return current(p)==expected&&!expected.failed()&&b!=null&&b.stamp==target(expected,time);},"Real portrait did not settle: "+stage);
    Bitmap frame=canvas.last;long hash=hash(frame);int nonzero=0;ByteBuffer pixels=frame.buffer.duplicate();while(pixels.hasRemaining())if(pixels.get()!=0)nonzero++;
    need(nonzero>frame.getWidth()*frame.getHeight(),"Actual portrait is blank: "+stage);
    String clip=((File)get(expected,"file")).getPath();clips.add(clip);rasters.add(hash);presented++;
    trace.println("{\"stage\":\""+stage+"\",\"clip\":\""+clip.replace("\\","/")+"\",\"stamp\":"+frame.stamp+",\"width\":"+frame.getWidth()+",\"height\":"+frame.getHeight()+",\"hash\":\""+Long.toHexString(hash)+"\"}");
    return frame;
  }
  static void drain(int failedOpens)throws Exception{
    await(()->sessions().isEmpty()&&budget("bufferBytes")==0&&budget("compressedBytes")==0,"Portrait resources did not drain");
    long[] counts=MenuLayers131.counters();need(counts[0]-failedOpens==counts[1],"Successful JNI sessions leaked");
  }
  static final class Block implements AutoCloseable {
    final CountDownLatch ready=new CountDownLatch(2),gate=new CountDownLatch(1);
    Block()throws Exception{ExecutorService pool=(ExecutorService)field(Hd2Movie.class,"WORKERS").get(null);for(int i=0;i<2;i++)pool.execute(()->{ready.countDown();try{gate.await();}catch(InterruptedException e){throw new RuntimeException(e);}});need(ready.await(5,TimeUnit.SECONDS),"Workers not gated");}
    public void close(){gate.countDown();}
  }
  static void u32(byte[] data,int at,int value){for(int i=0;i<4;i++)data[at+i]=(byte)(value>>>(8*i));}
  public static void main(String[] args)throws Exception{
    System.load(args[0]);RemasteredArt.root=new File(args[1]);trace=new PrintWriter(args[2]);
    String[] names={"tmarine/tmafid0","tmarine/tmatlk0","pdragoon/pdrfid0","pdragoon/pdrtlk0"};
    byte[] data=new byte[24];u32(data,0,1);u32(data,4,3);u32(data,8,2);u32(data,12,4);data[16]=data[17]=100;
    NativeBridge.graphics[0]=0;NativeBridge.graphics[1]=1;
    NativePortrait p=new NativePortrait(new NativeArt(),data,names);((Random)get(p,"random")).setSeed(131);
    p.selection(100);p.target(0,false);Bitmap idle=ready(p,0,"marine-idle0");ready(p,400,"marine-idle0-next-frame");
    need(NativeArt.opened==0&&NativeArt.draws==0,"Valid HD opened Classic decoder");
    // Exercise real weighted idle variants through the ordinary end-of-clip path.
    for(int variant=1;variant<=3;variant++){
      for(int i=0;i<4;i++)data[(8+i)*2]=(byte)(i==variant?100:0);
      Hd2Movie old=current(p);Bitmap previous=draw(p,400);double duration=old.durationMs();draw(p,duration);
      need((int)get(p,"variant")==variant,"Weighted idle variant was not selected");need(get(p,"previousHd")==old,"Idle change discarded retained HD");
      await(()->!sessions().containsKey(old),"Held idle variant kept its native decoder");need(old.hasFrame(),"Held idle variant lost its picture");
      ready(p,0,"marine-idle"+variant);ready(p,400,"marine-idle"+variant+"-next-frame");need(get(p,"previousHd")==null,"Superseded idle frame retained");
    }
    // Both workers are deliberately gated, making the pending-variant assertion deterministic.
    Bitmap held=ready(p,0,"marine-before-talk");long heldHash=hash(held);Hd2Movie old=current(p);
    try(Block block=new Block()){
      p.target(0,true);need(get(p,"previousHd")==old,"Talking transition lost HD owner");
      for(int i=0;i<12;i++){Bitmap b=draw(p,0);need(b==held&&hash(b)==heldHash,"Pending talk flashed Classic or wrong picture");pendingDraws++;}
      need(NativeArt.opened==0,"Pending valid HD opened Classic");
    }
    ready(p,0,"marine-talk0");
    Set<Integer> talks=new HashSet<>();talks.add((int)get(p,"variant"));
    for(int i=0;i<8&&talks.size()<3;i++){
      int before=(int)get(p,"variant");draw(p,current(p).durationMs());int next=(int)get(p,"variant");need(next!=before,"Talking variant repeated immediately");talks.add(next);ready(p,0,"marine-talk"+next);
    }
    need(talks.size()==3,"Actual talking variants not all visited");
    // Switching to a different portrait graphic must never reuse the previous unit's face.
    try(Block block=new Block()){
      p.selection(200);p.target(1,false);need(get(p,"previousHd")==null,"Different graphic retained old unit");
      for(int i=0;i<8;i++){need(draw(p,0)==null,"Different graphic displayed stale portrait");pendingDraws++;}
      need(NativeArt.opened==0,"New valid HD portrait opened Classic");
    }
    ready(p,0,"dragoon-idle0");ready(p,400,"dragoon-idle0-next-frame");p.target(1,true);ready(p,0,"dragoon-talk0");
    need(NativeArt.opened==0&&NativeArt.draws==0,"Valid repeated HD playback used Classic");
    p.target(0,false);Bitmap beforeMissing=ready(p,0,"marine-before-missing-variant");long missingHash=hash(beforeMissing);
    RemasteredArt.hidden.add("hd2/portrait/tmarine/");p.target(0,true);need(current(p)==null,"Missing optional variant invented a decoder");
    for(int i=0;i<6;i++)need(hash(draw(p,0))==missingHash,"Missing next variant dropped valid held HD");need(NativeArt.draws==0,"Missing variant flashed Classic");
    RemasteredArt.hidden.clear();p.target(0,false);ready(p,0,"marine-after-missing-variant");
    // Corrupt the next optional clip mapping: the last valid HD frame stays visible.
    p.target(0,false);Bitmap good=ready(p,0,"marine-before-bad-talk");long goodHash=hash(good);
    File bad=new File(args[3],"bad-talk.webm");try(FileOutputStream out=new FileOutputStream(bad)){out.write(new byte[]{1,2,3});}
    RemasteredArt.overrides.put("hd2/portrait/tmarine/tmatlk00.webm",bad);p.target(0,true);Hd2Movie broken=current(p);
    await(()->{Bitmap b=draw(p,0);need(b!=null&&hash(b)==goodHash,"Corrupt next clip dropped held HD");return broken.failed();},"Corrupt WebM did not fail");
    need(NativeArt.draws==0,"Corrupt next variant flashed Classic over held HD");
    RemasteredArt.overrides.clear();p.target(0,false);ready(p,0,"marine-recovered");
    // The real decoded display remains intact when its owner reports a later failure.
    Hd2Movie failed=current(p);await(()->!(boolean)get(failed,"decoding"),"Decode still active before fault injection");
    Bitmap intact=draw(p,0);long intactHash=hash(intact);int classicBefore=NativeArt.opened;set(failed,"failed",true);
    for(int i=0;i<8;i++){Bitmap b=draw(p,0);need(b==intact&&hash(b)==intactHash,"Failure after display lost actual HD raster");}
    need(NativeArt.opened==classicBefore,"Failure with intact HD opened Classic");
    // Mode/EUD refresh discards held frames; re-enabling does not reset identity or timeline.
    double elapsed=237;set(p,"elapsed",elapsed);int variant=(int)get(p,"variant");Object identity=get(p,"selection");
    RemasteredArt.enabled=false;p.refreshGraphics(new NativeArt());need(current(p)==null&&get(p,"previousHd")==null,"Classic mode retained HD owner");
    draw(p,elapsed);need(NativeArt.draws==1,"Classic mode did not use original decoder");need((double)get(p,"elapsed")==elapsed&&(int)get(p,"variant")==variant&&get(p,"selection").equals(identity),"Mode toggle changed portrait state");
    RemasteredArt.enabled=true;p.refreshGraphics(new NativeArt());ready(p,237,"marine-after-mode-toggle");
    // Disable while new HD is queued, then close: queued work cannot resurrect the old graphics.
    try(Block block=new Block()){
      p.target(0,true);draw(p,0);RemasteredArt.enabled=false;p.refreshGraphics(new NativeArt());
      need(current(p)==null&&get(p,"previousHd")==null,"Toggle during pending retained HD");p.close();
    }
    drain(1);need(NativeArt.opened==NativeArt.closed,"Classic fallback owner leaked");
    RemasteredArt.enabled=true;NativePortrait closePending=new NativePortrait(new NativeArt(),data,names);
    try(Block block=new Block()){closePending.target(1,false);draw(closePending,0);closePending.close();}
    drain(1);trace.close();need(clips.size()>=9&&rasters.size()>=4,"Actual clip/raster coverage too small");
    long[] counts=MenuLayers131.counters();
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"presentedFrames\":"+presented+",\"distinctClips\":"+clips.size()+",\"distinctRasters\":"+rasters.size()+",\"pendingDraws\":"+pendingDraws+",\"nativeOpenAttempts\":"+counts[0]+",\"nativeCloses\":"+counts[1]+",\"deliberateNativeOpenFailures\":1,\"nativeFrames\":"+counts[2]+",\"classicFallbackOpens\":"+NativeArt.opened+",\"classicFallbackCloses\":"+NativeArt.closed+",\"finalBufferBytes\":"+budget("bufferBytes")+",\"finalCompressedBytes\":"+budget("compressedBytes")+"}");
  }
}
