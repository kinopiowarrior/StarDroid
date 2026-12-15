#!/usr/bin/env python3
"""Independent execution of portrait routing with bounded host adapters.

The complete HUD draw and briefing draw methods are extracted without rewriting
their statements. Movie, JNI and Android boundaries record identities and paths.
This checks routing/state, not decoded game art or physical-device rendering.
"""
import argparse, hashlib, json, re, subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
JAVA=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def method(path, pattern):
 text=path.read_text();start=re.search(pattern,text,re.M).start();end=text.index('{',start)+1;depth=1
 while depth:
  depth+=(text[end]=='{')-(text[end]=='}');end+=1
 return text[start:end]
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/portrait-routing144.json');a=p.parse_args()
 out=a.output.resolve();assert not out.is_relative_to(ROOT),'Keep generated harness outside source package'
 src=out/'src';classes=out/'classes';classes.mkdir(parents=True,exist_ok=True)
 tracked=[JAVA/n for n in ['NativePortrait.java','NativeHud.java','NativeSurface.java','PortraitLayout134.java']]
 tracked += [ROOT/'tests/PortraitRouting144Harness.java.in',ROOT/'tests/PortraitInit97Test.java',Path(__file__)]
 before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 harness=(ROOT/'tests/PortraitRouting144Harness.java.in').read_text().replace('@@HUD_DRAW@@',method(JAVA/'NativeHud.java',r'^  void draw\(Canvas c, Bitmap world,'))
 harness=harness.replace('@@BRIEF_DRAW@@',method(JAVA/'NativeSurface.java',r'^  private void drawBriefing\('))
 adapters={
 'android/graphics/Color.java':'package android.graphics;public class Color{public static final int BLACK=0xff000000;public static int rgb(int a,int b,int c){return a<<16|b<<8|c;}}',
 'android/graphics/Paint.java':'package android.graphics;public class Paint{public void setColor(int c){}public void setAlpha(int a){}}',
 'android/graphics/Rect.java':'package android.graphics;public class Rect{public Rect(int a,int b,int c,int d){}}',
 'android/graphics/RectF.java':'''package android.graphics;public class RectF{public float left,top,right,bottom;public RectF(){}public RectF(float a,float b,float c,float d){set(a,b,c,d);}public void set(float a,float b,float c,float d){left=a;top=b;right=c;bottom=d;}public float width(){return right-left;}public float height(){return bottom-top;}public boolean contains(float x,float y){return x>=left&&x<right&&y>=top&&y<bottom;}}''',
 'android/graphics/Bitmap.java':'''package android.graphics;public class Bitmap{public enum Config{ARGB_8888}int w=60,h=56;public static Bitmap createBitmap(int w,int h,Config c){Bitmap b=new Bitmap();b.w=w;b.h=h;return b;}public int getWidth(){return w;}public int getHeight(){return h;}public void setPixels(int[] p,int o,int s,int x,int y,int w,int h){}}''',
 'android/graphics/Canvas.java':'''package android.graphics;public class Canvas{public void drawRect(float a,float b,float c,float d,Paint p){}public void drawBitmap(Bitmap b,Object s,RectF d,Paint p){}public int save(){return 0;}public void restore(){}public void translate(float x,float y){}public void scale(float x,float y){}public void clipRect(RectF r){}public int saveLayer(float x,float y,float r,float b,Paint p){return 0;}public void restoreToCount(int c){}}''',
 'android/util/Log.java':'package android.util;public class Log{public static int w(String a,String b,Throwable t){return 0;}}',
 'org/openbw/androidtest/PortraitRouting144Test.java':harness}
 for name,body in adapters.items():
  dest=src/name;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_text(body+'\n')
 commands=[('compile',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',classes,*sorted(src.rglob('*.java')),JAVA/'NativePortrait.java',JAVA/'PortraitLayout134.java',ROOT/'tests/PortraitInit97Test.java']),
 ('routing',[a.java_home/'bin/java','-cp',classes,'org.openbw.androidtest.PortraitRouting144Test']),
 ('historical-init',[a.java_home/'bin/java','-cp',classes,'org.openbw.androidtest.PortraitInit97Test'])]
 steps=[];passed=True
 for name,cmd in commands:
  r=subprocess.run(list(map(str,cmd)),capture_output=True,text=True,timeout=60);log=out/(name+'.log');log.write_text(r.stdout+r.stderr)
  print(r.stdout+r.stderr,end='');steps.append(dict(name=name,exitCode=r.returncode,output=r.stdout.strip(),logSha256=sha(log)))
  if r.returncode:passed=False;break
 stable=before=={name:sha(ROOT/name)for name in before}
 result=dict(passed=passed and stable,testedBuild=144,sourceSha256=before,sourcesUnchangedDuringRun=stable,steps=steps,
  adapterSha256={name:sha(src/name)for name in adapters},physicalAndroidTested=False,
  scope='Independent full production NativePortrait plus verbatim complete NativeHud.draw and NativeSurface.drawBriefing. Recorded JNI/movie/Android boundaries test selection, transmission, ready announcement, briefing and mode-refresh identity. Historical PortraitInit97Test runs unchanged.',
  limits=['No native mission eligibility is simulated here; native integration covers that separately.','SD/HD/Carbot are asset-provider boundary modes; identity and selected file path are checked, not actual codec, asset catalog, raster output or device timing.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(result,indent=2)+'\n')
 return 0 if result['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
