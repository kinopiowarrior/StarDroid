#!/usr/bin/env python3
"""Exercise the production Java presenter with deterministic Android/JNI fakes.

This tests host ownership, asynchronous frame handoff and cleanup behavior.
It does not claim that SurfaceTexture, HWUI or EGL ran on an Android device.
"""
import argparse
import json
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / 'app/src/main/java/org/openbw/androidtest'
JAVA = Path(os.environ.get('JAVA_HOME', '/usr/lib/jvm/java-21-openjdk-amd64')) / 'bin'

STUBS = {
'android/graphics/Canvas.java': '''package android.graphics;
public class Canvas { public final boolean hardware=true; }
''',
'android/os/SystemClock.java': '''package android.os;
public class SystemClock { public static long uptimeMillis(){return System.nanoTime()/1000000;} }
''',
'android/os/HandlerThread.java': '''package android.os;
import java.util.concurrent.LinkedBlockingQueue;
public class HandlerThread extends Thread {
 public final LinkedBlockingQueue<Runnable> queue=new LinkedBlockingQueue<>();
 public volatile boolean stopped;
 public HandlerThread(String name){super(name);setDaemon(true);}
 public void run(){while(!stopped)try{queue.take().run();}catch(InterruptedException ignored){}}
 public HandlerThread getLooper(){return this;}
 public boolean quitSafely(){stopped=true;interrupt();return true;}
}
''',
'android/os/Handler.java': '''package android.os;
public class Handler {
 private final HandlerThread thread;
 public Handler(HandlerThread thread){this.thread=thread;}
 public void post(Runnable action){thread.queue.add(action);}
}
''',
'android/os/Parcel.java': '''package android.os;
public class Parcel {
 public Object value; public boolean recycled;
 public static Parcel last;
 public static Parcel obtain(){return last=new Parcel();}
 public void setDataPosition(int value){if(value!=0)throw new AssertionError();}
 public void recycle(){recycled=true;}
}
''',
'android/graphics/SurfaceTexture.java': '''package android.graphics;
import android.os.Handler;
import org.openbw.androidtest.NativeProbe;
public class SurfaceTexture {
 public interface OnFrameAvailableListener { void onFrameAvailable(SurfaceTexture value); }
 public static SurfaceTexture last;
 private final Thread owner=Thread.currentThread();
 private OnFrameAvailableListener listener; private Handler handler;
 public int width,height,updates,published; public boolean released;
 public SurfaceTexture(int texture){last=this;if(texture!=7)throw new AssertionError();}
 public void setDefaultBufferSize(int w,int h){width=w;height=h;}
 public void setOnFrameAvailableListener(OnFrameAvailableListener callback){listener=callback;}
 public void setOnFrameAvailableListener(OnFrameAvailableListener callback,Handler h){listener=callback;handler=h;}
 public void publish(){handler.post(()->{
   try{Thread.sleep(8);}catch(InterruptedException ignored){}
   published++; OnFrameAvailableListener next=listener;if(next!=null)next.onFrameAvailable(this);
 });}
 public void updateTexImage(){if(Thread.currentThread()!=owner)throw new AssertionError("wrong GL thread");
   if(published<=updates)throw new AssertionError("latched stale frame");updates=published;}
 public void getTransformMatrix(float[] matrix){for(int i=0;i<16;i++)matrix[i]=i+updates*100;}
 public void release(){released=true;NativeProbe.events.add("texture");}
}
''',
'android/view/Surface.java': '''package android.view;
import android.graphics.Canvas;
import android.graphics.SurfaceTexture;
import android.os.Parcel;
import org.openbw.androidtest.NativeProbe;
public class Surface {
 public static boolean failNew,failRelease,suppressFrame;
 public static Surface last; public boolean released,hardware,valid=true; public Surface copiedFrom;
 private SurfaceTexture texture;
 public Surface(){}
 public Surface(SurfaceTexture value){if(failNew)throw new OutOfMemoryError("injected UI allocation");texture=value;last=this;}
 public boolean isValid(){return valid&&!released;}
 public Canvas lockHardwareCanvas(){if(released)throw new IllegalStateException();hardware=true;return new Canvas();}
 public void unlockCanvasAndPost(Canvas canvas){if(texture!=null&&!suppressFrame)texture.publish();}
 public void release(){released=true;NativeProbe.events.add("surface");if(failRelease)throw new IllegalStateException("injected release");}
 public void writeToParcel(Parcel parcel,int flags){if(flags!=0)throw new AssertionError("holder reference transferred");parcel.value=this;}
 public static final Creator CREATOR=new Creator();
 public static class Creator {
   public Surface createFromParcel(Parcel parcel){Surface result=new Surface();result.copiedFrom=(Surface)parcel.value;
     result.valid=result.copiedFrom.valid;last=result;return result;}
 }
}
''',
'org/openbw/androidtest/NativeProbe.java': '''package org.openbw.androidtest;
import android.view.Surface;
import java.util.*;
public class NativeProbe {
 public static final List<String> events=Collections.synchronizedList(new ArrayList<>());
 public static int opened,closed,steps,presents,worldReleases,hdTrims; public static float[] matrix; public static boolean grayscale; public static String error="";
 public static long nativeOpen(Surface surface){opened++;return opened;}
 public static int nativeTexture(long handle){return 7;}
 public static void nativeMakeCurrent(long handle){if(handle==0)throw new IllegalStateException();}
 public static void nativeReleaseWorld(long handle){nativeMakeCurrent(handle);worldReleases++;}
 public static void nativeTrimHdResources(long handle){nativeMakeCurrent(handle);hdTrims++;}
 public static void nativePresent(long handle,float[] transform,boolean world,int width,int bottom,boolean smooth,boolean paused){
   if(handle==0)throw new AssertionError();matrix=transform.clone();grayscale=paused;presents++;}
 public static void nativeClose(long handle){closed++;events.add("native");}
 public static boolean nativeFrameGpu(int count,double time){steps+=count;return false;}
 public static String nativeRendererError(){String value=error;error="";return value;}
}
''',
'org/openbw/androidtest/GpuPresenter132Test.java': '''package org.openbw.androidtest;
import android.graphics.*;
import android.view.Surface;
import android.os.Parcel;
import java.util.*;
import java.util.concurrent.atomic.AtomicReference;
public class GpuPresenter132Test {
 static int assertions;
 static void check(boolean good,String label){assertions++;if(!good)throw new AssertionError(label);}
 static void expect(Class<? extends Throwable> type,Runnable action,String label){
   assertions++;try{action.run();}catch(Throwable failure){if(type.isInstance(failure))return;throw new AssertionError(label,failure);}
   throw new AssertionError(label+" did not fail");}
 public static void main(String[] args)throws Exception {
   Surface display=new Surface();
   GpuPresenter132 gpu=new GpuPresenter132(display,1920,1080);
   SurfaceTexture texture=SurfaceTexture.last;
   check(texture.width==1920&&texture.height==1080,"physical size");
   for(int frame=0;frame<12;frame++){
     Canvas canvas=gpu.lockCanvas(frame%2==0?1920:1280,720);
     check(canvas.hardware,"hardware UI retained");
     gpu.unlockCanvas(canvas);gpu.present(frame%2==0,640,376,true,frame%2==1);
     check(NativeProbe.grayscale==(frame%2==1),"pause flag forwarded to compositor");
     check(texture.updates==frame+1,"fresh asynchronous frame");
     check(NativeProbe.matrix[0]==(frame+1)*100&&NativeProbe.matrix[15]==(frame+1)*100+15,"surface matrix retained");
   }
   AtomicReference<Throwable> wrong=new AtomicReference<>();
   Thread other=new Thread(()->{try{gpu.lockCanvas(640,480);}catch(Throwable failure){wrong.set(failure);}});other.start();other.join();
   check(wrong.get() instanceof IllegalStateException,"thread ownership");
   NativeProbe.error="forced failure";
   check(!GpuPresenter132.frame(5,123)&&NativeProbe.steps==5,"step argument passed once");
   check(GpuPresenter132.takeRendererError().equals("forced failure")&&GpuPresenter132.takeRendererError().isEmpty(),"one shot renderer error");
   gpu.releaseWorld();
   check(NativeProbe.worldReleases==1&&NativeProbe.steps==5&&NativeProbe.closed==0,"CPU selection releases only world resources");
   gpu.trimHdResources();
   check(NativeProbe.hdTrims==1&&NativeProbe.steps==5&&NativeProbe.closed==0&&NativeProbe.worldReleases==1,
     "HD trim preserves EGL and simulation");
   Canvas retained=gpu.lockCanvas(1920,1080);gpu.unlockCanvas(retained);gpu.present(false,640,376,true,false);
   check(texture.updates==13,"UI presenter survives world release");
   NativeProbe.events.clear();gpu.close();gpu.close();
   check(NativeProbe.events.equals(Arrays.asList("surface","texture","native")),"idempotent ordered cleanup");
   check(display.isValid(),"holder surface retained");
   expect(IllegalStateException.class,()->gpu.lockCanvas(640,480),"closed presenter rejected");
   expect(IllegalStateException.class,gpu::releaseWorld,"closed world release rejects stale handle");
   expect(IllegalStateException.class,gpu::trimHdResources,"closed HD trim rejects stale handle");

   NativeProbe.events.clear();Surface.failNew=true;int closed=NativeProbe.closed;
   expect(OutOfMemoryError.class,()->new GpuPresenter132(display,640,480),"constructor allocation failure");
   Surface.failNew=false;
   check(NativeProbe.closed==closed+1&&SurfaceTexture.last.released,"failed construction releases EGL and consumer");

   GpuPresenter132 broken=new GpuPresenter132(display,640,480);
   NativeProbe.events.clear();Surface.failRelease=true;closed=NativeProbe.closed;
   expect(IllegalStateException.class,broken::close,"producer release failure");Surface.failRelease=false;
   check(NativeProbe.closed==closed+1&&SurfaceTexture.last.released,"cleanup continues after failure");
   broken.close();check(NativeProbe.closed==closed+1,"failed cleanup remains idempotent");

   GpuPresenter132 stalled=new GpuPresenter132(display,640,480);Surface.suppressFrame=true;
   Canvas canvas=stalled.lockCanvas(640,480);long start=System.nanoTime();
   expect(IllegalStateException.class,()->stalled.unlockCanvas(canvas),"missing frame timeout");
   check((System.nanoTime()-start)/1000000<1600,"bounded callback timeout");
   Surface.suppressFrame=false;stalled.close();

   LegacyCanvas132 legacy=new LegacyCanvas132(display);Surface owned=Surface.last;
   check(owned!=display&&owned.copiedFrom==display&&Parcel.last.recycled,"owned fallback reference");
   Canvas fallback=legacy.lockCanvas();legacy.unlockCanvas(fallback);
   check(owned.hardware&&!display.hardware,"holder never acquires HWUI producer");
   legacy.close();legacy.close();check(owned.released&&display.isValid(),"only fallback connection released");
   display.valid=false;expect(IllegalStateException.class,()->new LegacyCanvas132(display),"invalid fallback surface");
   check(Surface.last.released&&Parcel.last.recycled,"invalid fallback cleanup");
   System.out.println("{\\"assertions\\":"+assertions+",\\"passed\\":true,\\"androidDeviceExecuted\\":false}");
 }
}
'''
}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--report', type=Path, default=ROOT/'validation/gpu-presenter133.json')
    args = parser.parse_args()
    native_presenter = ROOT / 'native/gpu_presenter132.cpp'
    bound = [APP / 'GpuPresenter132.java', APP / 'LegacyCanvas132.java', native_presenter, Path(__file__).resolve()]
    before = {str(p.relative_to(ROOT)): hashlib.sha256(p.read_bytes()).hexdigest() for p in bound}
    # Android's window EGL setup cannot execute on this host. Keep its explicit
    # byte-preserving context policy source-checked against the real GL tests,
    # which disable dithering before running either production renderer.
    setup = native_presenter.read_text().split('  void open(', 1)[1].split('  GLuint texture()', 1)[0]
    current = setup.index('eglMakeCurrent(display_, surface_, surface_, context_)')
    dither = setup.index('glDisable(GL_DITHER);')
    initialized = setup.index('composition_.initialize();')
    if not current < dither < initialized or 'glEnable(GL_DITHER)' in setup:
        raise AssertionError('Production EGL setup must disable dithering after activation and before rendering')
    trim = native_presenter.read_text().split('  void trim_hd_resources()', 1)[1].split('  void present(', 1)[0]
    if trim.index('make_current();') > trim.index('stardroid::gpu::trim_hd_resources();'):
        raise AssertionError('HD trim must activate the owning EGL context first')
    with tempfile.TemporaryDirectory(prefix='stardroid-gpu-presenter133-') as temporary:
        stage = Path(temporary)
        for name, content in STUBS.items():
            path = stage / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(content)
        source = (APP / 'GpuPresenter132.java').read_text()
        replacements = {
            'nativeOpen': ('Surface display', 'display'),
            'nativeTexture': ('long handle', 'handle'),
            'nativeMakeCurrent': ('long handle', 'handle'),
            'nativeReleaseWorld': ('long handle', 'handle'),
            'nativeTrimHdResources': ('long handle', 'handle'),
            'nativePresent': ('long handle, float[] transform, boolean world, int logicalWidth, int worldBottom, boolean smooth, boolean grayscale', 'handle, transform, world, logicalWidth, worldBottom, smooth, grayscale'),
            'nativeClose': ('long handle', 'handle'),
            'nativeFrameGpu': ('int steps, double milliseconds', 'steps, milliseconds'),
            'nativeRendererError': ('', ''),
        }
        for name, (arguments, call) in replacements.items():
            pattern = r'private static native (\w+) ' + name + r'\([^;]+?\);' if arguments else r'private static native (\w+) ' + name + r'\(\);'
            match = re.search(pattern, source, re.DOTALL)
            if not match:
                raise AssertionError(f'JNI boundary changed: {name}')
            returns = match[1]
            body = ('' if returns == 'void' else 'return ') + f'NativeProbe.{name}({call});'
            source = source[:match.start()] + f'private static {returns} {name}({arguments}) {{{body}}}' + source[match.end():]
        (stage / 'org/openbw/androidtest/GpuPresenter132.java').write_text(source)
        shutil.copyfile(APP / 'LegacyCanvas132.java', stage / 'org/openbw/androidtest/LegacyCanvas132.java')
        subprocess.run([str(JAVA / 'javac'), '-d', str(stage / 'classes')] + [str(p) for p in stage.rglob('*.java')], check=True)
        output = subprocess.check_output([str(JAVA / 'java'), '-cp', str(stage / 'classes'), 'org.openbw.androidtest.GpuPresenter132Test'], text=True)
        report = json.loads(output.strip().splitlines()[-1])
        report['scope'] = 'Production Java helpers with Android/JNI fakes; real asynchronous callback thread, error injection, owned fallback connection, cleanup and physical sizing. Native EGL initialization is source-checked only for disabling dithering after context activation and before rendering; the Android native presenter is not executed by this test.'
        report['nativeSetupSourceChecks'] = {'ditherDisabledBeforeRendering': True, 'owningContextBeforeHdTrim': True}
        after = {str(p.relative_to(ROOT)): hashlib.sha256(p.read_bytes()).hexdigest() for p in bound}
        if after != before:
            raise AssertionError('Presenter sources changed during validation')
        report['sourceSha256'] = before
        report['physicalAndroidTested'] = False
        target = args.report
        target.parent.mkdir(exist_ok=True)
        target.write_text(json.dumps(report, indent=2) + '\n')
        print(json.dumps(report, indent=2))

if __name__ == '__main__':
    main()
