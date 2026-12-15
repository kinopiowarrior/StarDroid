#!/usr/bin/env python3
"""Regress Carbot cinema composition while exercising selected and fallback story locales."""
from pathlib import Path
import argparse,ast,hashlib,importlib.util,json,os,re,subprocess,textwrap,types
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def link(src,dst):
 dst.parent.mkdir(parents=True,exist_ok=True)
 if not dst.exists():os.link(src,dst)
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['generation','classic-core','extractor','java-home','json-jar','output']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/theater-locale149.json');a=p.parse_args();g=a.generation.resolve();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assert not out.is_relative_to(ROOT)
 view=out/'carbot-render141';view.mkdir(exist_ok=True)
 # Only caller-owned bytes; build the unchanged projection's relevant real paths.
 inputs={};mapping={}
 for folder in ['font','interstitials','locales','hd2/glue']:
  for f in (g/folder).rglob('*'):
   if not f.is_file():continue
   n=f.relative_to(g).as_posix()
   if folder=='locales' and not(n.endswith('_hd.txt')or n.endswith('carbot_interstitials.ui.json')):continue
   if folder=='interstitials' and not n.endswith('.webm'):continue
   mapping[n]=f
 for f in (g/'hd2/carbot/glue').rglob('*.dds'):mapping['hd2/'+f.relative_to(g/'hd2/carbot').as_posix()]=f
 required={'main_000.anim':'hd2/anim/carbot/main_000.anim','images.rel':'images.rel','hd2/unit/cmdicons/cmdicons.dds.grp':'hd2/carbot/unit/cmdicons/cmdicons.dds.grp'}
 for t in ['badlands','platform','install','ashworld','jungle','desert','ice','twilight']:required['hd2/tileset/'+t+'.dds.vr4']='hd2/carbot/tileset/'+t+'.dds.vr4'
 for r in ['terran','zerg','protoss']:required['hd2/game/consoles/'+r+'/console_center.dds']='hd2/carbot/game/consoles/'+r+'/console_center.dds'
 mapping.update({n:g/v for n,v in required.items()})
 for n,f in mapping.items():link(f,view/n);inputs[f.relative_to(g).as_posix()]=sha(f)
 (view/'carbot-ready141').write_text('StarDroid Cartooned presentation 141\n')
 targets={'font/font.gid'}|{prefix+'font'+s+'.fnt'for prefix in ['font/','files/font/']for s in ['8','10','14','16','16x']}
 targets|={'glue/palnl/'+s+'.pcx'for s in ['backgnd','tfont','teffect']}
 targets|={'glue/palta/terrana.pcx','glue/palta/tfont.pcx'}
 for n in targets:
  f=out/'classic/0'/n;f.parent.mkdir(parents=True,exist_ok=True)
  q=subprocess.run([str(a.extractor),str(a.classic_core),n,str(f)],capture_output=True)
  if q.returncode:f.unlink(missing_ok=True)
 movies=out/'movies';movies.mkdir(exist_ok=True)
 for f in (g/'interstitials').glob('*.webm'):
  frame=movies/f.relative_to(g).with_suffix('.png');frame.parent.mkdir(parents=True,exist_ok=True)
  if not frame.exists():
   subprocess.run(['ffmpeg','-v','error','-threads','1','-ss','1','-i',str(f),'-frames:v','1','-threads','1','-y',str(frame)],check=True)
   if not frame.exists():subprocess.run(['ffmpeg','-v','error','-i',str(f),'-frames:v','1','-y',str(frame)],check=True)
 adapter=(ROOT/'tests/run_frontend_visual135.py').read_text();start=adapter.index(" adapter=(ROOT/'tests/run_ui113.py').read_text()");end=adapter.index(' files=[]',start)
 spec=importlib.util.spec_from_file_location('extract148',ROOT/'tests/run_lobby_ui94.py');extract=importlib.util.module_from_spec(spec);spec.loader.exec_module(extract)
 surface=(SRC/'NativeSurface.java').read_text();template=ROOT/'tests/TheaterLocale149Harness.java.in'
 harness=out/'TheaterLocale149Harness.java.in';harness.write_text(template.read_text().replace('/* FALLBACK_STORY_METHODS */','\n'.join(extract.method(surface,n)for n in ['drawStory','refreshStoryArtwork141'])))
 env={'ROOT':ROOT,'SRC':SRC,'ast':ast,'textwrap':textwrap,'importlib':importlib,'re':re,'a':types.SimpleNamespace(harness=harness,respect_paint_antialias=False)}
 exec(compile('if True:\n'+adapter[start:end],'<retained production Canvas adapter>','exec'),env);sources=env['sources']
 for n in list(sources):
  if not n.startswith('android/') and n not in ['org/openbw/androidtest/NativeBridge.java','org/openbw/androidtest/NativeData.java','org/openbw/androidtest/Hd2Movie.java','org/openbw/androidtest/RemasteredUiHarness.java']:sources.pop(n)
 movie=sources['org/openbw/androidtest/Hd2Movie.java']
 movie=movie.replace('static Path root,frames,timed;','static Path root,frames,timed;static int opened,closed;boolean isClosed;')
 movie=movie.replace('path=f.toString();try{','opened++;path=f.toString();try{')
 movie=movie.replace('void close(){}','void close(){if(isClosed)throw new AssertionError("Double movie close");isClosed=true;closed++;}')
 movie=movie.replace('static Bitmap read(', 'static void closeClassicResources140(){}Hd2Movie(java.io.File f,int w,int h,boolean original){this(f,w,h);}Hd2Movie(java.io.File f,int w,int h,boolean original,boolean cinema){this(f,w,h);}static Bitmap read(')
 sources['org/openbw/androidtest/Hd2Movie.java']=movie
 sources['org/openbw/androidtest/CinematicAudio144.java']='package org.openbw.androidtest;class CinematicAudio144 {CinematicAudio144(java.io.File f){}void sync(boolean p,float g,boolean r){}double positionMs(){return 0;}boolean completed(){return false;}void close(){}}'
 sources['org/openbw/androidtest/RemasteredLocales149.java']='package org.openbw.androidtest;class RemasteredLocales149 {static boolean localizedAsset(String s){throw new AssertionError("Unexercised importer boundary");}}'
 sources['org/openbw/androidtest/NativeBridge.java']=sources['org/openbw/androidtest/NativeBridge.java'].replace('static int[]movieOpenAsset(', 'static int[]movieOpenAsset(')
 if 'movieOpenAsset' not in sources['org/openbw/androidtest/NativeBridge.java']:
  sources['org/openbw/androidtest/NativeBridge.java']=sources['org/openbw/androidtest/NativeBridge.java'].replace('class NativeBridge{','class NativeBridge{static int[]movieOpenAsset(int s,String p,boolean a){throw new UnsupportedOperationException();}')
 files=[]
 for n,s in sources.items():
  f=out/'src'/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(s);files.append(f)
 names='GameLocales149 InstalledLanguageKeys149 StockText143 ClassicLayouts140 ProjectFiles CampaignData CampaignCatalog NativeArt RemasteredArt RemasteredFont RemasteredStory CarbotTheater148 StoryLayout FrontendViewport131 PortText GameLanguage ClassicFontCipher NativeScenarioText NativeMapInfo MapExpansion116 PortraitLayout134 ClassicMovies140 CinematicCatalog CarbotPack141 Hd2SpritePack RemasteredPack ZipImportBounds ArchiveImports NativeArchive'.split()
 production=[SRC/(n+'.java')for n in names]
 tracked=production+[Path(__file__),template,SRC/'NativeSurface.java']+[ROOT/'tests'/n for n in ['run_frontend_visual135.py','run_ui113.py','run_results46.py','run_menu_recovery.py','run_lobby_ui94.py']]
 before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-encoding','UTF-8','-cp',str(a.json_jar),'-d',str(out/'classes'),*map(str,files+production)],check=True)
 q=subprocess.run([str(a.java_home/'bin/java'),'-Xmx768m','-Djava.awt.headless=true','-cp',str(out/'classes')+':'+str(a.json_jar),'org.openbw.androidtest.RemasteredUiHarness',str(out/'classic'),str(g),str(view),str(out),str(ROOT/'app/src/main/assets/native/ui-languages.tsv')],text=True,capture_output=True);(out/'run.log').write_text(q.stdout+q.stderr);print(q.stdout+q.stderr);q.check_returncode()
 result=json.loads(next(s[7:]for s in q.stdout.splitlines()if s.startswith('RESULT ')));assert result['passed']
 assert before=={n:sha(ROOT/n)for n in before},'Executed sources changed'
 assert inputs=={n:sha(g/n)for n in inputs},'Owned assets changed'
 report={'passed':True,'testedBuild':149,'result':result,'sourceSha256':before,'assetSha256':inputs,'classicCoreSha256':sha(a.classic_core),'projectionMappings':{n:f.relative_to(g).as_posix()for n,f in mapping.items()if 'carbot_theatre' in n},'physicalAndroidTested':False,'renders':{f.name:sha(f)for f in out.glob('theater148-*.png')},'scope':'Production RemasteredStory, theater geometry/DDS decoding, real original fonts, HD story scripts and movie stills execute on retained AWT Canvas. Carbot marker/admission and source projection checks execute production code. Static fallback uses extracted unchanged production routing methods. Whole artwork, caption clear area, scroll timing, transitions, missing optional frame and mode refresh/cleanup verified. Selected/missing/malformed locale scripts fall back without losing theater composition. Native video scheduling and physical Android are not claimed.'}
 a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
