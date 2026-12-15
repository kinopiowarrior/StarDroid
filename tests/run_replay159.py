#!/usr/bin/env python3
"""Source-bound replay159 checks. Replay fixtures and original assets stay external."""
import argparse, hashlib, json, os, shlex, subprocess, time
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
p=argparse.ArgumentParser();p.add_argument('core',type=Path);p.add_argument('fixtures',type=Path);p.add_argument('--skip-build',action='store_true');a=p.parse_args()
out=root/'build-native/replay159';out.mkdir(parents=True,exist_ok=True);steps=[]
def run(name,cmd):
 started=time.monotonic();log=out/(name+'.log')
 with log.open('w') as stream:r=subprocess.run(list(map(str,cmd)),cwd=root,stdout=stream,stderr=subprocess.STDOUT)
 text=log.read_text();steps.append({'name':name,'command':list(map(str,cmd)),'seconds':round(time.monotonic()-started,3),'exitCode':r.returncode,'logSha256':sha(log)})
 print(name,'PASS' if not r.returncode else 'FAIL',flush=True)
 if r.returncode:raise RuntimeError(text[-8000:])
 return text
flags=['-std=c++17','-O1','-g0','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
include=['-I'+str(root/x) for x in ['native-engine','native-engine/ui','native-engine/web']]
cxx=os.environ.get('CXX','g++');exe=out/'native-replay159';receipt=out/'compiled159.json'
if not a.skip_build:
 deps=run('dependencies',[cxx,*flags,*include,'-MM',root/'tests/native_replay159.cpp',root/'native/generated/wasm_backend.cpp'])
 sources={}
 for line in deps.replace('\\\n',' ').splitlines():
  for filename in shlex.split(line.partition(':')[2]):
   path=Path(filename);path=path if path.is_absolute() else root/path
   if path.is_file():sources[str(path.resolve())]=sha(path)
 sources[str(Path(__file__).resolve())]=sha(__file__)
 sources[str(root/'vendor/libsmacker/smacker.c')]=sha(root/'vendor/libsmacker/smacker.c')
 translated=[]
 for name,unit in [('candidate',root/'tests/native_replay159.cpp'),('backend',root/'native/generated/wasm_backend.cpp')]:
  pp=out/(name+'.ii');run(name+'-preprocess',[cxx,*flags,*include,'-E',unit,'-o',pp]);translated.append(pp)
 assert all(sha(k)==v for k,v in sources.items()),'Sources changed during preprocessing'
 run('smacker',['gcc','-O2','-c',root/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
 run('candidate-compile',['flock','/tmp/stardroid-compile159.lock',cxx,'-std=c++17','-O1','-g0','-rdynamic','-pthread',*translated,out/'smacker.o','-o',exe])
 receipt.write_text(json.dumps({'sourceSha256':sources,'binarySha256':sha(exe),'preprocessedSha256':{str(p):sha(p) for p in translated}},indent=2)+'\n')
compiled=json.loads(receipt.read_text());assert sha(exe)==compiled['binarySha256'];assert all(sha(k)==v for k,v in compiled['sourceSha256'].items()),'Candidate source changed; rebuild required'
manifest=[]
for name in ['LastReplay','example','stryker','stryker2','stryker3','broken_tags']:
 f=a.fixtures/(name+'.rep');manifest.append({'name':f.name,'bytes':f.stat().st_size,'sha256':sha(f),'admitted':name in ('example','broken_tags')})
inputs={str((a.core/f).resolve()):sha(a.core/f) for f in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']}
inputs.update({str((a.fixtures/m['name']).resolve()):m['sha256'] for m in manifest})
output=run('run',[exe,a.core.resolve(),a.fixtures.resolve()]);print(output,end='')
assert all(sha(k)==v for k,v in compiled['sourceSha256'].items()),'Sources changed during validation'
assert all(sha(k)==v for k,v in inputs.items()),'External test inputs changed'
report={'suite':'replay159','build':159,'passed':True,'sourceSha256':compiled['sourceSha256'],'compiled':compiled,'inputSha256':inputs,'steps':steps,
 'fixture_source':'https://github.com/imbateam-gg/downgrade-replay','fixture_commit':'356c283e9913dc329446a44386bc572d6ddf18f1','fixtures':manifest,'log':output,
 'supported':'SC:R seRS/GCFG1 build10145 flags0 or4, BFIX(4,0), exact classic or expanded LMTS; melee/FFA/Top vs Bottom/ordinary UMS. Unknown commands/settings reject.',
 'limits':['Repeated playback and seek parity verify determinism, not an independent retail game-state oracle.','Two admitted real recordings provide command-reference consistency evidence; other builds are explicitly rejected.','External fixtures and original game assets are not redistributed.','No physical Android retail replay comparison performed.']}
(root/'validation').mkdir(exist_ok=True);(root/'validation/replay159.json').write_text(json.dumps(report,indent=2)+'\n')
