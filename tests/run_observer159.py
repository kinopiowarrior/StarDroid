#!/usr/bin/env python3
"""Validate local observer isolation, saves, replay parity and genuine158 migration."""
from pathlib import Path
import argparse,hashlib,json,shlex,subprocess,time,zipfile
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--data',type=Path,required=True);ap.add_argument('--baseline-archive',type=Path,required=True)
 ap.add_argument('--output',type=Path,default=ROOT/'build-native/observer159');ap.add_argument('--report',type=Path,default=ROOT/'validation/observer159.json');ap.add_argument('--skip-build',action='store_true');ap.add_argument('--reuse-baseline-build',action='store_true');a=ap.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);data=a.data.resolve();archive=a.baseline_archive.resolve();steps=[]
 def run(name,cmd,timeout=1200):
  log=out/(name+'.log');started=time.monotonic()
  with log.open('w') as file:r=subprocess.run(list(map(str,cmd)),cwd=ROOT,stdout=file,stderr=subprocess.STDOUT,timeout=timeout)
  output=log.read_text();steps.append(dict(name=name,command=list(map(str,cmd)),seconds=round(time.monotonic()-started,3),exitCode=r.returncode,logSha256=sha(log)))
  print(name,'PASS' if not r.returncode else 'FAIL',flush=True)
  if r.returncode:raise RuntimeError(output[-6000:])
  return output
 run('maps',['python3',ROOT/'tests/create_observer159.py',out/'maps'])
 run('ums-maps',['python3',ROOT/'tests/create_ums_fixtures89.py','--output-dir',out/'maps'])
 baseline=out/'baseline158'
 with zipfile.ZipFile(archive) as z:
  for name in z.namelist():
   p=Path(name);rel=Path(*p.parts[1:])
   if not name.endswith('/') and (len(rel.parts)==1 or rel.parts[0] in ('native','vendor','scripts','patches')):
    dest=baseline/rel;contents=z.read(name);dest.parent.mkdir(parents=True,exist_ok=True)
    if not dest.exists() or dest.read_bytes()!=contents:dest.write_bytes(contents)
 run('baseline-prepare',['python3',baseline/'scripts/prepare_native.py'])
 flags=['-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
 def include(root):return ['-I'+str(root/'native-engine'/name) for name in ('','ui','web')]
 writer=out/'writer158';writer_source=baseline/'tests/native_observer_migration159.cpp';writer_source.parent.mkdir(exist_ok=True)
 if not a.reuse_baseline_build:
  writer_source.write_bytes((ROOT/'tests/native_observer_migration159.cpp').read_bytes())
  run('writer-smacker',['gcc','-O2','-c',baseline/'vendor/libsmacker/smacker.c','-o',out/'writer-smacker.o'])
  run('writer-compile',['flock','/tmp/stardroid-compile159.lock','g++',*flags,'-DOBSERVER159_LEGACY_WRITER',*include(baseline),writer_source,baseline/'native/generated/wasm_backend.cpp',out/'writer-smacker.o','-o',writer])
 assert writer.exists() and writer_source.exists()
 # Check every native input rebuilt from the delivered archive, not a copy of159.
 baseline_sources={str(p.relative_to(baseline)):sha(p) for directory in ('native','native-engine','vendor') for p in (baseline/directory).rglob('*') if p.is_file() and p.suffix in ('.h','.hpp','.cpp','.c','.inc')}
 before={str(p):sha(p) for p in [archive,data/'StarDat.mpq',data/'BrooDat.mpq',data/'patch_rt.mpq',writer,writer_source]}
 (out/'saves').mkdir(exist_ok=True)
 run('genuine158-writer',[writer,data,out/'maps',out/'saves'])
 assert all(sha(p)==value for p,value in before.items()),'Legacy inputs changed'
 exe=out/'candidate';receipt=out/'compiled159.json'
 if not a.skip_build:
  deps=run('candidate-dependencies',['g++',*flags,*include(ROOT),'-MM',ROOT/'tests/native_observer159.cpp',ROOT/'native/generated/wasm_backend.cpp'])
  sources={}
  for line in deps.replace('\\\n',' ').splitlines():
   for filename in shlex.split(line.partition(':')[2]):
    p=Path(filename);p=p if p.is_absolute() else ROOT/p
    if p.is_file():sources[str(p.resolve())]=sha(p)
  sources[str(Path(__file__).resolve())]=sha(__file__)
  translated=[]
  for label,unit in [('candidate',ROOT/'tests/native_observer159.cpp'),('backend',ROOT/'native/generated/wasm_backend.cpp')]:
   pp=out/(label+'.ii');run(label+'-preprocess',['g++',*flags,*include(ROOT),'-E',unit,'-o',pp]);translated.append(pp)
  assert all(sha(p)==value for p,value in sources.items()),'Candidate changed during preprocessing'
  run('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
  run('candidate-compile',['flock','/tmp/stardroid-compile159.lock','g++','-std=c++17','-O0','-g0','-pthread',*translated,out/'smacker.o','-o',exe])
  receipt.write_text(json.dumps(dict(sourceSha256=sources,binarySha256=sha(exe),preprocessedSha256={p.name:sha(p) for p in translated}),indent=2)+'\n')
 compiled=json.loads(receipt.read_text());assert sha(exe)==compiled['binarySha256']
 assert all(sha(p)==value for p,value in compiled['sourceSha256'].items()),'Candidate source changed; rebuild required'
 output=run('observer',[exe,data,out/'maps',out/'saves'],600)
 assert all(sha(p)==value for p,value in compiled['sourceSha256'].items()),'Candidate source changed during validation'
 rows=[json.loads(line[7:]) for line in output.splitlines() if line.startswith('RESULT ')]
 inputs={**before,**{str(p):sha(p) for p in (out/'maps').iterdir() if p.is_file()},**{str(p):sha(p) for p in (out/'saves').iterdir() if p.is_file()}}
 report=dict(build=159,passed=True,scope='Local non-UMS observer role, all2/eight AI players in Melee/FFA/Teams, no local commands or cheat mutation, player0 AI, readonly views/statistics, neutral match-end results, schema24 roundtrip and atomic role rejection, own observer replay initialization/playback/seek parity; genuine delivered158/schema23 ordinary andUMS saves preserve720 continuation frames.',sourceSha256=compiled['sourceSha256'],inputSha256=inputs,baselineSourceArchiveSha256=sha(archive),baselineSourceSha256=baseline_sources,compiled=compiled,steps=steps,results=rows,physicalAndroidTested=False)
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
