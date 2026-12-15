#!/usr/bin/env python3
"""Reproduce Universe's bounded classic startup boundary without modifying production."""
from pathlib import Path
import argparse,datetime,hashlib,json,re,shutil,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
MAP_SHA='3b5e485887cc09cac145046eba4159c3999e2c05f57d642b543d0baa5e2f6644'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources(root):
 suffix={'.h','.hpp','.c','.cc','.cpp','.inc','.ipp','.inl'}
 paths=[p for folder in ('native','native-engine','vendor')for p in(root/folder).rglob('*')if p.is_file()and p.suffix in suffix]
 paths.extend(root/'tests'/n for n in ('run_universe106.py','instrument_universe106.py','native_universe106.cpp','inspect_universe106.py','inspect_eud_data99.py','native_ums_integration89.cpp'))
 return{str(p.relative_to(root)):sha(p)for p in sorted(paths)}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--map',type=Path,required=True);p.add_argument('--reference',type=Path,required=True);p.add_argument('--wireframe-reference',type=Path,required=True);p.add_argument('--compile-lock',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'build-native/universe106-final');p.add_argument('--report',type=Path,default=ROOT/'validation/universe-diagnostic106.json');a=p.parse_args()
 need=lambda ok,why: None if ok else (_ for _ in ()).throw(ValueError(why))
 need(sha(a.map)==MAP_SHA,'Original Universe archive differs');need('UNIVERSE106TRACE'not in(ROOT/'native-engine/web/eud_runtime95.h').read_text(),'Production input already instrumented')
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);snapshot=out/'snapshot';before=sources(ROOT);inputs={str(x.resolve()):sha(x)for x in [a.map,a.reference,a.wireframe_reference,*[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]]}
 if snapshot.exists():shutil.rmtree(snapshot)
 snapshot.mkdir()
 for folder in ('native','native-engine','vendor'):shutil.copytree(ROOT/folder,snapshot/folder)
 (snapshot/'tests').mkdir()
 for rel in before:
  if rel.startswith('tests/'):shutil.copyfile(ROOT/rel,snapshot/rel)
 steps=[]
 def run(name,cmd,timeout=1200):
  cmd=list(map(str,cmd));start=time.monotonic();log=out/(name+'.log')
  with log.open('w')as f:
   try:code=subprocess.run(cmd,cwd=snapshot,stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
   except subprocess.TimeoutExpired:code=-1;f.write('\nTIMEOUT\n')
  row=dict(name=name,command=cmd,exitCode=code,passed=code==0,seconds=round(time.monotonic()-start,3),log=log.name,logSha256=sha(log));steps.append(row);print(name,'PASS'if code==0 else'FAIL',flush=True)
  if code:print(log.read_text()[-6000:],flush=True)
  return code==0
 okay=run('instrument',['python3',snapshot/'tests/instrument_universe106.py','--engine',snapshot/'native-engine/web/eud_runtime95.h'])
 diagnostic=sources(snapshot);exe=out/'native-universe106'
 if okay:okay=run('build-smacker',['flock',a.compile_lock,'gcc','-O0','-c',snapshot/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
 if okay:okay=run('build-native',['flock',a.compile_lock,'g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-DSTARDROID_UNIVERSE106_TRACE',*['-I'+str(snapshot/'native-engine'/s)for s in ('','ui','web')],snapshot/'tests/native_universe106.cpp',snapshot/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe])
 for timing,name in ((1,'classic'),(2,'modern')):
  if okay:okay=run(name,[exe,a.data.resolve(),a.map.resolve(),out/name,timing],600)
 if okay:okay=run('inspect',['python3',snapshot/'tests/inspect_universe106.py','--reference',a.reference.resolve(),'--trace-dir',out,'--wireframe-reference',a.wireframe_reference.resolve(),'--report',out/'reference.json'])
 baseline_stable=before==sources(ROOT);snapshot_stable=diagnostic==sources(snapshot);inputs_stable=all(sha(p)==v for p,v in inputs.items());evidence=json.loads((out/'reference.json').read_text())if okay else{}
 report=dict(investigationBuild=106,testedBuild=evidence.get('testedBuild'),passed=okay and baseline_stable and snapshot_stable and inputs_stable,diagnosticOnly=True,compatibilityPassed=False,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),productionModified=False,observationOnlyHooks=True,sourcesUnchangedDuringRun=baseline_stable,diagnosticSourcesUnchangedDuringRun=snapshot_stable,originalInputsUnchangedDuringRun=inputs_stable,sourceSha256=before,diagnosticSourceSha256=diagnostic,inputSha256=inputs,binarySha256=sha(exe)if exe.exists()else None,evidence=evidence,steps=steps,limits=['Success means the expected unsupported boundary is reproduced and its input/consumer evidence verified; it is not a compatibility pass.','Original map source was not supplied. A matching public detector strongly supports a newer wireframe-layout requirement, but map intent and actual64-bit execution remain unverified.','No fake detector value, ignored Wait, remapped current player, raw sprite pointer or map-specific behavior is implemented.','The retail executable is read statically, never executed or redistributed.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
