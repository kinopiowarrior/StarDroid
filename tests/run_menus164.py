#!/usr/bin/env python3
"""Production menu regression using controlled original-format fixtures, never retail art."""
from pathlib import Path
import argparse, ast, hashlib, json, os, struct, subprocess, textwrap, zipfile, shutil
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1]; SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p): return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def fixtures(root):
 def put(path,b):
  p=root/'0'/path;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b)
 palette=bytearray(768)
 for i,c in {0:(0,0,0),1:(12,16,20),2:(25,55,105),3:(148,29,27),4:(185,195,210),5:(60,220,20),138:(4,4,4)}.items():palette[i*3:i*3+3]=bytes(c)
 def pcx(w,h,kind):
  stride=(w+1)&~1;px=bytearray([138])*(stride*h)
  def rect(l,t,r,b,c):
   for y in range(max(0,t),min(h,b)):px[y*stride+max(0,l):y*stride+min(w,r)]=bytes([c])*max(0,min(w,r)-max(0,l))
  def frame(l,t,r,b):
   rect(l,t,r,t+2,3);rect(l,b-2,r,b,3);rect(l,t,l+2,b,3);rect(r-2,t,r,b,3)
  if kind=='background':
   for y in range(h):rect(0,y,w,y+1,1 if y%48<24 else 2)
  elif kind=='tfont':
   for y in range(h):rect(0,y,w,y+1,5 if y==4 else 4)
  elif kind=='teffect':px[1]=138
  elif kind=='plist':frame(44,86,364,318);frame(43,328,212,356)
  elif kind=='pok':frame(5,47,157,69)
  elif kind=='pcancel':frame(5,63,137,85)
  elif kind=='pmain':
   frame(14,5,626,416);frame(14,414,246,469);frame(254,427,464,469);frame(474,427,626,469)
  else:frame(0,0,w,h)
  b=bytearray(128);b[0]=10;b[3]=8;b[65]=1;struct.pack_into('<HH',b,8,w-1,h-1);struct.pack_into('<H',b,66,stride)
  return b+px+bytes([12])+palette
 for key in ['nl','mm','tv','td','zv','zd','pv','pd']:
  for name,wh in [('backgnd',(640,480)),('tfont',(8,16)),('teffect',(8,2))]:put('glue/pal'+key+'/'+name+'.pcx',pcx(*wh,{'backgnd':'background'}.get(name,name)))
 for path,w,h,kind in [('glue/load/plist.pcx',364,356,'plist'),('glue/load/pinfo.pcx',240,301,'frame'),('glue/palnl/pok.pcx',204,71,'pok'),('glue/palnl/pcancel.pcx',168,91,'pcancel')]:put(path,pcx(w,h,kind))
 for key in ['tv','td','zv','zd','pv','pd']:
  for name,w,h in [('pmain',640,480),('pinset',600,38),('scorebox',96,30),('untab',86,30)]:put('glue/score'+key+'/'+name+'.pcx',pcx(w,h,name))
 def binary(widgets):
  b=bytearray(86*(len(widgets)+1));struct.pack_into('<I',b,66,86)
  for i,(id,typ,x,y,w,h,flags,text) in enumerate(widgets):
   p=86*(i+1);struct.pack_into('<I',b,p,86*(i+2) if i+1<len(widgets) else 0)
   for off,val in [(4,x),(6,y),(12,w),(14,h),(32,id),(58,w-1),(60,h-1),(74,w-1),(76,h-1)]:struct.pack_into('<H',b,p+off,val)
   for off,val in [(20,len(b)),(24,flags),(34,typ)]:struct.pack_into('<I',b,p+off,val)
   b.extend(text.encode()+b'\0')
  return b
 put('rez/gluload.bin',binary([(1,5,0,0,364,356,8|0x40000,'glue/load/plist.pcx'),(2,5,472,356,168,91,8|0x40000,'glue/palnl/pcancel.pcx'),(3,5,436,336,204,71,8|0x40000,'glue/palnl/pok.pcx'),(4,14,441,383,152,22,8|16|0x80000,'OK'),(5,14,477,419,132,22,8|16|64,'Cancel'),(6,12,64,92,286,218,8,'')]))
 ws=[(1,5,0,0,640,480,8,'')]
 for id,x,y,w,h in [(2,28,16,200,34),(3,232,16,86,30),(4,328,16,86,30),(5,424,16,86,30),(6,520,16,86,30),(7,480,430,140,32),(8,492,52,122,30),(9,36,438,206,28),(10,190,52,96,22),(11,296,52,96,22),(12,402,52,96,22),(61,260,430,210,32)]:ws.append((id,14 if id in [3,4,5,6,7,61] else 9,x,y,w,h,8|16,str(id)))
 for row in range(8):
  base=13+row*6;y=84+row*38
  for d,x,w in [(0,26,588),(1,36,144),(2,190,96),(3,296,96),(4,402,96),(5,508,106)]:ws.append((base+d,9,x,y,w,36,8,''))
 put('rez/gluscore.bin',binary(ws))

