#!/usr/bin/env python3
"""Run real portrait clips through production NativePortrait and Hd2Movie with real JNI/libvpx."""
from pathlib import Path
import argparse,hashlib,json,subprocess
from run_menu_layers131 import STUBS
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['java-home','assets','library-build','output']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/portrait-playback131.json');p.add_argument('--tested-build',type=int,default=131);p.add_argument('--compile-only',action='store_true');a=p.parse_args()
 out=a.output.resolve();assert not out.is_relative_to(ROOT);src=out/'src';classes=out/'classes';classes.mkdir(parents=True,exist_ok=True)
 prod=ROOT/'app/src/main/java/org/openbw/androidtest'
 files=[prod/'NativePortrait.java',prod/'Hd2Movie.java',ROOT/'native/remastered/webm.h',ROOT/'native/remastered/webm_jni.cpp',Path(__file__),ROOT/'tests/portrait_playback131.java',ROOT/'tests/run_menu_layers131.py']
 binding={str(f.relative_to(ROOT)):sha(f) for f in files};meta=json.loads((a.library_build/'build.json').read_text());library=a.library_build/'libmenu131.so'
 assert sha(library)==meta['librarySha256'],'Changed JNI library'
 for name,expected in meta['sourceSha256'].items():assert sha(ROOT/name)==expected,'JNI metadata does not match current production '+name
 for name,expected in meta['instrumentedSourceSha256'].items():assert sha(a.library_build/'source'/name)==expected,'Changed instrumented JNI build input '+name
 adapters=dict(STUBS)
 adapters['android/graphics/Bitmap.java']=adapters['android/graphics/Bitmap.java'].replace('public void eraseColor(int c)', 'public void setPixels(int[] values,int offset,int stride,int x,int y,int w,int h){IntBuffer p=buffer.duplicate().order(ByteOrder.nativeOrder()).asIntBuffer();for(int row=0;row<h;row++)for(int col=0;col<w;col++)p.put((y+row)*width+x+col,values[offset+row*stride+col]);}public void eraseColor(int c)')
 adapters['android/graphics/Paint.java']=adapters['android/graphics/Paint.java'].replace('public Paint(){}','public void setColor(int c){}public void setAlpha(int a){}public Paint(){}')
 adapters['android/graphics/Canvas.java']=adapters['android/graphics/Canvas.java'].replace('public Canvas(){}','public void drawRect(float l,float t,float r,float b,Paint p){}public Canvas(){}')
 adapters['android/graphics/Color.java']='package android.graphics;public class Color{public static final int BLACK=0xff000000;}'
 adapters['org/openbw/androidtest/NativeBridge.java']='package org.openbw.androidtest;class NativeBridge{static int[] graphics=new int[2];static int value(int type,int unit){return type==11&&unit>=0&&unit<graphics.length?graphics[unit]:-1;}}'
 adapters['org/openbw/androidtest/NativeArt.java']='''package org.openbw.androidtest;import android.graphics.*;class NativeArt{
 static final Paint PIXELS=new Paint();static int opened,closed,draws;static Paint bitmapPaint(Paint p){return p;}static String normal(String s){return s.replace('\\\\','/').toLowerCase(java.util.Locale.ROOT);}static int u32(byte[] b,int at){return (b[at]&255)|(b[at+1]&255)<<8|(b[at+2]&255)<<16|(b[at+3]&255)<<24;}byte[] read(String p){return new byte[]{1};}
 static class Movie{int frames=1000,interval=100;boolean done;Movie(byte[] b){opened++;}Movie(java.io.File f,String path){opened++;}boolean hasAsyncMenuMovie140(){return false;}boolean hasPortraitFrame151(){return true;}void holdPortraitFrame151(){}boolean drawLastPortraitFrame151(Canvas c,float x,float y,float w,float h,Paint p){return false;}void close(){if(!done){done=true;closed++;}}void draw(Canvas c,float x,float y,float w,float h,double elapsed,boolean loop,Paint p){draws++;}}
}'''
 adapters['org/openbw/androidtest/ClassicMovies140.java']='package org.openbw.androidtest;class ClassicMovies140{static java.io.File file(String path){return null;}}'
 adapters['org/openbw/androidtest/RemasteredArt.java']='''package org.openbw.androidtest;import java.io.*;import java.util.*;class RemasteredArt{static File root;static boolean enabled=true;static Map<String,File> overrides=new HashMap<>();static Set<String> hidden=new HashSet<>();static File file(String path){if(!enabled)return null;String n=NativeArt.normal(path);for(String prefix:hidden)if(n.startsWith(prefix))return null;if(overrides.containsKey(n))return overrides.get(n);File f=new File(root,n);return f.isFile()?f:null;}}'''
 adapters['org/openbw/androidtest/MenuLayers131.java']='package org.openbw.androidtest;class MenuLayers131{static native long[] counters();}'
 adapters['org/openbw/androidtest/NativePortrait.java']=(prod/'NativePortrait.java').read_text();adapters['org/openbw/androidtest/Hd2Movie.java']=(prod/'Hd2Movie.java').read_text();adapters['org/openbw/androidtest/PortraitPlayback131.java']=(ROOT/'tests/portrait_playback131.java').read_text()
 for name,text in adapters.items():dest=src/name;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_text(text)
 compile_cmd=[str(a.java_home/'bin/javac'),'--release','8','-d',str(classes),*map(str,sorted(src.rglob('*.java')))];r=subprocess.run(compile_cmd,capture_output=True,text=True);(out/'compile.log').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr[-5000:]
 if a.compile_only:return
 assets={str(f.relative_to(a.assets)):sha(f)for directory in ['tmarine','pdragoon']for f in (a.assets/'hd2/portrait'/directory).glob('*.webm')}
 trace=out/'portrait-frames.jsonl';cmd=[str(a.java_home/'bin/java'),'-XX:MaxDirectMemorySize=256m','-cp',str(classes),'org.openbw.androidtest.PortraitPlayback131',str(library),str(a.assets),str(trace),str(out)]
 r=subprocess.run(cmd,capture_output=True,text=True,timeout=180);(out/'playback.log').write_text(r.stdout+r.stderr);assert r.returncode==0,(r.stdout+r.stderr)[-6000:]
 result=json.loads(next(s[7:]for s in r.stdout.splitlines()if s.startswith('RESULT ')));assert binding=={name:sha(ROOT/name)for name in binding};assert assets=={name:sha(a.assets/name)for name in assets}
 result.update(testedBuild=a.tested_build,sourceSha256=binding,assetSha256=assets,jniBuild={'metadataSha256':sha(a.library_build/'build.json'),'librarySha256':sha(library),'codecSha256':meta['codecSha256'],'sourceSha256':meta['sourceSha256']},adapterSha256={name:sha(src/name)for name in adapters},frameTraceSha256=sha(trace),physicalAndroidTested=False,
  scope='Unmodified production NativePortrait and Hd2Movie with real imported WebM files through the production JNI/libvpx decoder. Direct RGBA buffers and scratch/display copies are real. Recorded Canvas identifies submitted HD rasters and records Classic fallback use.',
  limits=['Functional state/raster coverage only; no device rendering, Android GPU or timing claim. Monitor scanline/static compositing is represented by Canvas adapters. A corrupt optional WebM exercises actual native open failure; failure after display is injected into the owner flag, with partial-write behavior covered separately by movie-lifecycle131.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({k:v for k,v in result.items()if k not in ['sourceSha256','assetSha256','jniBuild','adapterSha256','limits','scope']}))
if __name__=='__main__':main()
