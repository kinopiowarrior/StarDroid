#!/usr/bin/env python3
"""Exercise the production portrait state flow with small host Android adapters."""
import argparse,hashlib,json,shutil,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path)
 p.add_argument('--output',type=Path,default=ROOT/'build-native/portrait-init97')
 p.add_argument('--report',type=Path,default=ROOT/'validation/portrait-init97.json');p.add_argument('--tested-build',type=int,default=97);a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);src=out/'src';classes=out/'classes';classes.mkdir(exist_ok=True)
 production=ROOT/'app/src/main/java/org/openbw/androidtest/NativePortrait.java'
 hud=ROOT/'app/src/main/java/org/openbw/androidtest/NativeHud.java';test=ROOT/'tests/PortraitInit97Test.java'
 before={str(f.relative_to(ROOT)):sha(f) for f in (production,hud,test,Path(__file__))}
 adapters={
 'android/graphics/Color.java':'package android.graphics; public final class Color {public static final int BLACK=0xff000000;}',
 'android/graphics/Paint.java':'package android.graphics; public class Paint {public void setColor(int n){} public void setAlpha(int n){}}',
 'android/graphics/RectF.java':'package android.graphics; public class RectF {public RectF(float a,float b,float c,float d){}}',
 'android/graphics/Bitmap.java':'package android.graphics; public class Bitmap {public enum Config {ARGB_8888} public static Bitmap createBitmap(int w,int h,Config c){return new Bitmap();} public void setPixels(int[] p,int o,int s,int x,int y,int w,int h){}}',
 'android/graphics/Canvas.java':'package android.graphics; public class Canvas {public void drawRect(float a,float b,float c,float d,Paint p){} public void drawBitmap(Bitmap b,Object s,RectF d,Paint p){}}',
 'android/util/Log.java':'package android.util; public final class Log {public static int w(String a,String b,Throwable t){return 0;}}',
 'org/openbw/androidtest/NativeBridge.java':'package org.openbw.androidtest; final class NativeBridge {static final int[] portraits=new int[228];static int value(int id,int n){return id==11&&n>=0&&n<portraits.length?portraits[n]:-1;}}',
 'org/openbw/androidtest/RemasteredArt.java':'package org.openbw.androidtest; final class RemasteredArt {static java.io.File file(String path){return null;}}',
 'org/openbw/androidtest/Hd2Movie.java':'package org.openbw.androidtest; final class Hd2Movie {Hd2Movie(java.io.File f,int w,int h){} void close(){} boolean hasFrame(){return false;} void hold(){} boolean drawLastFrame(android.graphics.Canvas c,float x,float y,float w,float h,android.graphics.Paint p){return false;} boolean failed(){return true;} long durationMs(){return -1;} boolean draw(android.graphics.Canvas c,float x,float y,float w,float h,double t,boolean loop,android.graphics.Paint p){return false;}}',
 'org/openbw/androidtest/NativeArt.java':'''package org.openbw.androidtest;
import android.graphics.*;
final class NativeArt {static final Paint PIXELS=new Paint();static int opened,closed;
 static String normal(String s){return s.replace((char)92, (char)47).toLowerCase(java.util.Locale.ROOT);}
 static int u32(byte[] b,int at){return (b[at]&255)|(b[at+1]&255)<<8|(b[at+2]&255)<<16|(b[at+3]&255)<<24;}
 byte[] read(String path){return new byte[]{1};}
 static final class Movie {int frames=3,interval=40;Movie(byte[] data){opened++;}
  void close(){closed++;}void draw(Canvas c,float x,float y,float w,float h,double elapsed,boolean alpha,Paint p){}
 }
}'''}
 for name,body in adapters.items():f=src/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body+'\n')
 javac=a.java_home/'bin/javac' if a.java_home else Path(shutil.which('javac') or 'javac')
 java=a.java_home/'bin/java' if a.java_home else Path(shutil.which('java') or 'java')
 steps=[];passed='new NativePortrait(art, portraitData, portraitNames, NativeBridge.value(45, race))' in hud.read_text()
 commands=[('build',[javac,'--release','8','-d',classes,*sorted(src.rglob('*.java')),production,test]),
           ('portrait',[java,'-cp',classes,'org.openbw.androidtest.PortraitInit97Test'])]
 for name,cmd in commands:
  if not passed:break
  result=subprocess.run(list(map(str,cmd)),capture_output=True,text=True,timeout=120);log=out/(name+'.log');log.write_text(result.stdout+result.stderr)
  steps.append(dict(name=name,command=list(map(str,cmd)),exitCode=result.returncode,log=log.name,logSha256=sha(log)))
  print(result.stdout+result.stderr,end='');passed=result.returncode==0
 stable=all(sha(ROOT/name)==digest for name,digest in before.items())
 report=dict(build=a.tested_build,passed=passed and stable,sourcesUnchangedDuringRun=stable,sourceSha256=before,steps=steps,
  adapterSha256={name:sha(src/name) for name in adapters},physicalAndroidTested=False,
  limits=['Production NativePortrait runs with host Android/movie adapters; these checks establish state routing and load behavior, not raster or device output.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
