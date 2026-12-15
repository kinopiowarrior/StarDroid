#!/usr/bin/env python3
"""Current wire conversion and texture decoding with owned retail data and native damage rasters."""
from pathlib import Path
import argparse,ast,hashlib,io,json,re,struct,subprocess
import numpy as np
from PIL import Image
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def methods(s,names):
 s=re.sub(r'^  static ','  public static ',s,flags=re.M)
 return '\n'.join(method(s,n)for n in names)
def frames(path):
 b=path.read_bytes();size,n,scale,version=struct.unpack_from('<IHBB',b);assert size==len(b)and version==16;at=8
 for i in range(n):
  length=struct.unpack_from('<I',b,at+8)[0];yield i,b[at+12:at+12+length];at+=12+length
 assert at==len(b)
def main():
 p=argparse.ArgumentParser();p.add_argument('--generation',type=Path,required=True);p.add_argument('--core',type=Path,required=True);p.add_argument('--extractor',type=Path,required=True);a=p.parse_args()
 out=ROOT/'build-native/normal-wire192';out.mkdir(parents=True,exist_ok=True);(out/'native-rgba').mkdir(exist_ok=True);src=out/'src';classes=out/'classes';classes.mkdir(exist_ok=True);classic=out/'classic';classic.mkdir(exist_ok=True);decoded=out/'decoded';decoded.mkdir(exist_ok=True)
 for kind in ['wirefram','grpwire','tranwire']:subprocess.run([str(a.extractor),str(a.core/'STARDAT.MPQ'),'unit/wirefram/'+kind+'.grp',str(classic/(kind+'.grp'))],check=True,capture_output=True)
 # The production Carbot pack maps this namespace into its own complete render directory.
 carbot=out/'carbot';target=carbot/'hd2/unit/wirefram';target.parent.mkdir(parents=True,exist_ok=True)
 if not target.exists():target.symlink_to(a.generation/'hd2/carbot/unit/wirefram',target_is_directory=True)
 entries=[];assets={}
 for style,base in [('HD',a.generation/'hd2'),('Carbot',a.generation/'hd2/carbot')]:
  for kind in ['wirefram','grpwire','tranwire']:
   path=base/('unit/wirefram/'+kind+'.dds.grp');assets[style+'/'+kind]=sha(path)
   for i,payload in frames(path):entries.append((style,'hd2/unit/wirefram/'+kind+'.dds.grp',i,payload))
 (out/'decode.tsv').write_text(''.join(f'{s}\t{p}\t{i}\t{n}.bin\n'for n,(s,p,i,b)in enumerate(entries)))
 tree=ast.parse((ROOT/'tests/run_results46.py').read_text());files=next(ast.literal_eval(n.value)for n in tree.body if isinstance(n,ast.Assign)and any(isinstance(t,ast.Name)and t.id=='sources'for t in n.targets));files={k:v for k,v in files.items()if k.startswith('android/graphics/')}
 files['android/graphics/Rect.java']='package android.graphics;public class Rect{public int left,top,right,bottom;public Rect(int l,int t,int r,int b){left=l;top=t;right=r;bottom=b;} public boolean isEmpty(){return right<=left||bottom<=top;}}'
 files['android/graphics/Bitmap.java']=files['android/graphics/Bitmap.java'].replace('public void recycle()', 'public int generation=1;public int getGenerationId(){return generation;}public int getAllocationByteCount(){return getWidth()*getHeight()*4;}public void setPixels(int[]p,int o,int stride,int x,int y,int w,int h){image.setRGB(x,y,w,h,p,o,stride);generation++;}public void recycle()')
 files['android/graphics/Paint.java']=files['android/graphics/Paint.java'].replace('public void setAlpha(', 'public boolean filter;public void setFilterBitmap(boolean v){filter=v;}public void setAlpha(')
 files['android/graphics/Canvas.java']=files['android/graphics/Canvas.java'].replace('public void translate(', 'public void scale(float x,float y){g.scale(x,y);}public void translate(').replace('public void drawBitmap(Bitmap b,Object src,RectF dst,Paint p){','public void drawBitmap(Bitmap b,Object src,RectF dst,Paint p){g.setRenderingHint(RenderingHints.KEY_INTERPOLATION,p.filter?RenderingHints.VALUE_INTERPOLATION_BILINEAR:RenderingHints.VALUE_INTERPOLATION_NEAREST_NEIGHBOR);')
 files['org/openbw/androidtest/CarbotPack141.java']='package org.openbw.androidtest;import java.io.*;class CarbotPack141{static boolean isRenderDirectory(File f){return f!=null&&f.getName().equals("carbot");}}'
 files['org/openbw/androidtest/LaunchTiming205.java']='package org.openbw.androidtest;class LaunchTiming205{static void count(String a,String b,long v){}static Span span(String a,String b){return new Span();}static class Span implements AutoCloseable{public void close(){}}}'
 files['org/openbw/androidtest/GameLocales149.java']='package org.openbw.androidtest;import java.io.*;class GameLocales149{static File mediaFile(String p){return null;}}'
 files['org/openbw/androidtest/NativeArt.java']='package org.openbw.androidtest;import android.graphics.*;class NativeArt{static final Paint PIXELS=new Paint();}'
 art=(SRC/'RemasteredArt.java').read_text();prefix=art[:art.index('  static void draw(Canvas')];body=prefix+methods(art,['draw','wire','visibleBounds','wireFallback192','over','group','texture','u16','u32','color565','mix','channel','decodeDds'])+'\n}'
 files['org/openbw/androidtest/RemasteredArt.java']=body
 hud=(SRC/'NativeHud.java').read_text();files['org/openbw/androidtest/NativeHud.java']='package org.openbw.androidtest;import android.graphics.*;class NativeHud{float extra;boolean compactConsole137,largeGroupIcons;Bitmap consoleBitmap137;Paint consolePaint137=new Paint();NativeHud(){consolePaint137.setFilterBitmap(true);}'+methods(hud,['image','infoOffset136','selectionIconRect125'])+'}'
 files['org/openbw/androidtest/Wire192Harness.java']=(ROOT/'tests/Wire192Harness.java.in').read_text()
 tracked=[SRC/'RemasteredArt.java',SRC/'NativeHud.java',ROOT/'tests/run_results46.py',ROOT/'tests/run_lobby_ui94.py',ROOT/'tests/native_wireframes11.cpp',ROOT/'tests/native_wire192.cpp',ROOT/'native/runtime.cpp',ROOT/'native/generated/wasm_backend.cpp',ROOT/'native-engine/ui/ui.h',Path(__file__),ROOT/'tests/Wire192Harness.java.in']
 before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 for name,text in files.items():file=src/name;file.parent.mkdir(parents=True,exist_ok=True);file.write_text(text)
 jdk=ROOT/'.tools/jdk-17.0.21+9'
 build=subprocess.run([str(jdk/'bin/javac'),'--release','8','-d',str(classes),*map(str,src.rglob('*.java'))],capture_output=True,text=True);(out/'compile.log').write_text(build.stdout+build.stderr);print(build.stdout+build.stderr);build.check_returncode()
 native_inputs=[ROOT/'tests/native_wire192.cpp',ROOT/'tests/native_wireframes11.cpp',ROOT/'native/generated/wasm_backend.cpp',*sorted((ROOT/'native').rglob('*.h')),*sorted((ROOT/'native').glob('*.cpp')),*sorted((ROOT/'native-engine').rglob('*.h'))]
 native_fingerprint={str(f.relative_to(ROOT)):sha(f)for f in native_inputs};stamp=out/'native-source.json'
 if not (out/'native-wire192').exists() or not stamp.exists() or json.loads(stamp.read_text())!=native_fingerprint:
  subprocess.run(['gcc','-O2','-c',str(ROOT/'vendor/libsmacker/smacker.c'),'-o',str(out/'smacker.o')],check=True)
  cmd=['g++','-std=c++17','-O0','-g0','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']+['-I'+str(ROOT/p)for p in ('native-engine','native-engine/ui','native-engine/web')]+[str(ROOT/'tests/native_wire192.cpp'),str(ROOT/'native/generated/wasm_backend.cpp'),str(out/'smacker.o'),'-o',str(out/'native-wire192')]
  build=subprocess.run(cmd,capture_output=True,text=True);(out/'native-build.log').write_text(build.stdout+build.stderr);build.check_returncode();stamp.write_text(json.dumps(native_fingerprint,sort_keys=True))
 native=subprocess.run([str(out/'native-wire192'),str(a.core),str(out/'native-rgba'),'fixed'],capture_output=True,text=True);(out/'native-run.log').write_text(native.stdout+native.stderr);native.check_returncode()
 run=subprocess.run([str(jdk/'bin/java'),'-Djava.awt.headless=true','-cp',str(classes),'org.openbw.androidtest.Wire192Harness',str(a.generation),str(carbot),str(classic),str(out/'native-rgba'),str(out)],capture_output=True,text=True);(out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr);run.check_returncode();result=json.loads(next(s[7:]for s in run.stdout.splitlines()if s.startswith('RESULT ')))
 failures=[];maximum=0;pixels=0
 for n,(style,path,i,payload)in enumerate(entries):
  b=(decoded/f'{n}.bin').read_bytes();w,h=struct.unpack_from('>II',b);v=np.frombuffer(b[8:],dtype='>u4').reshape(h,w);actual=np.stack([(v>>16)&255,(v>>8)&255,v&255,v>>24],axis=2).astype(np.int16);expected=np.asarray(Image.open(io.BytesIO(payload)).convert('RGBA')).astype(np.int16);diff=int(np.max(np.abs(actual-expected)));maximum=max(maximum,diff);pixels+=w*h
  if diff>1:failures.append([style,path,i,diff])
 stable=before=={str(f.relative_to(ROOT)):sha(f)for f in tracked};assert stable,'Sources changed during wire run';assert not failures,failures[:10]
 report={'passed':True,'sourceSha256':before,'sourceUnchangedDuringRun':stable,'ownedAssetSha256':assets,'coreSha256':{p.name:sha(p)for p in a.core.iterdir()if p.suffix.lower()=='.mpq'},'nativeFixture':{'binarySha256':sha(out/'native-wire192'),'sourceDigest':hashlib.sha256(json.dumps(native_fingerprint,sort_keys=True).encode()).hexdigest(),'log':native.stdout.strip(),'compileLogSha256':sha(out/'native-build.log')},'results':result,'ddsComparison':{'reference':'Pillow','pixels':pixels,'maxChannelDifference':maximum,'failures':failures},'renders':[{'name':p.name,'sha256':sha(p)}for p in out.glob('wire-*.png')],'physicalDeviceTested':False,'limits':['Actual owned HD/Carbot DDS frames and actual native-renderer damage pixels. No retail game assets are included in source.','Production RemasteredArt decoder/converter/draw and NativeHud image/group-layout methods execute on a host Bitmap/Canvas adapter; Android GPU output and physical phone input remain untested.','Carbot test view maps only the wire namespace; complete pack activation and install are covered separately.','Native damage thresholds/randomized part order remain the existing engine behavior; this change preserves supplied palette bands.']}
 (ROOT/'validation/normal-wire192.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
