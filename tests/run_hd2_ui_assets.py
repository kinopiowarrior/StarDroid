#!/usr/bin/env python3
"""Compare the production HD2 DDS/GRP loader against Pillow using an installed asset set."""
import argparse,hashlib,io,json,struct,subprocess,tempfile,shutil
from pathlib import Path
import numpy as np
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
STUBS={
'android/graphics/Bitmap.java':'''package android.graphics;public class Bitmap {public enum Config {ARGB_8888}public final int w,h;public final int[] p;Bitmap(int[] p,int w,int h){this.p=p;this.w=w;this.h=h;}public int getWidth(){return w;}public int getHeight(){return h;}public void getPixels(int[] out,int o,int stride,int x,int y,int w,int h){for(int r=0;r<h;r++)System.arraycopy(p,(y+r)*this.w+x,out,o+r*stride,w);}public void setPixels(int[] in,int o,int stride,int x,int y,int w,int h){for(int r=0;r<h;r++)System.arraycopy(in,o+r*stride,p,(y+r)*this.w+x,w);}public int getAllocationByteCount(){return w*h*4;}public static Bitmap createBitmap(int[] p,int w,int h,Config c){return new Bitmap(p,w,h);}public static Bitmap createBitmap(int w,int h,Config c){return new Bitmap(new int[w*h],w,h);}public static Bitmap createBitmap(Bitmap b,int x,int y,int w,int h){int[] p=new int[w*h];for(int r=0;r<h;r++)System.arraycopy(b.p,(y+r)*b.w+x,p,r*w,w);return new Bitmap(p,w,h);}}''',
'android/graphics/Canvas.java':'package android.graphics;public class Canvas {public Canvas(){}public Canvas(Bitmap b){}public void scale(float x,float y){}public void drawBitmap(Bitmap b,float x,float y,Paint p){}public void drawBitmap(Bitmap b,Rect s,RectF t,Paint p){}}',
'android/graphics/Paint.java':'package android.graphics;public class Paint {public void setColorFilter(PorterDuffColorFilter f){}public void setFilterBitmap(boolean v){}}',
'android/graphics/Rect.java':'package android.graphics;public class Rect {public int left,top,right,bottom;public Rect(int a,int b,int c,int d){left=a;top=b;right=c;bottom=d;}}',
'android/graphics/RectF.java':'package android.graphics;public class RectF {public RectF(float a,float b,float c,float d){}}',
'android/graphics/PorterDuff.java':'package android.graphics;public class PorterDuff {public enum Mode {MULTIPLY}}',
'android/graphics/PorterDuffColorFilter.java':'package android.graphics;public class PorterDuffColorFilter {public PorterDuffColorFilter(int c,PorterDuff.Mode m){}}',
'org/openbw/androidtest/NativeArt.java':'package org.openbw.androidtest;final class NativeArt {static final android.graphics.Paint PIXELS=new android.graphics.Paint();static String normal(String s){return s.toLowerCase(java.util.Locale.ROOT);}static class PCX {int width,height;android.graphics.Bitmap image;}}',
'org/openbw/androidtest/Hd2DdsTest.java':'''package org.openbw.androidtest;
import java.nio.file.*;import java.io.*;import java.lang.reflect.*;import android.graphics.Bitmap;
public class Hd2DdsTest {public static void main(String[] args)throws Exception {
 RemasteredArt.configure(new File(args[0]));Method texture=RemasteredArt.class.getDeclaredMethod("texture",String.class,int.class);texture.setAccessible(true);
 int checked=0;for(String line:Files.readAllLines(Paths.get(args[1]))){String[] a=line.split("\\t");Bitmap b=(Bitmap)texture.invoke(null,a[0],Integer.parseInt(a[1]));if(b==null)throw new AssertionError("Failed "+line);
 try(DataOutputStream out=new DataOutputStream(new FileOutputStream(new File(args[2],a[2])))){out.writeInt(b.w);out.writeInt(b.h);for(int p:b.p)out.writeInt(p);}checked++;}
 // Broken files fail closed, while a valid later frame remains available.
 for(byte[] bad:new byte[][]{new byte[0],new byte[128]}){try{RemasteredArt.decodeDds(bad);throw new AssertionError("invalid header accepted");}catch(IOException expected){}}
 System.out.println("PASS "+checked+" actual DDS textures/group frames");
}}'''
}
def group_frames(p):
 b=p.read_bytes();size,count,scale,version=struct.unpack_from('<IHBB',b);assert size==len(b) and version==16
 at=8
 for n in range(count):
  length=struct.unpack_from('<I',b,at+8)[0];payload=b[at+12:at+12+length];yield n,payload;at+=12+length
 assert at==len(b)
