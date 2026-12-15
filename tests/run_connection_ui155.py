#!/usr/bin/env python3
"""Render production menu constructor/static panels and the connection controls.

Caller-owned original demo files stay in build-native. Android drawing runs on
the retained AWT adapter; synthetic replacement textures exercise HD routing.
"""
from pathlib import Path
import argparse,ast,hashlib,json,os,re,subprocess,textwrap,zipfile
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def block(text,start):
 at=text.index(start);brace=text.index('{',at);depth=1;end=brace+1
 while depth:
  if text[end]=='{':depth+=1
  elif text[end]=='}':depth-=1
  end+=1
 return text[at:end]
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['java-home','json-jar','original-assets','baseline-source']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--patch-assets',type=Path);p.add_argument('--output',type=Path,default=ROOT/'build-native/connection155/check');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 adapter=(ROOT/'tests/run_remastered_ui.py').read_text();start=adapter.index(" adapter=(ROOT/'tests/run_ui113.py').read_text()");end=adapter.index(' harness=a.harness.read_text()',start)
 env={'ROOT':ROOT,'SRC':SRC,'ast':ast,'textwrap':textwrap};exec(compile(textwrap.dedent(adapter[start:end]),'<retained AWT adapter>','exec'),env);sources=env['sources']
 sources.pop('org/openbw/androidtest/NativePortrait.java',None)
 sources['org/openbw/androidtest/Hd2Movie.java']='''package org.openbw.androidtest;import android.graphics.*;class Hd2Movie{Hd2Movie(java.io.File f,int w,int h){}Hd2Movie(java.io.File f,int w,int h,boolean classic){}Hd2Movie(java.io.File f,int w,int h,boolean classic,boolean cinema){}static void closeClassicResources140(){}void hold(){}boolean prepareHandoffFrame(double t,boolean loop){return true;}boolean prepareStartFrame153(boolean loop){return true;}boolean drawLastFrame(Canvas c,float x,float y,float w,float h,Paint p){return false;}boolean draw(Canvas c,float x,float y,float w,float h,double t,boolean l,Paint p){return false;}void prepareFrame(double t,boolean loop){}boolean failed(){return true;}boolean hasFrame(){return false;}long durationMs(){return -1;}int displayWidth(){return 0;}int displayHeight(){return 0;}void close(){}}'''
 sources['org/openbw/androidtest/CinematicAudio144.java']='package org.openbw.androidtest;class CinematicAudio144{CinematicAudio144(java.io.File f){}void sync(boolean p,float g,boolean r){}long positionMs(){return 0;}boolean completed(){return true;}void close(){}}'
 sources['org/openbw/androidtest/CarbotPack141.java']='package org.openbw.androidtest;class CarbotPack141{static boolean isRenderDirectory(java.io.File f){return f!=null&&f.getName().equals("carbot");}}'
 sources['org/openbw/androidtest/GameLocales149.java']='package org.openbw.androidtest;class GameLocales149{static String campaignCode(){return "enUS";}static String installedText(String t){return null;}static java.io.File mediaFile(String p){return null;}static java.util.List<java.io.File> mediaFiles(String p){return java.util.Collections.emptyList();}}'
 sources['org/openbw/androidtest/CoreDataDiagnostics139.java']='package org.openbw.androidtest;class CoreDataDiagnostics139{static void asset(String n,int s,int b){}static void rejectedAsset(String n,int s,String e){}}'
 sources['android/graphics/Paint.java']=sources['android/graphics/Paint.java'].replace('public class Paint{','public class Paint{public static final int FILTER_BITMAP_FLAG=2;')
 # Model Android bitmap density only for the position overload. Explicit
 # destination rectangles are density-independent; these are host tests, not
 # a claim that the reporter's phone uses a particular density.
 sources['android/graphics/Bitmap.java']=sources['android/graphics/Bitmap.java'].replace('public class Bitmap {','public class Bitmap {public int density=160;public int getDensity(){return density;}public void setDensity(int d){density=d;}')
 canvas=sources['android/graphics/Canvas.java'].replace('public class Canvas{','public class Canvas{public int density=160;public int getDensity(){return density;}public void setDensity(int d){density=d;}public static class Draw{public Bitmap bitmap;public RectF bounds;Draw(Bitmap b,RectF r){bitmap=b;bounds=r;}}public final java.util.List<Draw>draws=new java.util.ArrayList<>();')
 canvas=canvas.replace('public void drawBitmap(Bitmap b,float x,float y,Paint p){','public void drawBitmap(Bitmap b,float x,float y,Paint p){float factor=b.getDensity()>0&&density>0?density/(float)b.getDensity():1;draws.add(new Draw(b,new RectF(x,y,x+b.getWidth()*factor,y+b.getHeight()*factor)));')
 canvas=canvas.replace('g.drawImage(colored(b,p),AffineTransform.getTranslateInstance(x,y),null);','AffineTransform imageTransform=AffineTransform.getTranslateInstance(x,y);imageTransform.scale(factor,factor);g.drawImage(colored(b,p),imageTransform,null);')
 canvas=canvas.replace('public void drawBitmap(Bitmap b,Object src,RectF dst,Paint p){','public void drawBitmap(Bitmap b,Object src,RectF dst,Paint p){draws.add(new Draw(b,new RectF(dst.left,dst.top,dst.right,dst.bottom)));')
 sources['android/graphics/Canvas.java']=canvas
 surface=(SRC/'NativeSurface.java').read_text();connection=block(surface,'    if(nearbyStage.equals("connection")) {')
 harness=(ROOT/'tests/ConnectionUi155Harness.java.in').read_text().replace('/* CONNECTION_BRANCH */',connection)
 sources['org/openbw/androidtest/ConnectionUi155Harness.java']=harness
 names=['ClassicLayouts140','NativeArt','NativeGlue','RemasteredArt','RemasteredMenu','RemasteredFont','PortraitLayout134','FrontendViewport131','MenuLabels','ClassicFontCipher','GameLanguage','PortText','NativeMapInfo','NativeScenarioText','MapExpansion116','ClassicMovies140','CinematicCatalog']
 # A narrowly scoped production helper added for this fix is compiled as-is.
 names += [f.stem for f in SRC.glob('*155.java') if f.stem not in names]
 tracked=[SRC/(n+'.java')for n in names]+[SRC/'NativeSurface.java',Path(__file__),ROOT/'tests/ConnectionUi155Harness.java.in',ROOT/'tests/run_remastered_ui.py',ROOT/'tests/run_ui113.py',ROOT/'tests/run_menu_recovery.py',ROOT/'tests/run_results46.py']
 before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 base={}
 with zipfile.ZipFile(a.baseline_source)as z:
  for n in z.namelist():
   if '/app/src/main/java/' in n:base[n.split('/app/src/main/java/',1)[1]]=z.read(n).decode()
 results={}
 if a.patch_assets:
  import shutil
  combined=out/'combined-assets'
  shutil.copytree(a.original_assets,combined,dirs_exist_ok=True)
  for f in a.patch_assets.rglob('*'):
   if f.is_file()and f.suffix in ('.bin','.pcx'):
    dest=combined/'2'/f.relative_to(a.patch_assets);dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(f,dest)
  a.original_assets=combined
 for variant in ['before','fixed']:
  target=out/variant;src=target/'src';classes=target/'classes';classes.mkdir(parents=True,exist_ok=True)
  for f in target.glob('*.png'):f.unlink()
  all_sources=dict(sources)
  if variant=='before':
   old_surface=base.get('org/openbw/androidtest/NativeSurface.java',surface)
   all_sources['org/openbw/androidtest/ConnectionUi155Harness.java']=harness.replace(connection,block(old_surface,'    if(nearbyStage.equals("connection")) {'))
  for n in names:
   rel='org/openbw/androidtest/'+n+'.java';all_sources[rel]=base.get(rel,(SRC/(n+'.java')).read_text())if variant=='before'else(SRC/(n+'.java')).read_text()
  for n,text in all_sources.items():
   f=src/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(text)
  cmd=[str(a.java_home/'bin/javac'),'--release','8','-encoding','UTF-8','-cp',str(a.json_jar),'-d',str(classes),*map(str,src.rglob('*.java'))]
  run=subprocess.run(cmd,text=True,capture_output=True);(target/'compile.log').write_text(run.stdout+run.stderr);assert run.returncode==0,(run.stdout+run.stderr)[-9000:]
  run=subprocess.run([str(a.java_home/'bin/java'),'-Djava.awt.headless=true','-cp',str(classes)+os.pathsep+str(a.json_jar),'org.openbw.androidtest.ConnectionUi155Harness',str(a.original_assets.resolve()),str(target)],capture_output=True,text=True)
  (target/'run.log').write_text(run.stdout+run.stderr);assert run.returncode==0,(run.stdout+run.stderr)[-9000:]
  results[variant]=json.loads(next(x[7:]for x in run.stdout.splitlines()if x.startswith('RESULT ')))
 assert before=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Production sources changed during tests'
 from PIL import Image
 import numpy as np
 baseline_cases=json.loads((out/'before/cases.json').read_text())
 identical=[];changed=[]
 for f in sorted((out/'fixed').glob('*.png')):
  other=out/'before'/f.name
  equal=np.array_equal(np.array(Image.open(f)),np.array(Image.open(other)))
  (identical if equal else changed).append(f.name)
  old=baseline_cases.get(f.stem,{})
  if f.name.startswith('unchanged-') or old.get('geometry') and old.get('pixels'):
   assert equal,'Unrelated or valid HD artwork changed: '+f.name
 assert results['before']['modernPathViolations']>0,'1.8.12 must reproduce the converted metadata path bypass'
 assert results['before']['densityViolations']>0,'Position draw must reproduce modeled density mismatch'
 assert results['before']['staleReplacementViolations']>0,'Classic stale replacement route must be exercised'
 assert results['fixed']['geometryViolations']==0,'Gateway drawing escaped its logical role bounds'
 assert results['fixed']['pixelViolations']==0,'Gateway image differs from independent authored-rectangle oracle'
 assert results['fixed']['diagnosticChecks']==6*results['fixed']['cases'],'Connection diagnostic coverage incomplete'
 report={'passed':True,'results':results,'unchangedRenders':identical,'changedRenders':changed,'sourceSha256':before,'baselineArchiveSha256':sha(a.baseline_source),'originalAssetsSha256':{str(f.relative_to(a.original_assets)):sha(f)for f in a.original_assets.rglob('*')if f.is_file()},'scope':'Production ClassicLayouts140 metadata conversion, NativeGlue constructor/static drawing, NativeArt PCX/BIN/palette decoding, RemasteredMenu metadata routing, RemasteredArt DDS decoding/replacement drawing, and exact connection branch from NativeSurface. Original1.16.1 layout plus synthesized metadata with the modern gateway path recorded in converted-core140.json. Original native raster plus1x/2x/3x/4x and noninteger-size replicas; Classic, HD, Carbot, partial packs, stale replacement and modeled bitmap-density mismatch. Entry/exit and fractional physical canvas transforms; six unchanged connection actions and six unrelated menus.','pixelOracle':'A separate Canvas subclass substitutes only the gateway draw into an authored340x234 rectangle in Classic/fallback, or the valid HD replacement pixel dimensions divided by2. All other production drawing runs unchanged; expected versus actual full-image pixels must match exactly. Unrelated scenes and valid HD/Carbot renders must also match1.8.12 byte-for-byte.','limits':['AWT host raster adapter, not an Android GPU/device render.','Exact reporter-installed assets and runtime diagnostics are unavailable. Modern path is recorded in prior conversion manifest; synthetic JSON geometry preserves original1.16.1 widgets. These tests establish a concrete1.8.12 bypass and bounded behavior, not the exact cause on the phone.','Movies are disabled in this static-layout harness; retained menu movie regression suite covers their unchanged code.']}
 (ROOT/'validation/connection-ui155.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':True,'results':results,'changed':len(changed),'unchanged':len(identical)}))
if __name__=='__main__':main()
