#!/usr/bin/env python3
"""Exercise production Classic portrait handoffs with controlled decoder latency."""
from pathlib import Path
import argparse, hashlib, json, re, shutil, subprocess, tempfile
from run_lobby_ui94 import method

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output',type=Path,default=ROOT/'build-native/portrait-handoff151')
    parser.add_argument('--build',type=int,default=151)
    parser.add_argument('--report',type=Path)
    args=parser.parse_args(); out=args.output; source=out/'src'; classes=out/'classes'
    source.mkdir(parents=True,exist_ok=True); classes.mkdir(parents=True,exist_ok=True)
    tracked=[SRC/'NativePortrait.java',SRC/'NativeArt.java',Path(__file__).resolve(),ROOT/'tests/PortraitHandoff151Harness.java.in',ROOT/'tests/run_lobby_ui94.py']
    digest=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
    before={str(p.relative_to(ROOT)):digest(p)for p in tracked}
    # These three bridge methods are copied verbatim from the production Movie.
    art=(SRC/'NativeArt.java').read_text()
    nested=re.sub(r'^    ','  ',art,flags=re.M)
    bridge='\n'.join(method(nested,n) for n in ['hasPortraitFrame151','holdPortraitFrame151','drawLastPortraitFrame151'])
    adapters={
      'android/graphics/Bitmap.java':'''package android.graphics;public class Bitmap{public enum Config{ARGB_8888}public static Bitmap createBitmap(int w,int h,Config c){return new Bitmap();}public void setPixels(int[] a,int o,int s,int x,int y,int w,int h){}}''',
      'android/graphics/Canvas.java':'''package android.graphics;public class Canvas{public Bitmap last;public void drawRect(float x,float y,float r,float b,Paint p){}public void drawBitmap(Bitmap b,Object src,RectF dst,Paint p){last=b;}}''',
      'android/graphics/RectF.java':'''package android.graphics;public class RectF{public RectF(float a,float b,float c,float d){}}''',
      'android/graphics/Paint.java':'''package android.graphics;public class Paint{public void setColor(int c){}public void setAlpha(int a){}}''',
      'android/graphics/Color.java':'''package android.graphics;public class Color{public static final int BLACK=0xff000000;}''',
      'android/util/Log.java':'''package android.util;public class Log{public static int w(String a,String b,Throwable t){return 0;}}''',
      'org/openbw/androidtest/NativeBridge.java':'''package org.openbw.androidtest;class NativeBridge{static int value(int a,int b){return b;}}''',
      'org/openbw/androidtest/ClassicMovies140.java':'''package org.openbw.androidtest;class ClassicMovies140{static java.io.File file(String p){return new java.io.File(p);}}''',
      'org/openbw/androidtest/RemasteredArt.java':'''package org.openbw.androidtest;class RemasteredArt{static java.io.File file(String p){return null;}}''',
      'org/openbw/androidtest/Hd2Movie.java':'''package org.openbw.androidtest;import android.graphics.*;class Hd2Movie{boolean held,failed,closed;Bitmap picture;Hd2Movie(java.io.File f,int w,int h){}boolean hasFrame(){return picture!=null&&!closed;}boolean failed(){return failed;}void hold(){held=true;}long durationMs(){return 300;}boolean draw(Canvas c,float x,float y,float w,float h,double t,boolean loop,Paint p){return drawLastFrame(c,x,y,w,h,p);}boolean drawLastFrame(Canvas c,float x,float y,float w,float h,Paint p){if(!hasFrame())return false;c.drawBitmap(picture,null,new RectF(x,y,x+w,y+h),p);return true;}void close(){closed=true;}}''',
      'org/openbw/androidtest/NativeArt.java':'''package org.openbw.androidtest;import android.graphics.*;class NativeArt{
static boolean async=true;static final Paint PIXELS=new Paint();static Paint bitmapPaint(Paint p){return p;}static String normal(String s){return s;}static int u32(byte[] b,int at){return (b[at]&255)|(b[at+1]&255)<<8|(b[at+2]&255)<<16|(b[at+3]&255)<<24;}byte[] read(String p){return async?null:new byte[]{1};}
static final class Movie{static int live;int frames=300,interval=1,frame=-1;final Bitmap bitmap=Bitmap.createBitmap(60,56,Bitmap.Config.ARGB_8888);Hd2Movie classicMovie140;boolean closed;
Movie(byte[] b){live++;}Movie(java.io.File f,String p){live++;classicMovie140=new Hd2Movie(f,60,56);}boolean hasAsyncMenuMovie140(){return classicMovie140!=null;}
void complete(){classicMovie140.picture=Bitmap.createBitmap(60,56,Bitmap.Config.ARGB_8888);}void draw(Canvas c,float x,float y,float w,float h,double t,boolean loop,Paint p){if(classicMovie140!=null){classicMovie140.draw(c,x,y,w,h,t,loop,p);return;}frame=0;c.drawBitmap(bitmap,null,new RectF(x,y,x+w,y+h),p);}void close(){if(closed)return;closed=true;live--;if(classicMovie140!=null)classicMovie140.close();}
'''+bridge+'\n}}',
      'org/openbw/androidtest/NativePortrait.java':(SRC/'NativePortrait.java').read_text(),
      'org/openbw/androidtest/PortraitHandoff151Harness.java':(ROOT/'tests/PortraitHandoff151Harness.java.in').read_text(),
    }
    for name,body in adapters.items():
        path=source/name;path.parent.mkdir(parents=True,exist_ok=True);path.write_text(body)
    subprocess.run(['javac','--release','8','-d',str(classes),*map(str,source.rglob('*.java'))],check=True)
    run=subprocess.run(['java','-cp',str(classes),'org.openbw.androidtest.PortraitHandoff151Harness'],text=True,capture_output=True)
    print(run.stdout+run.stderr);run.check_returncode()
    result=json.loads(next(line[7:] for line in run.stdout.splitlines() if line.startswith('RESULT ')))
    assert before=={str(p.relative_to(ROOT)):digest(p)for p in tracked},'Source changed during validation'
    result.update(testedBuild=args.build,physicalAndroidTested=False,
      scope='Production NativePortrait and production Movie readiness/hold/last-frame methods; controlled asynchronous decoder and Canvas adapters exercise delayed/failed/rapid/idle/different-face handoffs and synchronous Smacker ownership. No real codec, artwork, GPU or device timing.',
      sourceSha256=before)
    (args.report or ROOT/'validation/portrait-handoff151.json').write_text(json.dumps(result,indent=2)+'\n')
if __name__=='__main__':main()
