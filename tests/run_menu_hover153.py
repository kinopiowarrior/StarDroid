#!/usr/bin/env python3
"""Run real menu scheduling/async ownership with controlled codec latency and original BIN bounds."""
from pathlib import Path
import argparse, hashlib, json, os, re, subprocess, struct, zipfile
from run_menu_layers131 import STUBS
from run_map_details92 import extract_method
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def block(text,token):
 at=text.index(token);return extract_method(text,re.search(re.escape(token),text))
def method(text,name):
 m=re.search(r'(?m)^  (?:(?:private|public|protected|static|final) +)*[\w.<>\[\]]+ +'+name+r'\([^)]*\) *\{',text)
 if not m:raise ValueError(name)
 return extract_method(text,m)
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--report',type=Path,default=ROOT/'validation/menu-hover153.json');p.add_argument('--tested-build',type=int,default=153);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'build-native/menu-hover153/check');p.add_argument('--baseline-source',type=Path,default=ROOT.parent/'deliverables-1.8.10/StarDroid-1.8.10-source.zip');p.add_argument('--demo-assets',type=Path,default=ROOT/'build-native/hover153/private');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);src=out/'src';classes=out/'classes';classes.mkdir(exist_ok=True)
 art=(SRC/'NativeArt.java').read_text();movie=block(art,'  static final class Movie implements AutoCloseable {');glue=(SRC/'NativeGlue.java').read_text()
 adapters=dict(STUBS)
 adapters['android/graphics/Bitmap.java']=adapters['android/graphics/Bitmap.java'].replace('public int getWidth()', 'public int getDensity(){return 160;}public int getWidth()')
 adapters['android/graphics/Canvas.java']=adapters['android/graphics/Canvas.java'].replace('public Canvas(){}','public Canvas(){}public int getDensity(){return 160;}')
 adapters['android/graphics/RectF.java']='package android.graphics;public class RectF{public float left,top,right,bottom;public RectF(){}public RectF(float l,float t,float r,float b){set(l,t,r,b);}public void set(float l,float t,float r,float b){left=l;top=t;right=r;bottom=b;}}'
 adapters['android/graphics/Paint.java']='package android.graphics;public class Paint{public static final int FILTER_BITMAP_FLAG=2;public Paint(){}public Paint(int f){}public Paint(Paint p){}public void setFilterBitmap(boolean v){}public void setXfermode(PorterDuffXfermode x){}public void setColorFilter(Object o){}public void setAlpha(int a){}}'
 adapters['android/graphics/ColorMatrixColorFilter.java']='package android.graphics;public class ColorMatrixColorFilter{public ColorMatrixColorFilter(float[] f){}}'
 adapters['android/graphics/Canvas.java']=adapters['android/graphics/Canvas.java'].replace('public Bitmap last,destination;','public Bitmap last,destination;public RectF lastRect,clip;public int draws;public void save(){}public void restore(){}public void clipRect(float l,float t,float r,float b){clip=new RectF(l,t,r,b);}').replace('public void drawBitmap(Bitmap b,Rect s,RectF d,Paint p){copy(b);}','public void drawBitmap(Bitmap b,Rect s,RectF d,Paint p){lastRect=d;copy(b);}').replace('last=b;','last=b;draws++;')
 adapters['org/openbw/androidtest/NativeArt.java']='''package org.openbw.androidtest;import android.graphics.*;import java.util.*;class NativeArt{static Paint PIXELS=new Paint();static String normal(String s){return s.replace((char)92,'/').toLowerCase(Locale.ROOT);}static Paint bitmapPaint(Paint p){return p;}static class Anim{String name;int x,y,flags;}static class PCX{int width=640,height=480;Bitmap image=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);}static class Widget{String text="";int id,type,x,y,w=300,h=200,tx,ty,rw,rh,flags;}static class Dialog{List<Widget>widgets=new ArrayList<>();Widget get(int id){for(Widget w:widgets)if(w.id==id)return w;return null;}}static class Font{int height;Font(int h){height=h;}List<String>lines(String s,int width){return Arrays.asList(s.split("\\n"));}}'''+movie+'}'
 adapters['org/openbw/androidtest/RemasteredArt.java']='''package org.openbw.androidtest;import android.graphics.*;import java.io.*;class RemasteredArt{static File root;static boolean selected=true;static boolean enabled(){return selected;}static boolean carbot141(){return false;}static Bitmap replacement(Bitmap b){return null;}static File file(String p){if(!selected)return null;File f=new File(root,p);return f.isFile()?f:null;}static void drawBackdrop(Canvas c,Bitmap b,float v,Paint p){}static void draw(Canvas c,Bitmap b,Rect s,RectF d,Paint p){}static void draw(Canvas c,Bitmap b,float x,float y,Paint p){}static boolean drawMenuPanel(Canvas c,Bitmap b,float x,float y,float w,boolean r,Paint p){return true;}}'''
 adapters['org/openbw/androidtest/ClassicMovies140.java']='''package org.openbw.androidtest;import java.io.*;class ClassicMovies140{static class Info{int width=32,height=32,duration=1000;}static Info info(File f){return new Info();}static Info infoCinematic149(File f){return new Info();}}'''
 adapters['org/openbw/androidtest/NativeBridge.java']='''package org.openbw.androidtest;import android.graphics.*;class NativeBridge{static int frames,closed;static int[]movieOpen(byte[] b,boolean a){return new int[]{1,32,32,10,100};}static int[]movieOpenAsset(int s,String p,boolean a){return movieOpen(null,a);}static void movieFrame(int id,double t,boolean l,Bitmap b){frames++;b.stamp=(long)t/100*100;}static void movieClose(int id){closed++;}}'''
 adapters['org/openbw/androidtest/NativeVideo.java']='''package org.openbw.androidtest;import android.graphics.*;import java.util.concurrent.*;import java.util.concurrent.atomic.*;class NativeVideo{static AtomicLong next=new AtomicLong();static ConcurrentHashMap<Long,String>paths=new ConcurrentHashMap<>();static volatile boolean block,failOpen;static volatile CountDownLatch entered,gate;static long open(String p){if(failOpen)throw new IllegalArgumentException("injected");long h=next.incrementAndGet();paths.put(h,p);return h;}static int[]info(long h){return new int[]{32,32,1000,100};}static void frame(long h,long t,Bitmap b){if(!paths.containsKey(h))throw new AssertionError("Closed handle");if(block){entered.countDown();try{gate.await();}catch(InterruptedException e){throw new RuntimeException(e);}}b.stamp=t;}static void close(long h){paths.remove(h);}}'''
 text=(SRC/'Hd2Movie.java').read_text();binds={'private static native long nativeOpen(String path);':'private static long nativeOpen(String path){return NativeVideo.open(path);}','private static native int[] nativeInfo(long handle);':'private static int[] nativeInfo(long handle){return NativeVideo.info(handle);}','private static native void nativeFrame(long handle, long timeMs, Bitmap bitmap);':'private static void nativeFrame(long handle,long timeMs,Bitmap bitmap){NativeVideo.frame(handle,timeMs,bitmap);}','private static native void nativeClose(long handle);':'private static void nativeClose(long handle){NativeVideo.close(handle);}'}
 for old,new in binds.items():assert text.count(old)==1;text=text.replace(old,new)
 adapters['org/openbw/androidtest/Hd2Movie.java']=text
 skeleton=(ROOT/'tests/MenuHover153Harness.java.in').read_text()
 layer=block(glue,'  static final class Layer {')
 draw=block(glue,'  void draw(Canvas c, double dt, float viewportWidth) {')
 methods='\n'.join(method(glue,n)for n in ['refreshGraphics141','projector','projectorIntro','startAppearance','campaignChoice','labelVisible','labelTop153','recordConnectionPanel155'])
 skeleton=skeleton.replace('/* PRODUCTION_LAYER */',layer).replace('/* PRODUCTION_DRAW */',draw).replace('/* PRODUCTION_METHODS */',methods)
 adapters['org/openbw/androidtest/MenuHover153Harness.java']=skeleton
 for n,t in adapters.items():f=src/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(t)
 for n in ['classic.webm']+['hd2/glue/'+folder+'/'+name+'.webm' for folder,names in [('mainmenu',['singleon','multion','exiton','editoron']),('campaign',['terron','proton','zergon']),('expcampaign',['xterron','xproton','xzergon'])] for name in names]:
  f=out/'movies'/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_bytes(b'controlled decoder boundary')
 commands=[[str(a.java_home/'bin/javac'),'--release','8','-d',str(classes),*map(str,sorted(src.rglob('*.java')))],[str(a.java_home/'bin/java'),'-cp',str(classes),'org.openbw.androidtest.MenuHover153Harness',str(out/'movies')]]
 for i,cmd in enumerate(commands):r=subprocess.run(cmd,capture_output=True,text=True,timeout=90);(out/f'step-{i}.log').write_text(r.stdout+r.stderr);assert r.returncode==0,(r.stdout+r.stderr)[-9000:]
 print(r.stdout);result=json.loads(next(x[7:]for x in r.stdout.splitlines()if x.startswith('RESULT ')))
 # Reproduce the latency regression using the previous shipped layer scheduler.
 with zipfile.ZipFile(a.baseline_source)as archive:
  name=next(n for n in archive.namelist()if n.endswith('/app/src/main/java/org/openbw/androidtest/NativeGlue.java'))
  old=archive.read(name).decode()
 prior_draw=block(old,'  void draw(Canvas c, double dt, float viewportWidth) {')
 harness=src/'org/openbw/androidtest/MenuHover153Harness.java';harness.write_text(skeleton.replace(draw,prior_draw))
 prior_classes=out/'prior-classes';prior_classes.mkdir(exist_ok=True)
 compile_cmd=[str(a.java_home/'bin/javac'),'--release','8','-d',str(prior_classes),*map(str,sorted(src.rglob('*.java')))];subprocess.run(compile_cmd,capture_output=True,check=True)
 prior=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(prior_classes),'org.openbw.androidtest.MenuHover153Harness',str(out/'movies')],capture_output=True,text=True,timeout=30)
 (out/'prior-regression.log').write_text(prior.stdout+prior.stderr)
 assert prior.returncode!=0 and 'First hover skips its entrance during latency' in prior.stderr,prior.stderr
 harness.write_text(skeleton)
 result.update(previousSchedulerRegressionDetected=True,previousSourceSha256=sha(a.baseline_source))
 # Check all original SD movie canvases against their native widget bounds.
 b=(a.demo_assets/'rez/glumain.bin').read_bytes();u16=lambda p:struct.unpack_from('<H',b,p)[0];u32=lambda p:struct.unpack_from('<I',b,p)[0];at=u32(66);bounds=[]
 while at:
  width,height=u16(at+12),u16(at+14);m=u32(at+66)
  while m:
   t=u32(m+10);name=b[t:b.index(0,t)].decode().replace('\\','/').lower();f=a.demo_assets/name;data=f.read_bytes();w,h=struct.unpack_from('<II',data,4);x,y=u16(m+18),u16(m+20)
   assert x>=0 and y>=0 and x+w<=width and y+h<=height,(name,(x,y,w,h),(width,height))
   bounds.append(dict(asset=name,sha256=sha(f),widgetId=u16(at+32),canvas=[x,y,w,h],controlSize=[width,height],entireCanvasInsideClip=True));m=u32(m)
  at=u32(at)
 # Compose decoded first/middle/final originals with and without the exact control clip.
 from PIL import Image
 import numpy as np
 raster_frames=0
 for row in bounds:
  f=a.demo_assets/row['asset'];x,y,w,h=row['canvas'];cw,ch=row['controlSize']
  raw=subprocess.run(['ffmpeg','-v','error','-i',str(f),'-f','rawvideo','-pix_fmt','rgba','-'],capture_output=True,check=True).stdout
  frames=np.frombuffer(raw,dtype=np.uint8).reshape(-1,h,w,4)
  for index in [0,len(frames)//2,len(frames)-1]:
   picture=Image.fromarray(frames[index]);baseline=Image.new('RGBA',(640,480));baseline.paste(picture,(x,y))
   crop=Image.new('RGBA',(cw,ch));crop.paste(picture,(x,y));candidate=Image.new('RGBA',(640,480));candidate.paste(crop,(0,0))
   assert baseline.tobytes()==candidate.tobytes(),(row['asset'],index)
   raster_frames+=1
  row['decodedFrames']=len(frames)
 tracked=[SRC/'NativeGlue.java',SRC/'NativeArt.java',SRC/'Hd2Movie.java',Path(__file__),ROOT/'tests/MenuHover153Harness.java.in',ROOT/'tests/run_menu_layers131.py',ROOT/'tests/run_map_details92.py']
 result.update(testedBuild=a.tested_build,originalClassicMovieBounds=bounds,originalRasterSamples=raster_frames,originalRasterPixelsChanged=0,sourceSha256={str(f.relative_to(ROOT)):sha(f)for f in tracked},adapterSha256={n:sha(src/n)for n in adapters},physicalAndroidTested=False,scope='Production NativeGlue layer draw/refresh logic and NativeArt.Movie plus asynchronous Hd2Movie; JNI uses deterministic stamps and gated workers. Original freeware demo BIN and every main-menu SMK canvas independently confirm new Classic control clipping preserves all original pixels. Synthetic oversized Classic canvas tests containment. Original caption alignment exercised from decoded widget values.',limits=['Exact user-imported Classic/Carbot pack unavailable; screenshot overflow is contained but asset-specific corruption is not reproduced. No physical Android, GPU timing or actual Carbot raster claim.'])
 a.report.write_text(json.dumps(result,indent=2)+'\n')
if __name__=='__main__':main()
