#!/usr/bin/env python3
"""Compile real engine draw methods; compare lazy indices with exact164 methods."""
from pathlib import Path
import argparse,hashlib,importlib.util,json,subprocess,time,zipfile,fcntl
ROOT=Path(__file__).resolve().parents[1]
BASE_SHA='0fd0acd55c4cff65d2df7c830954b2a983f16f4ba3a9c2e4ab6fd2884aab6659'
UI_SHA='a5de3048151629f042fd067f95b36167614d88adbe0e7386df7ebe9c12f9bd3c'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def method(source,name):
 start=source.index('\tvoid '+name+'(');body=source.index('{',start);depth=1;at=body+1
 while depth:
  if source[at]=='{':depth+=1
  elif source[at]=='}':depth-=1
  at+=1
 return source[start:at]
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--baseline',type=Path,required=True);ap.add_argument('--baseline-ui',type=Path,required=True);ap.add_argument('--work',type=Path,default=ROOT/'build-native/engine-render165');ap.add_argument('--report',type=Path,default=ROOT/'validation/engine-render165.json');a=ap.parse_args();a.work=a.work.resolve();a.work.mkdir(parents=True,exist_ok=True)
 assert sha(a.baseline)==BASE_SHA and sha(a.baseline_ui)==UI_SHA,'Unpinned baseline source'
 with zipfile.ZipFile(a.baseline) as z:
  reproduction=json.loads(z.read('StarDroid-1.8.22/validation/source-reproduction164.json'))
  assert UI_SHA in json.dumps(reproduction),'Baseline prepared UI absent from source reproduction'
 baseline=a.baseline_ui.read_text()
 for name,out in [('draw_fog','baseline_fog164.h'),('draw_tiles','baseline_tiles164.h')]:
  (a.work/out).write_text(method(baseline,name).replace('void '+name+'(','void '+name+'_baseline164(',1)+'\n')
 spec=importlib.util.spec_from_file_location('fixture165',ROOT/'tests/run_zoom_diagnosis157.py');fixture=importlib.util.module_from_spec(spec);spec.loader.exec_module(fixture)
 pack=a.work/'synthetic';fixture.fixtures(pack)
 (pack/'hd2/tileset/platform.dds.vr4').write_bytes(fixture.grp([(64,fixture.dds(64,0,0)),(64,fixture.dds(64,255,0x3186)),(64,fixture.dds(64,128,0x764f))]))
 files=[Path(__file__).resolve(),ROOT/'tests/native_engine_render165.cpp',ROOT/'native/generated/wasm_backend.cpp',ROOT/'patches/native-render165.patch',ROOT/'scripts/prepare_native.py',*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native/remastered').glob('*.h'))]
 binding=lambda:{str(p.relative_to(ROOT)):sha(p)for p in files};before=binding();exe=a.work/'engine-render165'
 cmd=['g++','-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-DSTARDROID_HD2_RUNTIME','-I'+str(a.work),*['-I'+str(ROOT/'native-engine'/p)for p in ('','ui','web')],str(ROOT/'tests/native_engine_render165.cpp'),str(ROOT/'native/generated/wasm_backend.cpp'),'-o',str(exe)]
 steps=[]
 with open('/tmp/stardroid-compile165.lock','w') as lock:
  fcntl.flock(lock,fcntl.LOCK_EX)
  for name,command in [('compile',cmd),('run',[str(exe),str(pack)])]:
   start=time.monotonic();r=subprocess.run(command,cwd=ROOT,capture_output=True,text=True);log=a.work/(name+'.log');log.write_text(r.stdout+r.stderr);print(r.stdout+r.stderr,end='',flush=True);steps.append({'name':name,'command':command,'exitCode':r.returncode,'seconds':time.monotonic()-start,'logSha256':sha(log)})
   if r.returncode:raise RuntimeError(name+' failed: '+str(log))
 result=[json.loads(line[7:])for line in (a.work/'run.log').read_text().splitlines()if line.startswith('RESULT ')][0]
 stable=before==binding();assert stable,'Sources changed during engine validation'
 report={'build':165,'passed':result['passed'],'baselineSourceSha256':BASE_SHA,'baselinePreparedUiSha256':UI_SHA,'sourceSha256':before,'sourcesUnchangedDuringRun':stable,'binarySha256':sha(exe),'steps':steps,'result':result,'limits':['Actual prepared draw_tiles/draw_fog methods on synthetic map/visibility/tileset state with a recording SceneSink adapter; exact164 methods compiled directly as reference.','This report does not assert GLES pixels or Android performance. Separate render165 validation covers actual GLES.','Classic nonowned palette indices are tested with alias colors and a nontrivial dark lookup, including shroud, partial foreground writes, EUD and shader-refusal fallback.']}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
