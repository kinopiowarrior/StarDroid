#!/usr/bin/env python3
"""Build and verify the real wireframe GRP adapter against caller-owned assets."""
import argparse, hashlib, json, pathlib, re, subprocess, time
ROOT=pathlib.Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def sources():
 paths=[p for directory in ('native-engine','native','vendor') for p in ROOT.joinpath(directory).rglob('*') if p.is_file() and p.suffix in ('.h','.hpp','.c','.cc','.cpp','.inc')]
 paths += [ROOT/'tests/native_eud_graphics103.cpp',ROOT/'tests/native_ums_integration89.cpp',pathlib.Path(__file__).resolve()]
 return {str(p.relative_to(ROOT)):sha(p) for p in sorted(set(paths))}
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--data',type=pathlib.Path,required=True);ap.add_argument('--map',type=pathlib.Path,required=True);ap.add_argument('--out',type=pathlib.Path,required=True);ap.add_argument('--exe',type=pathlib.Path);ap.add_argument('--skip-build',action='store_true');ap.add_argument('--migration-dir',type=pathlib.Path);a=ap.parse_args()
 out=a.out.resolve();out.mkdir(parents=True,exist_ok=True);exe=a.exe.resolve() if a.exe else out/'native-eud-graphics103';before=sources();steps=[]
 inputs={str(p.resolve()):sha(p) for p in [a.map,*[a.data/x for x in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]]}
 if a.migration_dir:
  manifest=a.migration_dir/'manifest.tsv';inputs[str(manifest.resolve())]=sha(manifest)
  for row in manifest.read_text().splitlines():
   if not row or row.startswith('#'):continue
   label,map_name,save_name,frame,profile=row.split('\t')
   for path in (pathlib.Path(map_name),a.migration_dir/save_name):inputs[str(path.resolve())]=sha(path)
 def run(name,cmd,timeout=900):
  start=time.monotonic();r=subprocess.run(list(map(str,cmd)),capture_output=True,text=True,timeout=timeout);(out/(name+'.log')).write_text(r.stdout+r.stderr)
  steps.append(dict(name=name,command=list(map(str,cmd)),exitCode=r.returncode,seconds=time.monotonic()-start));return r
 receipt=exe.with_suffix('.sources.json')
 okay=True
 if a.skip_build:
  if not exe.is_file() or not receipt.is_file():raise RuntimeError('Skip-build requires executable and source receipt')
  prior=json.loads(receipt.read_text())
  if prior.get('sourceSha256')!=before or prior.get('binarySha256')!=sha(exe):raise RuntimeError('Graphics binary does not match current sources; rebuild it')
 if not a.skip_build:
  okay=run('build-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o']).returncode==0
  if okay:okay=run('build',['g++','-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s) for s in ('','ui','web')],ROOT/'tests/native_eud_graphics103.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe]).returncode==0
 binary=sha(exe) if exe.exists() else None
 if okay and not a.skip_build:
  okay=before==sources()
  if okay:receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=binary),indent=2)+'\n')
  else:print('Sources changed during compilation; refusing to run unbound graphics binary',flush=True)
 result=run('graphics',[exe,a.data.resolve(),a.map.resolve(),*([a.migration_dir.resolve()] if a.migration_dir else [])],240) if okay else None
 stable=before==sources() and (not binary or binary==sha(exe));unchanged=all(sha(pathlib.Path(p))==v for p,v in inputs.items());match=re.search(r'PASS (\d+) wireframe EUD103 checks',result.stdout) if result else None
 report=dict(build=103,migrationRequested=bool(a.migration_dir),limits=['Bounded synthetic graphics and imported-asset regressions, not a community-map playthrough.', 'Windows/Remastered 64-bit wireframe layout and arbitrary world-sprite pixel pointers are outside this adapter.', 'No physical Android test is implied.'],passed=bool(result and result.returncode==0 and match and stable and unchanged),checks=int(match[1]) if match else 0,steps=steps,sourceSha256=before,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,inputSha256=inputs,binarySha256=binary,buildSkipped=a.skip_build)
 (out/'report.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({k:report[k] for k in ('passed','checks','sourcesUnchangedDuringRun')}));return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
