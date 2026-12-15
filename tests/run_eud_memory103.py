#!/usr/bin/env python3
"""Compile/run the production EUD native-field adapter, without game-asset stubs.

The fixture uses native state and real engine combat-query functions with known
synthetic table values. Original MPQs are not needed; map/runtime, save, replay
and multiplayer coverage belong to the other build95 integration suites.
"""
import argparse,datetime,hashlib,json,os,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-memory103')
p.add_argument('--report',type=Path,default=ROOT/'validation/eud-memory103.json')
p.add_argument('--sanitizers',action='store_true')
a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
def sha(x):return hashlib.sha256(x.read_bytes()).hexdigest()
def sources():
 return {str(x.relative_to(ROOT)):sha(x) for x in sorted((ROOT/'native-engine').rglob('*.h'))}|{str(x.relative_to(ROOT)):sha(x)for x in (Path(__file__),ROOT/'tests/native_eud_memory101.cpp',ROOT/'tests/native_eud_memory95.cpp',ROOT/'tests/run_eud_memory95.py')}
before=sources();exe=out/'test';commands=[];results=[];passed=False
flags=['-fsanitize=address,undefined','-fno-sanitize=null','-fno-omit-frame-pointer']if a.sanitizers else[]
env=dict(os.environ)
if a.sanitizers:env.update(ASAN_OPTIONS='detect_leaks=0',UBSAN_OPTIONS='halt_on_error=1:print_stacktrace=1')
try:
 for name,command in [('compile',[os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1',*flags,'-I'+str(ROOT/'native-engine'),str(ROOT/'tests/native_eud_memory101.cpp'),'-o',str(exe)]),('run',[str(exe)])]:
  commands.append(command);r=subprocess.run(command,cwd=ROOT,capture_output=True,text=True,timeout=240,env=env);log=r.stdout+r.stderr;(out/(name+'.log')).write_text(log)
  results.append(dict(name=name,exitCode=r.returncode,passed=r.returncode==0,output=log[-8000:]))
  print(log,end='',flush=True)
  if r.returncode:raise RuntimeError(name+' failed')
 passed=True
finally:
 unchanged=before==sources()
 report=dict(build=103,testedBuild=103,retainedSuiteBuild=95,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=passed and unchanged,checksPassed=passed,sourcesUnchangedDuringRun=unchanged,sources=before,commands=commands,results=results,binarySha256=sha(exe)if exe.exists()else None,sanitizers=a.sanitizers,sanitizerExclusions=['Null-member offset checks: pre-existing intrusive_list sentinel computes member offsets from a null base.','LeakSanitizer: runtime cannot inspect sibling /proc tasks in this host environment.']if a.sanitizers else[],scope='Native-field virtual memory addressing, packed little-endian scalars, unsigned preservation, masked atomic writes, real damage/HP/movement queries, all seven209-entry Flingy arrays, original G4 arithmetic edits, per-map DAT isolation, all-player tables, 255 complete locations, strict unknowns and dry-run purity.',limits=['Synthetic state values with production state_functions, not a full EUD map playthrough.','Save/replay/multiplayer/Android integration is validated separately.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if not report['passed']:raise SystemExit('Checks failed or sources changed during compilation/run; rerun after source freeze.')
