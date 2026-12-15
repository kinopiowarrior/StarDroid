#!/usr/bin/env python3
"""Fresh real-engine bytecode43/44 control regression and original-script CFG audit."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,subprocess
from audit_ai95 import audit
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def sources():
 paths=[*list((ROOT/'native').rglob('*.h')),*list((ROOT/'native').rglob('*.cpp')),*list((ROOT/'native-engine').rglob('*.h')),*list((ROOT/'native-engine/web').glob('*.cpp'))]
 paths += [ROOT/'tests'/x for x in ('run_ums_ai95.py','audit_ai95.py','native_ums_ai95.cpp','native_ums_integration89.cpp')]
 return {str(p.relative_to(ROOT)):sha(p)for p in sorted(paths)}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--skip-build',action='store_true');p.add_argument('--report',type=Path,default=ROOT/'validation/ums-ai95.json');a=p.parse_args()
 out=ROOT/'build-native/ums-ai95';out.mkdir(parents=True,exist_ok=True);before=sources();data=a.data.resolve();fixture=ROOT/'app/src/main/assets/native/weave.scx';inputs={str(f):sha(f)for f in [fixture,*[data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]]};commands=[];runs=[];complete=False;coverage={}
 def run(name,cmd,env=None):
  cmd=list(map(str,cmd));commands.append(cmd);r=subprocess.run(cmd,cwd=ROOT,env=env,capture_output=True,text=True,timeout=900);log=out/(name+'.log');log.write_text(r.stdout+r.stderr);runs.append(dict(name=name,exitCode=r.returncode,log=str(log),output=r.stdout+r.stderr));print(r.stdout+r.stderr,end='',flush=True)
  if r.returncode:raise RuntimeError(name+' failed')
 try:
  if not a.skip_build:
   run('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
   run('build',[os.environ.get('CXX','g++'),'-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s)for s in ('','ui','web')],ROOT/'tests/native_ums_ai95.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'native-ums-ai95'])
  run('native',[out/'native-ums-ai95',data,fixture],dict(os.environ,AI95_DUMP_SCRIPTS=str(out)))
  coverage=audit(out,ROOT/'native-engine');print(json.dumps(coverage,indent=2),flush=True);complete=coverage['passed']
 finally:
  stable=before==sources();input_stable=all(sha(Path(f))==h for f,h in inputs.items());report=dict(build=95,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=complete and stable and input_stable,buildSkipped=a.skip_build,sourcesUnchangedDuringRun=stable,originalInputsUnchanged=input_stable,sourceSha256=before,inputSha256=inputs,binarySha256=sha(out/'native-ums-ai95')if(out/'native-ums-ai95').exists()else None,commands=commands,runs=runs,originalScriptCoverage=coverage,scope='Real43/44 bytecode, player-isolated transport controller, multi-town reservation release, production demand and idle recruitment, explicit player Move/train preservation, paid Shuttle and Observer production gates; original PSUP startup; real85/86 bytecode and original EnTr/ExTr full-location dispatch, nearest own non-Bunker ships, workers, seat reservations, real loading/unloading and exact save continuation; conservative reachable-opcode coverage for19 caller-archive scripts (17 decoded G4 targets plus paired ExTr and ZSUP).',limitations=['Native demand-driven transport policy is an OpenBW projection; exact retail quotas, timings and all transport-manager details are not asserted.','CFG coverage proves decoding and dispatch availability, not complete campaign behavior or map completion.','Host runtime test; no physical Android device test.'])
  a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
 return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
