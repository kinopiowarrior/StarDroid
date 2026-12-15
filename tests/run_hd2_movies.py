#!/usr/bin/env python3
"""Exercise the production asynchronous WebM adapter without Android codec dependencies."""
import argparse, hashlib, json, shutil, subprocess, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
STUBS={
'android/graphics/Bitmap.java':'''package android.graphics; public class Bitmap {public enum Config {ARGB_8888} public static Bitmap createBitmap(int w,int h,Config c){return new Bitmap(w,h);} final int w,h; public Bitmap(int w,int h){this.w=w;this.h=h;} public int getWidth(){return w;}public int getHeight(){return h;}public int getAllocationByteCount(){return w*h*4;}public boolean recycled;public void recycle(){recycled=true;} public static Bitmap createScaledBitmap(Bitmap b,int w,int h,boolean filter){return new Bitmap(w,h);}}''',
'android/graphics/Paint.java':'package android.graphics; public class Paint {}',
'android/graphics/RectF.java':'package android.graphics; public class RectF {public RectF(float a,float b,float c,float d){}}',
'android/graphics/Canvas.java':'package android.graphics; public class Canvas {public int draws;public Bitmap last;public void drawBitmap(Bitmap b,Object src,RectF dest,Paint p){draws++;last=b;}}',
'android/os/Build.java':'package android.os;public class Build {public static class VERSION {public static int SDK_INT=35;}}',
'android/util/Log.java':'package android.util;public class Log {public static int w(String a,String b,Throwable t){return 0;}}',
'org/openbw/androidtest/NativeArt.java':'package org.openbw.androidtest;final class NativeArt {static android.graphics.Paint bitmapPaint(android.graphics.Paint p){return p;}}',
'android/media/MediaMetadataRetriever.java':'''package android.media;
import android.graphics.Bitmap;import java.util.concurrent.*;import java.util.concurrent.atomic.*;
public class MediaMetadataRetriever {
 public static final int METADATA_KEY_VIDEO_WIDTH=1,METADATA_KEY_VIDEO_HEIGHT=2,METADATA_KEY_DURATION=3,METADATA_KEY_CAPTURE_FRAMERATE=4,OPTION_CLOSEST=3;
 public static final AtomicInteger calls=new AtomicInteger(),opens=new AtomicInteger(),active=new AtomicInteger(),peak=new AtomicInteger();
 public static final CountDownLatch entered=new CountDownLatch(1),gate=new CountDownLatch(1);
 public static volatile CountDownLatch slowGate,slowEntered;
 public static volatile boolean wrongThread;public static volatile long time;String path;
 public MediaMetadataRetriever(){opens.incrementAndGet();int n=active.incrementAndGet();peak.accumulateAndGet(n,Math::max);check();}
 static void check(){if(!Thread.currentThread().getName().startsWith("StarDroid WebM"))wrongThread=true;}
 public void setDataSource(String p){check();path=p;if(p.contains("broken"))throw new IllegalArgumentException();}
 public String extractMetadata(int key){check();if(key==1||key==2)return path.contains("oversized")?"5000":"240";return key==3?"1000":"10";}
 public Bitmap getScaledFrameAtTime(long t,int opt,int w,int h){check();entered.countDown();try{gate.await();}catch(InterruptedException e){throw new RuntimeException(e);} if(path.contains("large-inflight")){slowEntered.countDown();try{slowGate.await();}catch(InterruptedException e){throw new RuntimeException(e);}}if(path.contains("large-throw"))throw new IllegalArgumentException("frame failure");calls.incrementAndGet();time=t;return new Bitmap(w,h);}
 public Bitmap getFrameAtTime(long t,int opt){return getScaledFrameAtTime(t,opt,240,240);}
 public void release(){check();active.decrementAndGet();}
}''',
 'org/openbw/androidtest/NativeVideo.java':'''package org.openbw.androidtest;
import android.media.MediaMetadataRetriever;import android.graphics.Bitmap;import java.util.concurrent.*;import java.util.concurrent.atomic.*;
final class NativeVideo {
 static final AtomicLong next=new AtomicLong();static final ConcurrentHashMap<Long,MediaMetadataRetriever> readers=new ConcurrentHashMap<>();
 static long open(String path){MediaMetadataRetriever r=new MediaMetadataRetriever();try{r.setDataSource(path);long id=next.incrementAndGet();readers.put(id,r);return id;}catch(RuntimeException e){r.release();throw e;}}
 static int[] info(long id){MediaMetadataRetriever r=readers.get(id);return new int[]{Integer.parseInt(r.extractMetadata(1)),Integer.parseInt(r.extractMetadata(2)),Integer.parseInt(r.extractMetadata(3)),100};}
 static void frame(long id,long t,Bitmap b){readers.get(id).getScaledFrameAtTime(t*1000,3,b.getWidth(),b.getHeight());}
 static void close(long id){MediaMetadataRetriever r=readers.remove(id);if(r!=null)r.release();}
}''',
'org/openbw/androidtest/Hd2MovieTest.java':'''package org.openbw.androidtest;
import android.graphics.*;import android.media.MediaMetadataRetriever;import java.nio.file.*;import java.io.*;import java.lang.reflect.*;import java.util.concurrent.*;
public class Hd2MovieTest {
 static int checks;static void check(boolean b,String text){checks++;if(!b)throw new AssertionError(text);}
 static void await(java.util.function.BooleanSupplier value)throws Exception{long end=System.nanoTime()+TimeUnit.SECONDS.toNanos(5);while(!value.getAsBoolean()&&System.nanoTime()<end)Thread.sleep(5);check(value.getAsBoolean(),"async completion");}
 static File file(String n)throws Exception{Path p=Files.createTempFile(n,".webm");Files.write(p,new byte[]{1,2,3});return p.toFile();}
 public static void main(String[]args)throws Exception {
  Canvas canvas=new Canvas();Paint paint=new Paint();Hd2Movie movie=new Hd2Movie(file("normal"),480,480);
  check(MediaMetadataRetriever.entered.await(5,TimeUnit.SECONDS),"worker started");
  long start=System.nanoTime();check(!movie.draw(canvas,0,0,60,56,0,false,paint),"classic until frame ready");
  check(System.nanoTime()-start<TimeUnit.MILLISECONDS.toNanos(100),"render is nonblocking");
  for(int i=0;i<100;i++)movie.draw(canvas,0,0,60,56,100+i,true,paint);
  check(MediaMetadataRetriever.calls.get()==0,"inflight request coalesced");
  MediaMetadataRetriever.gate.countDown();await(()->movie.draw(canvas,0,0,60,56,0,false,paint));
  int calls=MediaMetadataRetriever.calls.get();for(int i=0;i<100;i++)check(movie.draw(canvas,0,0,60,56,0,false,paint),"paused cached frame");
  check(MediaMetadataRetriever.calls.get()==calls,"paused frames do not decode again");
  movie.draw(canvas,0,0,60,56,1200,true,paint);await(()->MediaMetadataRetriever.time==200000);
  check(movie.durationMs()==1000,"duration loaded");check(!MediaMetadataRetriever.wrongThread,"all codec work stays off drawing thread");
  movie.close();check(!movie.draw(canvas,0,0,60,56,0,false,paint),"closed movie never draws");
  Hd2Movie bad=new Hd2Movie(file("broken"),120,112);await(bad::failed);check(!bad.draw(canvas,0,0,1,1,0,false,paint),"unsupported codec falls back");bad.close();
  Hd2Movie huge=new Hd2Movie(file("oversized"),120,112);await(huge::failed);huge.close();
  for(int i=0;i<12;i++){Hd2Movie next=new Hd2Movie(file("other"),120,112);await(()->next.draw(canvas,0,0,60,56,0,false,paint));next.close();}
  check(MediaMetadataRetriever.peak.get()<=4,"decoder pool bounded across changing clips");
  int retained=MediaMetadataRetriever.active.get();File big=file("large-idle");try(RandomAccessFile f=new RandomAccessFile(big,"rw")){f.setLength(9L<<20);}
  Hd2Movie cinematic=new Hd2Movie(big,480,480);await(()->cinematic.draw(canvas,0,0,320,200,0,false,paint));Bitmap retainedFrame=canvas.last;cinematic.close();await(()->MediaMetadataRetriever.active.get()==retained);check(!retainedFrame.recycled,"submitted frame remains valid after close");
  MediaMetadataRetriever.slowGate=new CountDownLatch(1);MediaMetadataRetriever.slowEntered=new CountDownLatch(2);
  File inflight=file("large-inflight");try(RandomAccessFile f=new RandomAccessFile(inflight,"rw")){f.setLength(9L<<20);}
  Hd2Movie pending=new Hd2Movie(inflight,480,480),pending2=new Hd2Movie(inflight,480,480);check(MediaMetadataRetriever.slowEntered.await(5,TimeUnit.SECONDS),"large decode in progress");
  long closing=System.nanoTime();pending.close();pending2.close();check(System.nanoTime()-closing<TimeUnit.MILLISECONDS.toNanos(100),"closing cinematic never waits for codec");
  int opened=MediaMetadataRetriever.opens.get();Hd2Movie queued=new Hd2Movie(big,480,480);queued.close();
  MediaMetadataRetriever.slowGate.countDown();await(()->MediaMetadataRetriever.active.get()==retained);check(MediaMetadataRetriever.opens.get()==opened,"closed queued movie never opens a decoder");
  File broken=file("large-throw");try(RandomAccessFile f=new RandomAccessFile(broken,"rw")){f.setLength(9L<<20);}
  Hd2Movie failing=new Hd2Movie(broken,480,480);await(failing::failed);await(()->MediaMetadataRetriever.active.get()==retained);failing.close();
  Field field=Hd2Movie.class.getDeclaredField("cacheBytes");field.setAccessible(true);check(field.getLong(null)==0,"closing movies releases cached frames");
  System.out.println("PASS "+checks+" WebM scheduling, fallback and lifecycle checks");
 }
}'''
}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path);p.add_argument('--output',type=Path);p.add_argument('--report',type=Path);a=p.parse_args()
 out=a.output or Path(tempfile.mkdtemp(prefix='stardroid-hd2-movies-'));out.mkdir(parents=True,exist_ok=True)
 for path,body in STUBS.items():dest=out/'src'/path;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_text(body)
 java=lambda tool:str(a.java_home/'bin'/tool) if a.java_home else shutil.which(tool) or tool
 classes=out/'classes';classes.mkdir(exist_ok=True)
 # Replace only the JNI boundary with the controlled host codec adapter. The
 # production scheduling, caching, fallback and lifecycle code runs unchanged.
 production=(ROOT/'app/src/main/java/org/openbw/androidtest/Hd2Movie.java').read_text()
 bindings={
 'private static native long nativeOpen(String path);':'private static long nativeOpen(String path){return NativeVideo.open(path);}',
 'private static native int[] nativeInfo(long handle);':'private static int[] nativeInfo(long handle){return NativeVideo.info(handle);}',
 'private static native void nativeFrame(long handle, long timeMs, Bitmap bitmap);':'private static void nativeFrame(long handle,long timeMs,Bitmap bitmap){NativeVideo.frame(handle,timeMs,bitmap);}',
 'private static native void nativeClose(long handle);':'private static void nativeClose(long handle){NativeVideo.close(handle);}'
 }
 for original,replacement in bindings.items():
  assert production.count(original)==1,original
  production=production.replace(original,replacement)
 (out/'src/org/openbw/androidtest/Hd2Movie.java').write_text(production)
 sources=sorted((out/'src').rglob('*.java'))
 results=[]
 for cmd in ([java('javac'),'--release','8','-d',str(classes),*map(str,sources)],[java('java'),'-cp',str(classes),'org.openbw.androidtest.Hd2MovieTest']):
  r=subprocess.run(cmd,capture_output=True,text=True,timeout=60);print(r.stdout+r.stderr,end='');results.append({'exitCode':r.returncode,'output':r.stdout+r.stderr})
  if r.returncode:break
 report={'passed':len(results)==2 and all(r['exitCode']==0 for r in results),'physicalAndroidTested':False,'limits':['Uses controlled JNI codec boundary adapters. The software VP9 decoder is validated separately by run_hd2_webm.py.'],'steps':results}
 report['sourceSha256']={name:hashlib.sha256((ROOT/name).read_bytes()).hexdigest() for name in ['app/src/main/java/org/openbw/androidtest/Hd2Movie.java', 'tests/run_hd2_movies.py']}
 if a.report:a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
 return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