def main():
 parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--assets',required=True,type=Path);parser.add_argument('--java-home',type=Path);parser.add_argument('--output',type=Path);parser.add_argument('--report',type=Path);a=parser.parse_args()
 out=a.output or Path(tempfile.mkdtemp(prefix='stardroid-ui-dds-'));out.mkdir(parents=True,exist_ok=True);gen=out/'generation';raw=out/'rgba';raw.mkdir(exist_ok=True);gen.mkdir(exist_ok=True)
 paths=[]
 for race in ['zerg','terran','protoss']:paths.extend((a.assets/'HD2/game/consoles'/race).glob('*'))
 paths.extend((a.assets/'HD2/unit').rglob('*.dds.grp'));paths.append(a.assets/'HD2/game/icons.dds.grp')
 paths.extend((a.assets/'HD2/glue').rglob('*'))
 paths=sorted(p for p in set(paths) if p.is_file() and (p.suffix.lower()=='.dds' or p.name.lower().endswith('.dds.grp')))
 entries=[]
 for p in paths:
  relative=str(p.relative_to(a.assets)).lower();link=gen/relative;link.parent.mkdir(parents=True,exist_ok=True)
  if not link.exists():link.symlink_to(p.resolve())
  frames=group_frames(p) if p.name.lower().endswith('.dds.grp') else [(-1,p.read_bytes())]
  for frame,payload in frames:entries.append((relative,frame,payload))
 manifest=out/'manifest.tsv';manifest.write_text(''.join(f'{p}\t{i}\t{n}.bin\n' for n,(p,i,b) in enumerate(entries)))
 for path,body in STUBS.items():dest=out/'src'/path;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_text(body)
 java=lambda tool:str(a.java_home/'bin'/tool) if a.java_home else shutil.which(tool) or tool
 classes=out/'classes';classes.mkdir(exist_ok=True)
 subprocess.run([java('javac'),'--release','8','-d',str(classes),*map(str,sorted((out/'src').rglob('*.java'))),str(ROOT/'app/src/main/java/org/openbw/androidtest/RemasteredArt.java')],check=True)
 subprocess.run([java('java'),'-Xmx512m','-cp',str(classes),'org.openbw.androidtest.Hd2DdsTest',str(gen),str(manifest),str(raw)],check=True)
 failures=[];maxdiff=0;exact=0;pixels=0
 for n,(path,frame,payload) in enumerate(entries):
  b=(raw/f'{n}.bin').read_bytes();w,h=struct.unpack_from('>II',b);argb=np.frombuffer(b[8:],dtype='>u4').reshape(h,w)
  actual=np.stack([(argb>>16)&255,(argb>>8)&255,argb&255,argb>>24],axis=2).astype(np.int16)
  expected=np.asarray(Image.open(io.BytesIO(payload)).convert('RGBA')).astype(np.int16)
  if actual.shape!=expected.shape:failures.append({'path':path,'frame':frame,'reason':'dimensions'});continue
  diff=np.abs(actual-expected);d=int(diff.max());maxdiff=max(maxdiff,d);exact+=int(d==0);pixels+=w*h
  if d>1:failures.append({'path':path,'frame':frame,'maxChannelDifference':d,'differentChannels':int(np.count_nonzero(diff))})
 report={'sourceSha256':{str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest() for p in [Path(__file__),ROOT/'app/src/main/java/org/openbw/androidtest/RemasteredArt.java']},'passed':not failures,'files':len(paths),'textures':len(entries),'exactTextures':exact,'pixelsCompared':pixels,'maxChannelDifference':maxdiff,'failures':failures,'physicalAndroidTested':False,'limits':['Pixel comparison uses the production Java DDS decoder and Pillow. Android Canvas composition and VP9 codec behavior require device testing.']}
 if a.report:a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps(report));return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
