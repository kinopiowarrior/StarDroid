#!/usr/bin/env python3
"""Reproduce result-frame alignment and imported Classic opacity defects."""
from pathlib import Path
import argparse,ast,hashlib,json,os,re,subprocess,textwrap,zipfile,shutil
from run_lobby_ui94 import method
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--baseline-source',type=Path,required=True);p.add_argument('--data',type=Path,required=True);a=p.parse_args();out=ROOT/'build-native/results163';out.mkdir(parents=True,exist_ok=True)
 font=out/'private/wide-heading.ttf';font.parent.mkdir(parents=True,exist_ok=True)
 fb=FontBuilder(1000,isTTF=True);glyphs=['.notdef']+[f'g{c}'for c in range(32,127)];fb.setupGlyphOrder(glyphs);fb.setupCharacterMap({c:f'g{c}'for c in range(32,127)});outlines={}
 for n in glyphs:
  pen=TTGlyphPen(None)
  if n!='g32':pen.moveTo((0,0));pen.lineTo((1100,0));pen.lineTo((1100,800));pen.lineTo((0,800));pen.closePath()
  outlines[n]=pen.glyph()
 fb.setupGlyf(outlines);fb.setupHorizontalMetrics({n:(1250,0)for n in glyphs});fb.setupHorizontalHeader(ascent=800,descent=-200);fb.setupNameTable({'familyName':'Results163 Wide Fixture','styleName':'Regular','uniqueFontIdentifier':'Results163','fullName':'Results163 Wide Fixture','psName':'Results163-Wide'});fb.setupOS2(sTypoAscender=800,sTypoDescender=-200,usWinAscent=800,usWinDescent=200);fb.setupPost();fb.setupMaxp();fb.save(font)
 assets=out/'private/assets';extract=out/'private/extract';extract.parent.mkdir(parents=True,exist_ok=True)
 if not extract.exists():subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-O0','-I'+str(ROOT/'native-engine'),str(ROOT/'tests/extract_interface46.cpp'),'-o',str(extract)],check=True)
 def get(name):
  dest=assets/'0'/name;dest.parent.mkdir(parents=True,exist_ok=True)
  if dest.exists():return
  for arc in ['patch_rt.mpq','BrooDat.mpq','StarDat.mpq','StarCraft.mpq','BroodWar.mpq']:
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
 names=['ClassicLayouts140','ClassicImages140','NativeArt','NativeGlue','RemasteredArt','RemasteredMenu','RemasteredFont','PortraitLayout134','FrontendViewport131','MenuLabels','MenuHotkeys','ClassicFontCipher','GameLanguage','PortText','NativeMapInfo','NativeScenarioText','MapExpansion116','ClassicMovies140','CinematicCatalog','NativeResults','MatchOutcome','ReplayMenuLayout160']
 baseline={}
 with zipfile.ZipFile(a.baseline_source)as z:
  for n in z.namelist():
   if '/app/src/main/java/'in n:baseline[n.split('/app/src/main/java/',1)[1]]=z.read(n).decode()
 tracked=[SRC/(n+'.java')for n in names]+[SRC/'NativeSurface.java',Path(__file__),ROOT/'tests/Results163Harness.java.in']+[ROOT/'tests'/n for n in ['run_replay_ui161.py','run_lobby_ui94.py','run_remastered_ui.py','run_ui113.py','run_menu_recovery.py','run_results46.py','extract_interface46.cpp']]
 before={str(f.relative_to(ROOT)):sha(f)for f in tracked};results={}
 for variant in ['before','fixed']:
  target=out/variant;source=target/'src';classes=target/'classes';shutil.rmtree(target/'private',ignore_errors=True);shutil.rmtree(source,ignore_errors=True);shutil.rmtree(classes,ignore_errors=True);classes.mkdir(parents=True,exist_ok=True)
  all_sources=dict(sources)
  for name in names:
   k='org/openbw/androidtest/'+name+'.java';all_sources[k]=baseline.get(k,(SRC/(name+'.java')).read_text())if variant=='before'else(SRC/(name+'.java')).read_text()
  # Record inputs to the real font draw routine without replacing its body.
  art_key='org/openbw/androidtest/NativeArt.java'
  all_sources[art_key]=all_sources[art_key].replace('  static final class Font {','  static final class Font {static final java.util.List<String> trace162=new java.util.ArrayList<>();').replace('        int lineHeight) {','        int lineHeight) {trace162.add(s);')
  surface=baseline['org/openbw/androidtest/NativeSurface.java']if variant=='before'else(SRC/'NativeSurface.java').read_text()
  methods='\n'.join(method(surface.replace('  static int musicTrack140(', '  public static int musicTrack140('),n)for n in ['showResults','music','musicTrack140'])
  if 'private void musicRace162'in surface:methods+='\n'+method(surface,'musicRace162')
  harness=(ROOT/'tests/Results163Harness.java.in').read_text().replace('/* ACTUAL_SURFACE_METHODS */',methods)
  all_sources['org/openbw/androidtest/Results163Harness.java']=harness
  for n,t in all_sources.items():f=source/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(t)
  jdk=ROOT/'.tools/jdk-17.0.21+9/bin';jar=ROOT/'build-native/test-deps/json.jar';assert jar.exists()
  run=subprocess.run([str(jdk/'javac'),'--release','8','-encoding','UTF-8','-cp',str(jar),'-d',str(classes),*map(str,source.rglob('*.java'))],capture_output=True,text=True);(target/'compile.log').write_text(run.stdout+run.stderr);assert run.returncode==0,run.stderr[-10000:]
  run=subprocess.run([str(jdk/'java'),'-Djava.awt.headless=true','-cp',str(classes)+os.pathsep+str(jar),'org.openbw.androidtest.Results163Harness',str(assets),str(target),variant,str(ROOT/'app/src/main/assets/native/ui-languages.tsv'),str(font)],capture_output=True,text=True);(target/'run.log').write_text(run.stdout+run.stderr);assert run.returncode==0,run.stderr[-10000:]
  results[variant]=json.loads(next(x[7:]for x in run.stdout.splitlines()if x.startswith('RESULT ')));print(variant,results[variant])
 assert results['before']['violations']>0 and results['fixed']['violations']==0
 assert before=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Sources changed during test'
 captures={str(f.relative_to(out)):sha(f)for f in out.rglob('*.png')}
 classicExact=all((out/'before'/name).read_bytes()==(out/'fixed'/name).read_bytes()for name in [p.name for p in (out/'before').glob('classic-*.png')]);assert classicExact
 report=dict(classicBaselinePixelExact=classicExact,observerExplicitWinner=True,observerSurvivingSideMask=True,observerFallbackUsesParticipatingRaces=True,hdViewportLeftAnchored=True,hdElapsedJoinedToMainWindow=True,hdTwoAndThreeFooterPacks=True,passed=True,build=163,sourceSha256=before,baselineArchiveSha256=sha(a.baseline_source),results=results,captures=captures,originalAssetsSha256={str(f.relative_to(assets)):sha(f)for f in assets.rglob('*')if f.is_file()},physicalAndroidTested=False,headingFontSha256=sha(font),headingFontFixture='Authored rectangular OpenType glyphs with deliberately wide metrics; genuine RemasteredFont loading/drawing path, not a retail font identity claim.',scope='Build 163 left-anchored joined HD score frame and observer race selection. Actual NativeResults, ClassicImages140 DDS-to-PCX conversion and extracted actual showResults/music callbacks. Six race/outcome palettes; existing wrong-palette Classic imports; independently authored HD red-frame geometry with asymmetric body, unequal tabs, joined two-button and detached three-button footers; viewport sizes640/853 and physical1536x709; correct winners, draws and presentation-only music race.',limitations=['No genuine imported HD texture pack was supplied. The independent HD topology reproduces the screenshot frame/label separation; it does not prove retail texture identity.','AWT Android Canvas adapter, not physical phone rendering.'])
 (ROOT/'validation/results-ui163.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
