#!/usr/bin/env python3
"""Original CASC movies with production owners, Java budgets, JNI and pinned libvpx."""
from pathlib import Path
import argparse, hashlib, json, re, subprocess
from run_menu_layers131 import STUBS, SHIM
from run_map_details92 import extract_method
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['assets','classic','java-home','vpx-include','vpx-library','output']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/classic-webm140.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);src=out/'src';classes=out/'classes';classes.mkdir(exist_ok=True)
 prod=ROOT/'app/src/main/java/org/openbw/androidtest';raw=(prod/'NativeArt.java').read_text();movie=extract_method(raw,re.search(r'^  static final class Movie implements AutoCloseable \{',raw,re.M))
 files=dict(STUBS)
 files['android/graphics/Bitmap.java']=files['android/graphics/Bitmap.java'].replace('public int getWidth()', 'public void setPixels(int[]p,int off,int stride,int x,int y,int w,int h){for(int j=0;j<h;++j)for(int i=0;i<w;++i)buffer.putInt(((j+y)*width+i+x)*4,p[off+j*stride+i]);}public int getWidth()')
 files['android/graphics/Paint.java']=files['android/graphics/Paint.java'].replace('public Paint(){}','public Paint(){}public void setColor(int c){}public void setAlpha(int a){}')
 files['android/graphics/Canvas.java']=files['android/graphics/Canvas.java'].replace('public Canvas(){}','public Canvas(){}public void drawRect(float a,float b,float c,float d,Paint p){}')
 files['android/graphics/Color.java']='package android.graphics;public class Color{public static final int BLACK=0xff000000;}'
 files['org/openbw/androidtest/NativeArt.java']='''package org.openbw.androidtest;import android.graphics.*;class NativeArt{static final Paint PIXELS=new Paint();static boolean originalSmk;static String normal(String p){return p.replace((char)92,'/').toLowerCase(java.util.Locale.ROOT);}byte[]read(String p){return originalSmk&&p.endsWith(".smk")?new byte[]{1}:null;}static int u32(byte[]b,int o){return (b[o]&255)|((b[o+1]&255)<<8)|((b[o+2]&255)<<16)|((b[o+3]&255)<<24);}static Paint bitmapPaint(Paint p){return p;}'''+movie+'}'
 files['org/openbw/androidtest/RemasteredArt.java']='''package org.openbw.androidtest;import java.io.*;class RemasteredArt{static File root;static boolean selected;static boolean enabled(){return selected;}static File file(String p){if(!selected)return null;File f=new File(root,p.toLowerCase(java.util.Locale.ROOT));return f.isFile()?f:null;}}'''
 files['org/openbw/androidtest/NativeBridge.java']='''package org.openbw.androidtest;import android.graphics.*;class NativeBridge{static int classicFrames;static int value(int op,int n){return n;}static int[]movieOpen(byte[]b,boolean audio){return new int[]{1,60,56,15,67};}static int[]movieOpenAsset(int s,String p,boolean audio){return movieOpen(null,audio);}static void movieFrame(int id,double t,boolean loop,Bitmap b){++classicFrames;b.stamp=(long)t;}static void movieClose(int id){}}'''
 for n in ['Hd2Movie','ClassicMovies140','NativePortrait']:files['org/openbw/androidtest/'+n+'.java']=(prod/(n+'.java')).read_text()
 files['org/openbw/androidtest/ClassicWebm140Harness.java']=(ROOT/'tests/ClassicWebm140Harness.java').read_text()
 for name,value in files.items():f=src/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(value)
 shim=out/'include/android/bitmap.h';shim.parent.mkdir(parents=True,exist_ok=True);shim.write_text(SHIM)
 # The only JNI instrumentation records the timestamp delivered to libvpx.
 jni=(ROOT/'native/remastered/webm_jni.cpp').read_text().replace('#include "webm.h"','#include "'+str(ROOT/'native/remastered/webm.h')+'"')
 needle='m->frame(time, static_cast<uint32_t*>(pixels), info.width, info.height, info.stride / 4, true);';assert jni.count(needle)==1
 jni=jni.replace(needle,needle+' auto c=env->GetObjectClass(bitmap);env->SetLongField(bitmap,env->GetFieldID(c,"stamp","J"),time);env->DeleteLocalRef(c);')
 (out/'webm_jni.cpp').write_text(jni)
 tracked=[prod/n for n in ['NativeArt.java','Hd2Movie.java','ClassicMovies140.java','NativePortrait.java','NativeGlue.java']]+[ROOT/n for n in ['native/remastered/webm.h','native/remastered/webm_jni.cpp','tests/run_classic_webm140.py','tests/ClassicWebm140Harness.java','tests/run_menu_layers131.py','tests/run_map_details92.py']]
 before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 surface=(prod/'NativeSurface.java').read_text();routing={}
 for name in ['applyHd2Selection','loop']:
  method=extract_method(surface,re.search(r'^  private void '+name+r'\(',surface,re.M));routing['app/src/main/java/org/openbw/androidtest/NativeSurface.java#'+name]=hashlib.sha256(method.encode()).hexdigest()
 assert 'ClassicMovies140.configure(selected.directory)' in surface and 'ClassicMovies140.configure(null)' in surface
 commands=[[str(a.java_home/'bin/javac'),'--release','8','-d',str(classes),*map(str,sorted(src.rglob('*.java')))],['g++','-std=c++17','-O2','-shared','-fPIC','-pthread','-I'+str(out/'include'),'-I'+str(a.java_home/'include'),'-I'+str(a.java_home/'include/linux'),'-I'+str(a.vpx_include),str(out/'webm_jni.cpp'),str(a.vpx_library),'-o',str(out/'libclassic140.so')],[str(a.java_home/'bin/java'),'-XX:MaxDirectMemorySize=512m','-cp',str(classes),'org.openbw.androidtest.ClassicWebm140Harness',str(out/'libclassic140.so'),str(a.assets),str(a.classic),str(out/'frames.tsv')]]
 for i,cmd in enumerate(commands):
  r=subprocess.run(cmd,capture_output=True,text=True,timeout=600);(out/f'step-{i}.log').write_text(r.stdout+r.stderr);assert r.returncode==0,(r.stdout+r.stderr)[-6000:]
 result=json.loads(next(line[7:]for line in r.stdout.splitlines()if line.startswith('RESULT ')));assert before=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Source changed during run'
 result.update(testedBuild=140,sourceSha256=before,extractedMethodSha256=routing,codecLibrarySha256=sha(a.vpx_library),movieClassSha256=hashlib.sha256(movie.encode()).hexdigest(),assetSha256={str(f.relative_to(a.assets)):sha(f)for f in (a.assets/'classic-webm').rglob('*.webm')},frameTraceSha256=sha(out/'frames.tsv'),physicalAndroidTested=False,scope='All original CASC menu and portrait metadata; every original menu first/middle/final timestamp through real libvpx/JNI and production NativeArt.Movie; all three race portrait fallback and repeated SD/HD switches through production NativePortrait. Separate Classic cache limits, zero HD allocations in Classic, original SMK priority, memory trim/reload release, original hover phase handoff and carried-content generation replacement. Android Canvas represented by direct RGBA buffers; no physical-device timing claim.')
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({k:v for k,v in result.items()if k not in ['sourceSha256','assetSha256','scope']}))
if __name__=='__main__':main()
