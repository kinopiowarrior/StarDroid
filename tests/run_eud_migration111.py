#!/usr/bin/env python3
"""Check genuine delivered110 schema19 snapshots under the actual111/schema20 engine."""
from pathlib import Path
import argparse,datetime,fcntl,hashlib,json,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def snapshot():
 files=[p for name in ('native','native-engine','vendor') for p in (ROOT/name).rglob('*') if p.is_file() and p.suffix in ('.h','.hpp','.c','.cpp','.cc','.inc','.ipp','.inl')]
 files += [Path(__file__),ROOT/'tests/native_eud_migration111.cpp',ROOT/'tests/native_ums_integration89.cpp']
 return {p.relative_to(ROOT).as_posix():sha(p) for p in sorted(set(files))}
def main():
 p=argparse.ArgumentParser();p.add_argument('--data',type=Path,required=True);p.add_argument('--saves',type=Path,required=True);p.add_argument('--provenance',type=Path,default=ROOT/'validation/eud-migration-export111.json');p.add_argument('--compile-lock',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'build-native/migration111');p.add_argument('--report',type=Path,default=ROOT/'validation/eud-migration111.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 for n in ('data','saves','provenance','compile_lock','output','report'):setattr(a,n,getattr(a,n).resolve())
 before=snapshot();provenance=json.loads(a.provenance.read_text());assert provenance['passed'] and provenance['testedBuild']==110 and provenance['targetBuild']==111 and provenance['baselineSourceMatchesDeliveredArchive']
 inputs={str(a.provenance):sha(a.provenance)}
 for name,digest in provenance['inputSha256'].items():assert sha(name)==digest;inputs[name]=digest
 for path in a.saves.iterdir():
  if not path.is_file():continue
  digest=provenance['generatedInputSha256'].get(str(path));assert digest and sha(path)==digest;inputs[str(path)]=digest
 for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq'):inputs[str(a.data/n)]=sha(a.data/n)
 a.output.mkdir(parents=True,exist_ok=True);exe=a.output/'native-eud-migration111';receipt=a.output/'sources.json';steps=[]
 def run(name,cmd,timeout=1200):
  cmd=list(map(str,cmd));started=time.monotonic();r=subprocess.run(cmd,cwd=ROOT,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,encoding='utf-8',errors='replace',timeout=timeout);log=a.output/(name+'.log');log.write_text(r.stdout)
  row=dict(name=name,command=cmd,exitCode=r.returncode,passed=r.returncode==0,seconds=round(time.monotonic()-started,3),logSha256=sha(log))
  for line in r.stdout.splitlines():
   if line.startswith('RESULT '):row['summary']=json.loads(line[7:])
  steps.append(row);print(name,'PASS' if row['passed'] else 'FAIL',flush=True)
  if r.returncode:print(r.stdout[-8000:],flush=True)
  return row['passed']
 okay=True
 if not a.skip_build:
  with a.compile_lock.open('a') as lock:
   print('Waiting for shared native compile lock',flush=True);fcntl.flock(lock,fcntl.LOCK_EX)
   okay=run('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',a.output/'smacker.o'])
   if okay:okay=run('compile',['g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s) for s in ('','ui','web')],ROOT/'tests/native_eud_migration111.cpp',ROOT/'native/generated/wasm_backend.cpp',a.output/'smacker.o','-o',exe])
 binary=sha(exe) if exe.exists() else None
 if okay and a.skip_build:
  old=json.loads(receipt.read_text());assert old['sourceSha256']==before and old['binarySha256']==binary
 elif okay and before==snapshot():receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=binary),indent=2)+'\n')
 if okay:okay=run('migration',[exe,a.data,a.saves],300)
 stable=before==snapshot() and (not binary or binary==sha(exe));unchanged=all(sha(n)==h for n,h in inputs.items())
 report=dict(testedBuild=111,passed=okay and stable and unchanged,targetSchema=20,genuineSourceBuild=110,sourceSha256=before,inputSha256=inputs,binarySha256=binary,binary=str(exe),sourcesUnchangedDuringRun=stable,inputsUnchangedDuringRun=unchanged,steps=steps,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),scope='Three genuine delivered110/schema19 saves: ordinary UMS, Classic and Modern EUD. Defaults newly introduced Center View, generic AI targets and AI thread termination fields after dirty candidate state. Preserves options/recovery metadata, repulse layout, free-unit shield rate, independent image/DAT capture and existing synchronized input state. Each import, repeated original import and schema20 re-encoding advances 120 frames with exact within111 world/hash equality.',limits=['Does not compare changed110/111 simulation hashes.','Schemas1-18 retain their historical109 migration evidence; no new full legacy matrix is claimed.','Host native validation; no physical Android or full community-map playthrough claim.'])
 a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
