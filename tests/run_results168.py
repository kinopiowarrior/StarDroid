#!/usr/bin/env python3
"""Render source-bound retail Remastered score artwork and verify results composition."""
from pathlib import Path
import argparse,ast,hashlib,json,os,re,subprocess,textwrap,zipfile,shutil
from run_lobby_ui94 import method
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--baseline-source',type=Path,required=True);p.add_argument('--data',type=Path,required=True);p.add_argument('--hd-data',type=Path,required=True);a=p.parse_args();out=ROOT/'build-native/results168';out.mkdir(parents=True,exist_ok=True)
 # An imported Carbot render directory overlays its art on the normal pack.
 # Keep this private test mirror as symlinks; never ship proprietary textures.
 hdroot=(a.hd_data/'hd2').resolve();carbot=out/'private/carbot';shutil.rmtree(carbot,ignore_errors=True)
 for root in [hdroot,hdroot/'carbot']:
  for f in root.rglob('*'):
   rel=f.relative_to(root)
   if f.is_file()and 'carbot'not in rel.parts:
    dest=carbot/'hd2'/rel;dest.parent.mkdir(parents=True,exist_ok=True)
    if dest.is_symlink():dest.unlink()
    dest.symlink_to(f)
 font=out/'private/wide-heading.ttf';font.parent.mkdir(parents=True,exist_ok=True)
 fb=FontBuilder(1000,isTTF=True);glyphs=['.notdef']+[f'g{c}'for c in range(32,127)];fb.setupGlyphOrder(glyphs);fb.setupCharacterMap({c:f'g{c}'for c in range(32,127)});outlines={}
 for n in glyphs:
  pen=TTGlyphPen(None)
  if n!='g32':pen.moveTo((0,0));pen.lineTo((1100,0));pen.lineTo((1100,800));pen.lineTo((0,800));pen.closePath()
  outlines[n]=pen.glyph()
 fb.setupGlyf(outlines);fb.setupHorizontalMetrics({n:(1250,0)for n in glyphs});fb.setupHorizontalHeader(ascent=800,descent=-200);fb.setupNameTable({'familyName':'Results167 Wide Fixture','styleName':'Regular','uniqueFontIdentifier':'Results167','fullName':'Results167 Wide Fixture','psName':'Results167-Wide'});fb.setupOS2(sTypoAscender=800,sTypoDescender=-200,usWinAscent=800,usWinDescent=200);fb.setupPost();fb.setupMaxp();fb.save(font)
 assets=out/'private/assets';extract=out/'private/extract';extract.parent.mkdir(parents=True,exist_ok=True)
 if not extract.exists():subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-O0','-I'+str(ROOT/'native-engine'),str(ROOT/'tests/extract_interface46.cpp'),'-o',str(extract)],check=True)
 def get(name):
  dest=assets/'0'/name;dest.parent.mkdir(parents=True,exist_ok=True)
  if dest.exists():return
  for arc in ['patch_rt.mpq','BrooDat.mpq','StarDat.mpq','StarCraft.mpq','BroodWar.mpq']:
   if not (a.data/arc).is_file():continue
   if subprocess.run([str(extract),str(a.data/arc),name.replace('/','\\'),str(dest)],capture_output=True).returncode==0:return
 names=['rez/gluscore.bin','glue/palmm/tfont.pcx']
 for pal in ['nl','tv','td','zv','zd','pv','pd']:
  names += ['glue/pal'+pal+'/'+s+'.pcx'for s in ['backgnd','tfont','teffect']]
 for key in ['tv','td','zv','zd','pv','pd']:
  names += ['glue/score'+key+'/'+s+'.pcx'for s in ['pmain','pinset','scorebox','untab']]+['glue/score'+key+'/iscore.grp']
 names += [pre+'font'+size+'.fnt'for pre in ['font/','files/font/']for size in ['8','10','14','16','16x']]
 for name in names:get(name)
 adapter=(ROOT/'tests/run_replay_ui161.py').read_text();start=adapter.index(" adapter=(ROOT/'tests/run_remastered_ui.py').read_text()");end=adapter.index(" names=['ClassicLayouts140'",start)
 env={'ROOT':ROOT,'SRC':SRC,'ast':ast,'textwrap':textwrap};exec(compile(textwrap.dedent(adapter[start:end]),'<retained AWT adapter>','exec'),env);sources=env['sources']
 sources['org/openbw/androidtest/NativeHud.java']='package org.openbw.androidtest;class NativeHud{static int number(String[]s,int i,int d){try{return Integer.parseInt(s[i]);}catch(Exception e){return d;}}}'
 sources['org/openbw/androidtest/NativeData.java']=sources['org/openbw/androidtest/NativeData.java'].replace('class NativeData{','class NativeData{static long u32(byte[]b,int p){return ((b[p]&255L)|((b[p+1]&255L)<<8)|((b[p+2]&255L)<<16)|((b[p+3]&255L)<<24));}')
 sources['org/openbw/androidtest/RemasteredPack.java']='package org.openbw.androidtest;class RemasteredPack{interface Progress{}static void check(Progress p,String s,int n,int m){}}'
 sources['org/openbw/androidtest/NativeBridge.java']=sources['org/openbw/androidtest/NativeBridge.java'].replace('static boolean playing(int c){return false;}','static boolean playing(int c){return false;}')
 sources['org/openbw/androidtest/MusicThemes.java']='package org.openbw.androidtest;class MusicThemes{static int appendedThemeMs(byte[]a,byte[]b){return 0;}}'
 sources['org/openbw/androidtest/GameLocales149.java']=sources['org/openbw/androidtest/GameLocales149.java'].replace('class GameLocales149{','class GameLocales149{static java.io.File generation(){return null;}')
 sources['android/graphics/Bitmap.java']=sources['android/graphics/Bitmap.java'].replace('public class Bitmap {','public class Bitmap {public int getGenerationId(){return 1;}')
 # Model the Android SRC replacement used only when assembling the cached panel.
 sources['android/graphics/Xfermode.java']='package android.graphics;public class Xfermode {}'
 sources['android/graphics/PorterDuffXfermode.java']='package android.graphics;public class PorterDuffXfermode extends Xfermode {public final PorterDuff.Mode mode;public PorterDuffXfermode(PorterDuff.Mode m){mode=m;}}'
 sources['android/graphics/PorterDuff.java']=sources['android/graphics/PorterDuff.java'].replace('DST_IN,MULTIPLY,CLEAR','DST_IN,MULTIPLY,CLEAR,SRC,SRC_OVER')
 sources['android/graphics/Paint.java']=sources['android/graphics/Paint.java'].replace('public void setXfermode(PorterDuffXfermode x){}','').replace('public class Paint{','public class Paint{public Xfermode xfermode;public Xfermode setXfermode(Xfermode next){Xfermode old=xfermode;xfermode=next;return old;}')
 canvas=sources['android/graphics/Canvas.java']
 canvas=canvas.replace('public class Canvas{','public class Canvas{public static final java.util.List<Draw>allDraws=new java.util.ArrayList<>();').replace('g.setRenderingHint(RenderingHints.KEY_INTERPOLATION,p!=null', 'allDraws.add(draws.get(draws.size()-1));g.setRenderingHint(RenderingHints.KEY_INTERPOLATION,p!=null')
 prefix='java.awt.Composite previousComposite=g.getComposite();if(p!=null&&p.xfermode instanceof PorterDuffXfermode&&((PorterDuffXfermode)p.xfermode).mode==PorterDuff.Mode.SRC)g.setComposite(java.awt.AlphaComposite.Src);'
 canvas=canvas.replace('public void drawBitmap(Bitmap b,float x,float y,Paint p){','public void drawBitmap(Bitmap b,float x,float y,Paint p){'+prefix).replace('public void drawBitmap(Bitmap b,Object src,RectF dst,Paint p){','public void drawBitmap(Bitmap b,Object src,RectF dst,Paint p){'+prefix)
 canvas=canvas.replace('g.drawImage(colored(b,p),imageTransform,null);','g.drawImage(colored(b,p),imageTransform,null);g.setComposite(previousComposite);').replace('g.drawImage(img,t,null);','g.drawImage(img,t,null);g.setComposite(previousComposite);')
 sources['android/graphics/Canvas.java']=canvas

 names=['ClassicLayouts140','ClassicImages140','NativeArt','NativeGlue','RemasteredArt','RemasteredMenu','RemasteredFont','PortraitLayout134','FrontendViewport131','MenuLabels','MenuHotkeys','ClassicFontCipher','GameLanguage','PortText','NativeMapInfo','NativeScenarioText','MapExpansion116','ClassicMovies140','CinematicCatalog','NativeResults','HudCache165','ResultsPanel167','MatchOutcome','ReplayMenuLayout160']
 baseline={}
 with zipfile.ZipFile(a.baseline_source)as z:
  for n in z.namelist():
   if '/app/src/main/java/'in n:baseline[n.split('/app/src/main/java/',1)[1]]=z.read(n).decode()
 tracked=[SRC/(n+'.java')for n in names]+[SRC/'NativeSurface.java',Path(__file__),ROOT/'tests/Results168Harness.java.in']+[ROOT/'tests'/n for n in ['run_replay_ui161.py','run_lobby_ui94.py','run_remastered_ui.py','run_ui113.py','run_menu_recovery.py','run_results46.py','extract_interface46.cpp']]
 before={str(f.relative_to(ROOT)):sha(f)for f in tracked};results={}
 for variant in (['fixed'] if os.environ.get('RESULTS168_QUICK')=='1' else ['before','fixed']):
  target=out/variant;source=target/'src';classes=target/'classes';shutil.rmtree(target/'private',ignore_errors=True);shutil.rmtree(source,ignore_errors=True);shutil.rmtree(classes,ignore_errors=True);classes.mkdir(parents=True,exist_ok=True)
  for old_capture in target.glob('*.png'):old_capture.unlink()
  all_sources=dict(sources)
  for name in names:
   k='org/openbw/androidtest/'+name+'.java';all_sources[k]=baseline.get(k,(SRC/(name+'.java')).read_text())if variant=='before'else(SRC/(name+'.java')).read_text()
  # Record inputs to the real font draw routine without replacing its body.
  art_key='org/openbw/androidtest/NativeArt.java'
  all_sources[art_key]=all_sources[art_key].replace('  static final class Font {','  static final class Font {static final java.util.List<String> trace162=new java.util.ArrayList<>();').replace('        int lineHeight) {','        int lineHeight) {trace162.add(s);')
  surface=baseline['org/openbw/androidtest/NativeSurface.java']if variant=='before'else(SRC/'NativeSurface.java').read_text()
  methods='\n'.join(method(surface.replace('  static int musicTrack140(', '  public static int musicTrack140('),n)for n in ['showResults','music','musicTrack140'])
  if 'private void musicRace162'in surface:methods+='\n'+method(surface,'musicRace162')
  harness=(ROOT/'tests/Results168Harness.java.in').read_text().replace('/* ACTUAL_SURFACE_METHODS */',methods)
  all_sources['org/openbw/androidtest/Results168Harness.java']=harness
  for n,t in all_sources.items():f=source/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(t)
  jdk=ROOT/'.tools/jdk-17.0.21+9/bin';jar=ROOT/'build-native/test-deps/json.jar';assert jar.exists()
  run=subprocess.run([str(jdk/'javac'),'--release','8','-encoding','UTF-8','-cp',str(jar),'-d',str(classes),*map(str,source.rglob('*.java'))],capture_output=True,text=True);(target/'compile.log').write_text(run.stdout+run.stderr);assert run.returncode==0,run.stderr[-10000:]
  run=subprocess.run([str(jdk/'java'),'-Djava.awt.headless=true','-Xmx2g','-cp',str(classes)+os.pathsep+str(jar),'org.openbw.androidtest.Results168Harness',str(assets),str(target),variant,str(ROOT/'app/src/main/assets/native/ui-languages.tsv'),str(font),str(a.hd_data),str(carbot)],capture_output=True,text=True);(target/'run.log').write_text(run.stdout+run.stderr);assert run.returncode==0,run.stderr[-10000:]
  results[variant]=json.loads(next(x[7:]for x in run.stdout.splitlines()if x.startswith('RESULT ')));print(variant,results[variant])
 assert results['fixed']['violations']==0
 classic_equal=False
 if not os.environ.get('RESULTS168_QUICK')=='1':
  assert results['before']['violations']>0,'The actual-asset baseline defect must reproduce'
  classic_equal=all(sha(f)==sha(out/'fixed'/f.name)for f in (out/'before').glob('classic-*.png'))
  assert classic_equal,'Classic output changed from the shipped 167 source'
 assert before=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Sources changed during test'
 captures={str(f.relative_to(out)):sha(f)for f in out.rglob('*.png')}
 report=dict(passed=True,build=168,sourceSha256=before,sourceStableDuringRun=True,baselineArchiveSha256=sha(a.baseline_source),baselineSourceSha256=sha(a.baseline_source),results=results,classicAllSixThemesPixelIdenticalTo167=classic_equal,captures=captures,originalAssetsSha256={str(f.relative_to(assets)):sha(f)for f in assets.rglob('*')if f.is_file()},retailHdAssetsSha256={str(f.relative_to(hdroot)):sha(f)for f in hdroot.rglob('*')if f.is_file()},physicalAndroidTested=False,scope='Production results-only frame composition with genuine retail Classic, Remastered and Carbot artwork, all six race/outcome themes, widths, tabs, alpha edges and cache lifecycle.',limitations=['Retail Classic fixture assets are read from user-supplied archives and are not distributed. Remastered textures are extracted from the user-supplied retail archives; these proprietary assets are hashed but not distributed.','AWT Canvas raster adapter; no physical Android GPU/touch verification.'])
 (out/'probe.json' if os.environ.get('RESULTS168_QUICK')=='1' else ROOT/'validation/results-ui168.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
