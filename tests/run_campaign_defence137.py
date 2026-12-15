#!/usr/bin/env python3
"""Exercise actual PB1A/PB1B campaign combat with caller-owned MPQs."""
import argparse,hashlib,json,os,shlex,subprocess,time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True)
 p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,required=True)
 p.add_argument('--baseline-log',type=Path);p.add_argument('--baseline-binary',type=Path)
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);steps=[]
 import create_ums_fixtures89 as fixture
 replay_map=out/'replay137.scx';replay_map.write_bytes(fixture.mpq(fixture.scenario('settings')))
 scoped=['tests/native_campaign_defence137.cpp','tests/run_campaign_defence137.py',
         'patches/native-campaign-defence137.patch','native-engine/web/campaign_ai.h','native-engine/web/campaign.h',
         'tests/create_ums_fixtures89.py','native/replay.h','native/save_state.h']
 before={n:sha(ROOT/n)for n in scoped};inputs={n:sha(a.data/n)for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq','BroodWar.mpq')}
 def run(name,cmd,timeout=900):
  start=time.monotonic();r=subprocess.run(list(map(str,cmd)),cwd=ROOT,capture_output=True,text=True,timeout=timeout)
  log=out/(name+'.log');log.write_text(r.stdout+r.stderr);steps.append({'name':name,'seconds':round(time.monotonic()-start,3),'exitCode':r.returncode,'logSha256':sha(log)})
  if r.returncode:raise RuntimeError(name+' failed:\n'+(r.stdout+r.stderr)[-5000:])
  return r.stdout
 flags=['-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
        *['-I'+str(ROOT/'native-engine'/n)for n in ('','ui','web')]]
 cxx=os.environ.get('CXX','g++');units=[ROOT/'tests/native_campaign_defence137.cpp',ROOT/'native/generated/wasm_backend.cpp']
 # Compile immutable preprocessor snapshots. Parallel presentation work cannot
 # change this test's C++ halfway through compilation.
 deps=set()
 raw=run('dependencies',[cxx,*flags,'-MM',*units])
 for line in raw.replace('\\\n',' ').splitlines():
  for name in shlex.split(line.partition(':')[2]):
   q=(ROOT/name).resolve()
   if q.is_relative_to(ROOT):deps.add(q)
 compiled={str(q.relative_to(ROOT)):sha(q)for q in sorted(deps)}
 translated=[]
 for i,u in enumerate(units):
  dest=out/f'unit{i}.ii';run('preprocess'+str(i),[cxx,*flags,'-E',u,'-o',dest]);translated.append(dest)
 if any(sha(ROOT/n)!=v for n,v in compiled.items()):raise RuntimeError('Native inputs changed while preprocessing; rerun')
 run('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
 exe=out/'campaign-defence137';run('compile',[cxx,'-std=c++17','-O0','-g0','-pthread',*translated,out/'smacker.o','-o',exe])
 result=run('campaign',[exe,a.data.resolve(),replay_map]);print(result,end='')
 rows=[json.loads(x[7:])for x in result.splitlines()if x.startswith('RESULT ')]
 if not rows or not rows[-1]['passed']:raise RuntimeError('Missing successful regression result')
 if before!={n:sha(ROOT/n)for n in scoped}:raise RuntimeError('AI/test sources changed during validation')
 if any(sha(a.data/n)!=v for n,v in inputs.items()):raise RuntimeError('Game archives changed during validation')
 evidence=None
 if a.baseline_log:
  b=a.baseline_log.read_text();r=[json.loads(x[7:])for x in b.splitlines()if x.startswith('RESULT ')]
  if not r or not r[-1]['passed'] or not r[-1]['baseline']:raise RuntimeError('Baseline evidence is not a successful reproduction')
  evidence={'logSha256':sha(a.baseline_log),'output':b.splitlines(),'binarySha256':sha(a.baseline_binary)if a.baseline_binary else None}
 report={'build':137,'passed':True,'sourceSha256':before,'compiledSourceSha256':compiled,'inputSha256':inputs,
         'preprocessedSha256':{p.name:sha(p)for p in translated},'binarySha256':sha(exe),'steps':steps,'result':rows[-1],'baselineEvidence':evidence,
         'scope':'Actual Escape from Aiur startup and controlled native damage callbacks on both Zerg armies. Local combat retaliation, campaign/session/race classification, saved legacy alerts, authored defense composition and waves, deterministic save continuation, non-campaign defense and replay compatibility. Unrelated presentation code is recorded at preprocessing time; task source binding covers AI and test inputs.',
         'limitations':['Controlled combat reproduction, not a complete campaign playthrough.','Existing already-issued unit orders in old saves are preserved; only pending supplemental recruitment is stopped.','No physical Android gameplay test.']}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