def main():
 p=argparse.ArgumentParser();p.add_argument('--baseline-source',type=Path,required=True);a=p.parse_args();out=ROOT/'build-native/menus164';out.mkdir(parents=True,exist_ok=True);assets=out/'controlled-fixtures';fixtures(assets)
 # Reuse the retained Canvas adapter, not the historical163 assertions/report.
 adapter=(ROOT/'tests/run_replay_preview163.py').read_text();start=adapter.index(" adapter=(ROOT/'tests/run_remastered_ui.py').read_text()");end=adapter.index(" names=['ClassicLayouts140'",start)
 env={'ROOT':ROOT,'SRC':SRC,'ast':ast,'textwrap':textwrap};exec(compile(textwrap.dedent(adapter[start:end]),'<retained Canvas adapter>','exec'),env);sources=env['sources']
 names=['ClassicLayouts140','NativeArt','NativeGlue','RemasteredArt','RemasteredMenu','RemasteredFont','PortraitLayout134','FrontendViewport131','MenuLabels','MenuHotkeys','ClassicFontCipher','GameLanguage','PortText','NativeMapInfo','NativeScenarioText','MapExpansion116','ClassicMovies140','CinematicCatalog','NativeResults','MatchOutcome','ReplayMenuLayout160']
 tracked=[SRC/(n+'.java')for n in names]+[SRC/'NativeSurface.java',Path(__file__),ROOT/'tests/Menus164Harness.java.in']+[ROOT/'tests'/n for n in ['ReplayPreview163Harness.java.in','run_replay_preview163.py','run_lobby_ui94.py','run_remastered_ui.py','run_ui113.py','run_menu_recovery.py','run_results46.py']]
 before={str(f.relative_to(ROOT)):sha(f)for f in tracked};results={}
 with zipfile.ZipFile(a.baseline_source)as z:baseline={n.split('/app/src/main/java/',1)[1]:z.read(n).decode()for n in z.namelist()if '/app/src/main/java/'in n and n.endswith('.java')}
 for variant in ['baseline','fixed']:
  target=out/variant;src=target/'src';classes=target/'classes';shutil.rmtree(target,ignore_errors=True);classes.mkdir(parents=True);all_sources=dict(sources)
  for n in names:
   key='org/openbw/androidtest/'+n+'.java';all_sources[key]=baseline[key]if variant=='baseline'else(SRC/(n+'.java')).read_text()
  surface=baseline['org/openbw/androidtest/NativeSurface.java']if variant=='baseline'else(SRC/'NativeSurface.java').read_text()
  methods='\n'.join(method(surface,n)for n in ['replayListBounds','replayMaxOffset','drawReplayBrowser','drawReplayDetails','drawReplayScrollbar','replayMenuAction','openSelectedReplay','replayPanel','replayActionButton','replayButton','openReplayOptions162','closeReplayOptions162','drawReplayOptions162','drawMapPopupBackground114','redBorder','redButton'])
  all_sources['org/openbw/androidtest/ReplayPreview163Harness.java']=(ROOT/'tests/ReplayPreview163Harness.java.in').read_text().replace('/* BROWSER_METHODS */',methods).replace('/* KEY_METHOD */',method(surface,'replayBrowserKey160'))
  all_sources['org/openbw/androidtest/Menus164Harness.java']=(ROOT/'tests/Menus164Harness.java.in').read_text()
  for n,t in all_sources.items():f=src/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(t)
  jdk=ROOT/'.tools/jdk-17.0.21+9/bin';jar=ROOT/'build-native/test-deps/json.jar'
  run=subprocess.run([str(jdk/'javac'),'--release','8','-encoding','UTF-8','-cp',str(jar),'-d',str(classes),*map(str,src.rglob('*.java'))],capture_output=True,text=True);(target/'compile.log').write_text(run.stdout+run.stderr);assert run.returncode==0,run.stderr[-12000:]
  run=subprocess.run([str(jdk/'java'),'-Xmx768m','-Djava.awt.headless=true','-cp',str(classes)+os.pathsep+str(jar),'org.openbw.androidtest.Menus164Harness',str(assets),str(target),variant,str(ROOT/'app/src/main/assets/native/ui-languages.tsv')],capture_output=True,text=True);(target/'run.log').write_text(run.stdout+run.stderr);assert run.returncode==0,run.stderr[-12000:]
  results[variant]=json.loads(next(x[7:]for x in run.stdout.splitlines()if x.startswith('RESULT ')));print(variant,results[variant])
 assert before=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Sources changed during test'
 captures={str(f.relative_to(out)):sha(f)for f in out.rglob('*.png')}
 opened=[p.name for p in(out/'baseline').glob('opened-*.png')];classic=[p.name for p in(out/'baseline').glob('classic-results-*.png')]
 opened_exact=bool(opened)and all((out/'baseline'/n).read_bytes()==(out/'fixed'/n).read_bytes()for n in opened)
 classic_exact=bool(classic)and all((out/'baseline'/n).read_bytes()==(out/'fixed'/n).read_bytes()for n in classic)
 assert opened_exact and classic_exact
 assert results['baseline']['missingTransitionPanels']>0 and results['baseline']['footerGapViolations']>0
 assert results['fixed']['missingTransitionPanels']==0 and results['fixed']['footerGapViolations']==0
 report=dict(passed=True,build=164,sourceSha256=before,baselineSourceSha256=sha(a.baseline_source),results=results,replayFullyOpenPixelExact=opened_exact,classicResultsPixelExact=classic_exact,physicalAndroidTested=False,fixtureKind='Controlled authored PCX/BIN/DDS inputs; no retail assets or phone captures',fixtureSha256={str(f.relative_to(assets)):sha(f)for f in assets.rglob('*')if f.is_file()},captures=captures,limitations=['Host AWT Canvas adapter; no Android hardware execution.','Controlled format-correct assets verify production animation/layout mechanics, not exact retail art appearance.'])
 (ROOT/'validation/menus164.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
