#!/usr/bin/env python3
"""Source-bound, bounded real-command combat on original Poker Defense7.1.7."""
import argparse, datetime, hashlib, json, shutil, subprocess, time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
MAP_SHA='31a002795ad693351e3dcab301848b18a6aee8eafea023f4a7acb237dc8e8ba3'
def sha(path):
 h=hashlib.sha256()
 with Path(path).open('rb') as f:
  for block in iter(lambda:f.read(1024*1024),b''):h.update(block)
 return h.hexdigest()
def sources():
 files={p.resolve() for d in ('native-engine','native','vendor') for p in (ROOT/d).rglob('*') if p.is_file()}
 files.update((ROOT/p).resolve() for p in ('tests/native_poker_combat171.cpp','tests/run_poker_combat171.py','tests/native_ums_integration89.cpp','patches/native-eud171.patch','scripts/prepare_native.py'))
 return {str(p.relative_to(ROOT)):sha(p) for p in sorted(files)}
def main():
 parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--data',type=Path,required=True);parser.add_argument('--map',type=Path,required=True);parser.add_argument('--output',type=Path,default=ROOT/'build-native/poker171/combat-final');parser.add_argument('--skip-build',action='store_true');a=parser.parse_args()
 if sha(a.map)!=MAP_SHA:parser.error('Original Poker7.1.7 map SHA256 differs')
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);binary=out/'native-poker-combat171';receipt=out/'binary-sources.json';before=sources();inputs={str(p.resolve()):sha(p) for p in (a.map,*(a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')))}
 cc=(ROOT/'.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++').resolve();gcc=Path(shutil.which('gcc') or 'gcc').resolve();compilers={str(p):sha(p) for p in (cc,gcc)};steps=[];runs=[];errors=[]
 def run(name,cmd,runtime=False):
  log=out/(name+'.log');cwd=out/(name+'-runtime') if runtime else ROOT;cwd.mkdir(parents=True,exist_ok=True);start=time.monotonic()
  with log.open('w') as f:r=subprocess.run(list(map(str,cmd)),cwd=cwd,stdout=f,stderr=subprocess.STDOUT,timeout=900)
  row={'name':name,'command':list(map(str,cmd)),'exitCode':r.returncode,'seconds':round(time.monotonic()-start,2),'log':str(log),'logSha256':sha(log)};print(name,r.returncode,flush=True);return row
 try:
  if a.skip_build:
   old=json.loads(receipt.read_text())
   if old['sources']!=before or old['compilers']!=compilers or old['binarySha256']!=sha(binary):raise RuntimeError('Stale binary/source/compiler receipt')
  else:
   steps.append(run('compile-smacker',[gcc,'-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o']))
   if steps[-1]['exitCode']:raise RuntimeError('Smacker compile failed')
   steps.append(run('compile-native',[cc,'--driver-mode=g++','--target=x86_64-linux-gnu','-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*('-I'+str(ROOT/'native-engine'/d) for d in ('','ui','web')),ROOT/'tests/native_poker_combat171.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',binary]))
   if steps[-1]['exitCode']:raise RuntimeError('Native compile failed')
   if sources()!=before or any(sha(p)!=v for p,v in compilers.items()):raise RuntimeError('Sources or compilers changed during build')
   receipt.write_text(json.dumps({'sources':before,'compilers':compilers,'binarySha256':sha(binary)},indent=2)+'\n')
  row=run('7.1.7-combat',[binary,a.data.resolve(),a.map.resolve()],True);summaries=[json.loads(line[7:]) for line in Path(row['log']).read_text().splitlines() if line.startswith('RESULT ')];row['summary']=summaries[0] if len(summaries)==1 else {};runs.append(row)
  if row['exitCode'] or row['summary'].get('validationPassed') is not True:errors.append('Bounded combat milestones failed')
 except (OSError,ValueError,KeyError,RuntimeError,subprocess.TimeoutExpired) as e:errors.append(str(e))
 stable=sources()==before and all(sha(p)==v for p,v in inputs.items()) and all(sha(p)==v for p,v in compilers.items())
 if not stable:errors.append('Sources, compilers or original inputs changed during validation')
 passed=not errors and len(runs)==1
 report={'build':171,'validationPassed':passed,'fullPlaythrough':False,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'sourceSha256':before,'inputSha256':inputs,'compilerSha256':compilers,'sourcesAndInputsUnchanged':stable,'originalMap':{'sha256':MAP_SHA,'bytes':a.map.stat().st_size,'modified':False},'steps':steps,'runs':runs,'errors':errors,'binarySha256':sha(binary) if binary.exists() else None,'binarySourceReceiptSha256':sha(receipt) if receipt.exists() else None,'physicalDeviceTested':False,'saveReplayChecked':False,'limits':['Only the first2400 frames/normal map outcome are tested. This is not a completed playthrough.','Only ordinary authored command-card redraw, acceptance and real reward-unit Attack commands are issued.','No changed map data, resource edits, forged trigger writes, invulnerability, ignored errors or Windows execution.','Save/replay parity is covered separately by poker171.json through frame900 around the first hand.']}
 dest=ROOT/'validation/poker-combat171.json';dest.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'validationPassed':passed,'report':str(dest),'errors':errors}));return 0 if passed else 1
if __name__=='__main__':raise SystemExit(main())
