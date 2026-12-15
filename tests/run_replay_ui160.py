#!/usr/bin/env python3
"""Original-art replay browser/results render regression; private fixtures stay in build-native."""
from pathlib import Path
import argparse,ast,hashlib,json,os,re,subprocess,textwrap,zipfile,struct,shutil
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--baseline-source',type=Path,required=True);p.add_argument('--data',type=Path,required=True);a=p.parse_args()
 out=ROOT/'build-native/replay-ui160';out.mkdir(parents=True,exist_ok=True)
 assets=out/'private/assets';extract=out/'private/extract';extract.parent.mkdir(parents=True,exist_ok=True)
 if not extract.exists():subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-O0','-I'+str(ROOT/'native-engine'),str(ROOT/'tests/extract_interface46.cpp'),'-o',str(extract)],check=True)
 def get(name):
  dest=assets/'0'/name;dest.parent.mkdir(parents=True,exist_ok=True)
  if dest.exists():return dest.read_bytes()
  for arc in ['patch_rt.mpq','BrooDat.mpq','StarDat.mpq','StarCraft.mpq','BroodWar.mpq']:
   run=subprocess.run([str(extract),str(a.data/arc),name.replace('/','\\'),str(dest)],capture_output=True)
   if run.returncode==0:return dest.read_bytes()
  return None
 names=['rez/gluload.bin','rez/glucustm.bin','rez/gluscore.bin','glue/load/pinfo.pcx']
 for n in names[:3]:
  b=get(n)
  names += [s.decode('cp1252').replace('\\','/').lower() for s in re.findall(rb'(?:glue|GLUE)[^\x00]*?\.[pP][cC][xX]',b)]
 for pal in ['nl','tv','td','zv','zd','pv','pd']:
  names += ['glue/pal'+pal+'/'+s+'.pcx'for s in ['backgnd','tfont','teffect']]
 for key in ['tv','td','zv','zd','pv','pd']:
  names += ['glue/score'+key+'/'+s+'.pcx'for s in ['pmain','pinset','scorebox','untab']]+['glue/score'+key+'/iscore.grp']
 names += [pre+'font'+size+'.fnt'for pre in ['font/','files/font/']for size in ['8','10','14','16','16x']]
 for name in sorted(set(names)):get(name)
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

 sources['org/openbw/androidtest/NativeBridge.java']=sources['org/openbw/androidtest/NativeBridge.java'].replace('final class NativeBridge {','final class NativeBridge {static boolean playing(int c){return false;}static void sound(byte[]b,int c,boolean loop){}static byte[]replay(){return new byte[32];}')
 sources.pop('org/openbw/androidtest/NativePortrait.java',None)
 names=['ClassicLayouts140','NativeArt','NativeGlue','RemasteredArt','RemasteredMenu','RemasteredFont','PortraitLayout134','FrontendViewport131','MenuLabels','MenuHotkeys','ClassicFontCipher','GameLanguage','PortText','NativeMapInfo','NativeScenarioText','MapExpansion116','ClassicMovies140','CinematicCatalog','NativeResults','MatchOutcome','ReplayMenuLayout160']
 base={}
 with zipfile.ZipFile(a.baseline_source)as z:
  for n in z.namelist():
   if '/app/src/main/java/' in n:base[n.split('/app/src/main/java/',1)[1]]=z.read(n).decode()
 tracked=[SRC/(n+'.java')for n in names]+[SRC/'NativeSurface.java',Path(__file__),ROOT/'tests/ReplayUi160Harness.java.in']+[ROOT/'tests'/n for n in ['run_lobby_ui94.py','run_remastered_ui.py','run_ui113.py','run_menu_recovery.py','run_results46.py','extract_interface46.cpp']]
 before={str(f.relative_to(ROOT)):sha(f)for f in tracked};results={}
 for variant in ['before','fixed']:
  target=out/variant;source=target/'src';classes=target/'classes';shutil.rmtree(source,ignore_errors=True);shutil.rmtree(classes,ignore_errors=True);classes.mkdir(parents=True,exist_ok=True)
  for image in target.glob('*.png'):image.unlink()
  all_sources=dict(sources)
  for n in names:
   key='org/openbw/androidtest/'+n+'.java';all_sources[key]=base.get(key,(SRC/(n+'.java')).read_text())if variant=='before'else(SRC/(n+'.java')).read_text()
  surface=base['org/openbw/androidtest/NativeSurface.java']if variant=='before'else(SRC/'NativeSurface.java').read_text()
  methods='\n'.join(method(surface.replace('  static int musicTrack140(', '  public static int musicTrack140('),n)for n in ['replayListBounds','replayMaxOffset','drawReplayBrowser','drawReplayDetails','drawReplayScrollbar','replayMenuAction','openSelectedReplay','music','musicTrack140','saveCurrentReplay','replayRecorded','replayExported','presentReplayAcknowledgement'])
  all_sources['org/openbw/androidtest/ReplayUi160Harness.java']=(ROOT/'tests/ReplayUi160Harness.java.in').read_text().replace('/* BROWSER_METHODS */',methods).replace('/* KEY_METHOD */',method(surface,'replayBrowserKey160')if variant=='fixed'else'boolean replayBrowserKey160(int symbol){return false;}')
  for n,t in all_sources.items():f=source/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(t)
  jdk=ROOT/'.tools/jdk-17.0.21+9/bin';jar=ROOT/'build-native/audio151/json-20240303.jar'
  run=subprocess.run([str(jdk/'javac'),'--release','8','-encoding','UTF-8','-cp',str(jar),'-d',str(classes),*map(str,source.rglob('*.java'))],capture_output=True,text=True);(target/'compile.log').write_text(run.stdout+run.stderr);assert run.returncode==0,run.stderr[-12000:]
  run=subprocess.run([str(jdk/'java'),'-Djava.awt.headless=true','-cp',str(classes)+os.pathsep+str(jar),'org.openbw.androidtest.ReplayUi160Harness',str(assets),str(target),variant,str(ROOT/'app/src/main/assets/native/ui-languages.tsv')],capture_output=True,text=True);(target/'run.log').write_text(run.stdout+run.stderr);assert run.returncode==0,run.stderr[-10000:]
  results[variant]=json.loads(next(x[7:]for x in run.stdout.splitlines()if x.startswith('RESULT ')));print(variant,results[variant])
 assert results['before']['browserRasterViolations']>0 and results['before']['scorePlacementViolations']>0 and results['before']['convertedBrowserViolations']>0
 assert results['fixed']['browserRasterViolations']==0 and results['fixed']['scorePlacementViolations']==0 and results['fixed']['convertedBrowserViolations']==0 and results['fixed']['wideGeometryViolations']==0
 from PIL import Image
 import numpy as np
 unchanged=[]
 for f in (out/'fixed').glob('*.png'):
  if f.name.endswith('-false.png')or f.name.endswith('size1.png')or f.name.startswith('unchanged-'):
   assert np.array_equal(np.array(Image.open(f)),np.array(Image.open(out/'before'/f.name))), 'Original layout regression '+f.name
   unchanged.append(f.name)
 assert before=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Sources changed during test'
 report=dict(passed=True,build=160,sourceSha256=before,baselineArchiveSha256=sha(a.baseline_source),results=results,unchangedRenders=sorted(unchanged),physicalAndroid=False,originalAssetsSha256={str(f.relative_to(assets)):sha(f)for f in assets.rglob('*')if f.is_file()},scope='Original PCX/BIN/font rendering through production NativeGlue/NativeResults and extracted browser methods. Reproduces natural-size imported panel overflow at2x/3x using faithful nearest-neighbor replicas and score Save Replay separation through a representative converted placement. Production converted metadata role lookup, Classic and synthesized HD DDS replacement paths, list scrolling, original Enter/Escape callbacks and empty-list disable, fractional phone canvas and widescreen entry/exit, unrelated custom-game frame, all race result modes, score transition/count timing, actual music path resolution and final-recording/deferred save acknowledgements.',limits=['Exact reporting user asset pack unavailable. Oversized PCX and displaced score widget cases are representative imported-layout fixtures, not a capture of their phone.','Android raster/JNI boundaries use retained AWT adapter; metadata/parsing and native replay execution tested separately.','Fractional transformed2x/3x replicas can differ at nearest-neighbor sampling boundaries; these cases require exact logical panel rectangles. Full raster equality is required at native scale and for all original1x widescreen assets. Fractional raster difference counts are reported separately and are not treated as layout violations.'])
 (ROOT/'validation/replay-ui160.json').write_text(json.dumps(report,indent=2)+'\n')

if __name__=='__main__':main()
