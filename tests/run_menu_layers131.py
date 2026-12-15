#!/usr/bin/env python3
"""Actual authored WebM layers through production Java scheduling and real JNI/libvpx."""
from pathlib import Path
import argparse,hashlib,json,shutil,subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
STUBS={
'org/openbw/androidtest/CinematicCatalog.java':'package org.openbw.androidtest;final class CinematicCatalog{static java.util.List<String>names(){return java.util.Collections.emptyList();}}',
'org/openbw/androidtest/CinematicAudio144.java':'package org.openbw.androidtest;final class CinematicAudio144{CinematicAudio144(java.io.File f){}void sync(boolean p,float g,boolean v){}int positionMs(){return 0;}boolean completed(){return false;}public void close(){}}',
'android/graphics/Bitmap.java':'''package android.graphics;import java.nio.*;public class Bitmap{public enum Config{ARGB_8888}public static long allocations,allocatedBytes;public final int width,height;public final ByteBuffer buffer;public volatile long stamp=-1;boolean recycled;private Bitmap(int w,int h){width=w;height=h;buffer=ByteBuffer.allocateDirect(w*h*4).order(ByteOrder.nativeOrder());synchronized(Bitmap.class){allocations++;allocatedBytes+=w*h*4;}}public static Bitmap createBitmap(int w,int h,Config c){return new Bitmap(w,h);}public int getWidth(){return width;}public int getHeight(){return height;}public int getAllocationByteCount(){return width*height*4;}public int getByteCount(){return width*height*4;}public boolean isRecycled(){return recycled;}public void recycle(){recycled=true;}public void eraseColor(int c){IntBuffer p=buffer.duplicate().order(ByteOrder.nativeOrder()).asIntBuffer();while(p.hasRemaining())p.put(c);}}''',
'android/graphics/Rect.java':'package android.graphics;public class Rect{public int left,top,right,bottom;public Rect(int l,int t,int r,int b){left=l;top=t;right=r;bottom=b;}}',
'android/graphics/RectF.java':'package android.graphics;public class RectF{public float left,top,right,bottom;public RectF(float l,float t,float r,float b){left=l;top=t;right=r;bottom=b;}}',
'android/graphics/Paint.java':'package android.graphics;public class Paint{public static final int FILTER_BITMAP_FLAG=2;public Paint(){}public Paint(int f){}public Paint(Paint p){}public void setFilterBitmap(boolean v){}public void setXfermode(PorterDuffXfermode x){}}',
'android/graphics/PorterDuff.java':'package android.graphics;public class PorterDuff{public enum Mode{SRC}}',
'android/graphics/PorterDuffXfermode.java':'package android.graphics;public class PorterDuffXfermode{public PorterDuffXfermode(PorterDuff.Mode m){}}',
'android/graphics/Canvas.java':'''package android.graphics;public class Canvas{public Bitmap last,destination;public Canvas(){}public Canvas(Bitmap b){destination=b;}public void drawBitmap(Bitmap b,Rect s,RectF d,Paint p){copy(b);}public void drawBitmap(Bitmap b,float x,float y,Paint p){copy(b);}private void copy(Bitmap b){if(b.recycled)throw new AssertionError("Recycled frame drawn");last=b;if(destination!=null){if(destination.width!=b.width||destination.height!=b.height)throw new AssertionError("Copy dimensions differ");destination.buffer.duplicate().put(b.buffer.duplicate());destination.stamp=b.stamp;}}}''',
'android/os/Build.java':'package android.os;public class Build{public static class VERSION{public static int SDK_INT=35;}}',
'android/util/Log.java':'package android.util;public class Log{public static int w(String a,String b,Throwable e){e.printStackTrace();return 0;}}',
'org/openbw/androidtest/NativeArt.java':'package org.openbw.androidtest;final class NativeArt{static android.graphics.Paint bitmapPaint(android.graphics.Paint p){return p;}}'}
SHIM=r'''#pragma once
#include <jni.h>
#include <cstdint>
struct AndroidBitmapInfo{uint32_t width,height,stride,format,flags;};
#define ANDROID_BITMAP_RESULT_SUCCESS 0
#define ANDROID_BITMAP_FORMAT_RGBA_8888 1
inline int AndroidBitmap_getInfo(JNIEnv* e,jobject b,AndroidBitmapInfo* out){auto c=e->GetObjectClass(b);out->width=e->GetIntField(b,e->GetFieldID(c,"width","I"));out->height=e->GetIntField(b,e->GetFieldID(c,"height","I"));out->stride=out->width*4;out->format=1;e->DeleteLocalRef(c);return 0;}
inline int AndroidBitmap_lockPixels(JNIEnv* e,jobject b,void** out){auto c=e->GetObjectClass(b);auto v=e->GetObjectField(b,e->GetFieldID(c,"buffer","Ljava/nio/ByteBuffer;"));*out=e->GetDirectBufferAddress(v);e->DeleteLocalRef(v);e->DeleteLocalRef(c);return *out?0:-1;}
inline int AndroidBitmap_unlockPixels(JNIEnv*,jobject){return 0;}
'''
STATS=r'''#pragma once
#include <atomic>
#include <time.h>
namespace bench131 {inline std::atomic<long long> opens{},closes{},frames{},packets{},alpha{},resets{},cpu{},peak{},live{};inline long long now(){timespec t{};clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1000000000LL+t.tv_nsec;}struct Cpu{long long begin=now();~Cpu(){cpu+=now()-begin;}};}
'''
EXTRA=r'''
extern "C" JNIEXPORT jlongArray JNICALL Java_org_openbw_androidtest_MenuLayers131_counters(JNIEnv* e,jclass){using namespace bench131;jlong v[]{opens.load(),closes.load(),frames.load(),packets.load(),alpha.load(),resets.load(),cpu.load(),peak.load()};auto a=e->NewLongArray(8);e->SetLongArrayRegion(a,0,8,v);return a;}
'''
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['source','output','assets','java-home','vpx-include','vpx-library']:p.add_argument('--'+name,type=Path,required=True)
 p.add_argument('--compile-only',action='store_true');p.add_argument('--run-only',action='store_true');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);s=out/'source';s.mkdir(exist_ok=True);classes=out/'classes';classes.mkdir(exist_ok=True)
 names=['app/src/main/java/org/openbw/androidtest/Hd2Movie.java','native/remastered/webm.h','native/remastered/webm_jni.cpp'];bindings={n:sha(a.source/n)for n in names};tests={str(f.relative_to(ROOT)):sha(f)for f in [Path(__file__),ROOT/'tests/menu_layers131.java']}
 if not a.run_only:
  for n in names:dst=s/n;dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(a.source/n,dst)
  for n,v in STUBS.items():dst=s/'java'/n;dst.parent.mkdir(parents=True,exist_ok=True);dst.write_text(v)
  shutil.copy2(s/names[0],s/'java/org/openbw/androidtest/Hd2Movie.java');shutil.copy2(ROOT/'tests/menu_layers131.java',s/'java/org/openbw/androidtest/MenuLayers131.java')
  shim=s/'include/android/bitmap.h';shim.parent.mkdir(parents=True,exist_ok=True);shim.write_text(SHIM);(s/'stats.h').write_text(STATS)
  header=s/'native/remastered/webm.h';text=header.read_text();needle='void reset() {';assert text.count(needle)==1;text=text.replace(needle,needle+' ++bench131::resets;');needle='const auto& p = packets[next_packet++];';assert text.count(needle)==1;text=text.replace(needle,needle+' ++bench131::packets;');needle='if (has_alpha) {\n                if (!p.alpha_size';assert text.count(needle)==1;text=text.replace(needle,'if (has_alpha) {\n                ++bench131::alpha; if (!p.alpha_size');header.write_text(text)
  jni=s/'native/remastered/webm_jni.cpp';text=jni.read_text();text=text.replace('if (!path) { failure', 'bench131::Cpu timing; ++bench131::opens; if (!path) { failure');text=text.replace('jlong id = serial++; movies.emplace(id, std::move(opened)); return id;', 'jlong id = serial++; movies.emplace(id, std::move(opened)); auto count=++bench131::live; auto peak=bench131::peak.load();while(count>peak&&!bench131::peak.compare_exchange_weak(peak,count)){} return id;');text=text.replace('void* pixels = nullptr;', 'bench131::Cpu timing; ++bench131::frames; void* pixels = nullptr;');needle='m->frame(time, static_cast<uint32_t*>(pixels), info.width, info.height, info.stride / 4, true);';assert needle in text;text=text.replace(needle,needle+' auto cls=env->GetObjectClass(bitmap);env->SetLongField(bitmap,env->GetFieldID(cls,"stamp","J"),time);env->DeleteLocalRef(cls);');text=text.replace('movies.erase(id);','auto removed=movies.erase(id); if(removed){++bench131::closes;--bench131::live;}');jni.write_text(text+EXTRA)
  commands=[[str(a.java_home/'bin/javac'),'--release','8','-d',str(classes),*map(str,sorted((s/'java').rglob('*.java')))],['g++','-std=c++17','-O2','-shared','-fPIC','-pthread','-include',str(s/'stats.h'),'-I'+str(s/'include'),'-I'+str(a.java_home/'include'),'-I'+str(a.java_home/'include/linux'),'-I'+str(a.vpx_include),str(jni),str(a.vpx_library),'-o',str(out/'libmenu131.so')]]
  for i,cmd in enumerate(commands):r=subprocess.run(cmd,capture_output=True,text=True);(out/f'compile-{i}.log').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr[-6000:]
  assert bindings=={n:sha(a.source/n)for n in names};assert tests=={n:sha(ROOT/n)for n in tests}
  (out/'build.json').write_text(json.dumps({'sourceSha256':bindings,'testSha256':tests,'codecSha256':sha(a.vpx_library),'librarySha256':sha(out/'libmenu131.so'),'instrumentedSourceSha256':{str(f.relative_to(s)):sha(f)for f in s.rglob('*')if f.is_file()}},indent=2)+'\n')
 if a.compile_only:return
 meta=json.loads((out/'build.json').read_text());assert sha(out/'libmenu131.so')==meta['librarySha256'];results=[]
 for scenario in ['main','campaign']:
  trace=out/(scenario+'-frames.jsonl');cmd=[str(a.java_home/'bin/java'),'-XX:MaxDirectMemorySize=512m','-cp',str(classes),'org.openbw.androidtest.MenuLayers131',str(out/'libmenu131.so'),str(a.assets),scenario,str(trace)];r=subprocess.run(cmd,capture_output=True,text=True,timeout=900);(out/(scenario+'.log')).write_text(r.stdout+r.stderr);assert r.returncode==0,(r.stdout+r.stderr)[-5000:];result=json.loads(r.stdout.removeprefix('RESULT '));result.update(scenario=scenario,frameTraceSha256=sha(trace));results.append(result);print(scenario,result,flush=True)
 meta.update(results=results,assetsSha256={str(f.relative_to(a.assets)):sha(f)for f in a.assets.rglob('*.webm')if '/glue/' in str(f)},physicalAndroidTested=False,scope='Actual authored files decoded by production JNI and pinned libvpx; production Java scheduling. Host Bitmap uses direct RGBA buffers; Canvas scratch-to-display copy is real memory copying. Final GPU submission is represented by a recorder, not Android GPU timing. Summed native worker CPU plus drawing-thread request/copy CPU excludes sleeps and verification hashes.')
 (out/'results.json').write_text(json.dumps(meta,indent=2)+'\n')
if __name__=='__main__':main()
