#!/usr/bin/env python3
"""Genuine160 save writer and retained161 checks using the shared AI candidate."""
from pathlib import Path
import argparse,hashlib,json,os,shlex,subprocess,time,zipfile
ROOT=Path(__file__).resolve().parents[1]
EXPECTED160='f73caaffb94970bb30df3eff83907e95767b432407c60c9c9846dceff885ccc0'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--data',type=Path,required=True);p.add_argument('--baseline-archive',type=Path,required=True)
 p.add_argument('--output',type=Path,default=ROOT/'build-native/retained161');p.add_argument('--reuse-writer',action='store_true')
 p.add_argument('--candidate',type=Path);p.add_argument('--candidate-receipt',type=Path);a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 cxx=os.environ.get('CXX',str(ROOT/'.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++'));core=a.data.resolve();archive=a.baseline_archive.resolve();assert sha(archive)==EXPECTED160,'Expected exact delivered1.8.18 source archive';steps=[]
 sources={str(f.resolve()):sha(f)for f in[Path(__file__),ROOT/'tests/native_retained161.h',ROOT/'tests/create_retained161.py',ROOT/'tests/create_observer159.py',ROOT/'tests/create_ums_fixtures89.py']}
 def run(label,command,timeout=1800,cwd=ROOT):
  log=out/(label+'.log');started=time.monotonic()
  with log.open('w')as stream:r=subprocess.run(list(map(str,command)),cwd=cwd,stdout=stream,stderr=subprocess.STDOUT,timeout=timeout)
  text=log.read_text();steps.append(dict(name=label,command=list(map(str,command)),exitCode=r.returncode,seconds=round(time.monotonic()-started,3),logSha256=sha(log)))
  print(label,'PASS'if r.returncode==0 else'FAIL',flush=True)
  if r.returncode:raise RuntimeError(text[-8000:])
  return text
 run('maps',['python3',ROOT/'tests/create_retained161.py','--output-dir',out/'maps'])
 baseline=out/'baseline160';writer=out/'writer160';receipt=out/'compiled-writer160.json'
 if not a.reuse_writer:
  with zipfile.ZipFile(archive)as z:
   for name in z.namelist():
    rel=Path(*Path(name).parts[1:])
    if name.endswith('/')or not rel.parts:continue
    if len(rel.parts)==1 or rel.parts[0]in('native','vendor','scripts','patches','third_party')or str(rel)=='tests/native_ums_integration89.cpp':
     dest=baseline/rel;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(z.read(name))
  run('prepare160',['python3',baseline/'scripts/prepare_native.py'])
  (baseline/'tests/native_retained161.h').write_bytes((ROOT/'tests/native_retained161.h').read_bytes())
  source=baseline/'tests/retained-writer161.cpp';source.write_text('#define main integration89_main\n#include "native_ums_integration89.cpp"\n#undef main\n#include "native_retained161.h"\nint main(int argc,char**argv){try{std::cout.setf(std::ios::unitbuf);need89(argc==4,"CORE MAPS SAVES required");core89(argv[1]);return retained161(argv[1],argv[2],argv[3]);}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\\n";return 1;}}\n')
  flags=['-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-DRETAINED161_LEGACY_WRITER',*['-I'+str(baseline/'native-engine'/part)for part in('','ui','web')]]
  units=[source,baseline/'native/generated/wasm_backend.cpp'];deps=run('writer-dependencies',[cxx,*flags,'-MM',*units]);bound={}
  for line in deps.replace('\\\n',' ').splitlines():
   for filename in shlex.split(line.partition(':')[2]):
    f=Path(filename);f=f if f.is_absolute()else ROOT/f
    if f.is_file():bound[str(f.resolve())]=sha(f)
  for f in (baseline/'vendor/libsmacker').glob('*'):
   if f.is_file()and f.suffix in('.c','.h'):bound[str(f.resolve())]=sha(f)
  pp=[]
  for i,unit in enumerate(units):
   target=out/f'writer160-{i}.ii';run(f'writer-preprocess{i}',[cxx,*flags,'-E',unit,'-o',target]);pp.append(target)
  run('writer-smacker',['gcc','-O2','-c',baseline/'vendor/libsmacker/smacker.c','-o',out/'writer-smacker.o'])
  run('writer-compile',['flock','/tmp/stardroid-compile161.lock',cxx,'-std=c++17','-O0','-g0','-pthread',*pp,out/'writer-smacker.o','-o',writer])
  assert all(sha(f)==h for f,h in bound.items()),'Genuine160 writer sources changed'
  receipt.write_text(json.dumps(dict(baselineSourceArchiveSha256=sha(archive),dependenciesSha256=bound,preprocessedSha256={str(f):sha(f)for f in pp},executableSha256=sha(writer)),indent=2)+'\n')
 compiled=json.loads(receipt.read_text());assert sha(writer)==compiled['executableSha256'];assert all(sha(f)==h for f,h in compiled['dependenciesSha256'].items())
 assert (baseline/'tests/native_retained161.h').read_bytes()==(ROOT/'tests/native_retained161.h').read_bytes(),'Writer harness changed; rebuild required'
 inputs={str(f):sha(f)for f in[archive,*[core/name for name in('StarDat.mpq','BrooDat.mpq','patch_rt.mpq','StarCraft.mpq','BroodWar.mpq')],*(out/'maps').iterdir()]if f.is_file()}
 (out/'saves').mkdir(exist_ok=True);run('genuine160-writer',[writer,core,out/'maps',out/'saves'])
 assert all(sha(f)==h for f,h in inputs.items()),'Legacy inputs changed'
 inputs.update({str(f):sha(f)for f in(out/'saves').iterdir()if f.is_file()})
 assert all(sha(f)==h for f,h in sources.items()),'Retained harness changed during writer run'
 writer_report=dict(passed=True,sourceBuild=160,schema=24,genuineSaveCount=8,genuineReplayCount=1,compiled=compiled,sourceSha256=sources,inputSha256=inputs,steps=steps)
 (out/'genuine160.json').write_text(json.dumps(writer_report,indent=2)+'\n')
 if not a.candidate:return
 assert a.candidate_receipt,'Shared candidate compile receipt required'
 shared=json.loads(a.candidate_receipt.read_text());candidate=a.candidate.resolve()
 # The AI runner exports these two exact fields; every header is bound before
 # preprocessing, so a stale candidate cannot pass through this retained mode.
 assert sha(candidate)==shared['executableSha256'],'Shared candidate binary changed'
 bound=shared['dependenciesSha256'];assert all(sha(f)==h for f,h in bound.items()),'Shared candidate sources changed'
 assert str((ROOT/'tests/native_retained161.h').resolve())in bound,'Shared candidate did not bind retained checks'
 text=run('retained161',[candidate,core,'retained',out/'maps',out/'saves'],1200)
 assert all(sha(f)==h for f,h in bound.items()),'Shared candidate sources changed during run'
 assert all(sha(f)==h for f,h in inputs.items()),'Retained inputs changed during run'
 result=json.loads(next(line[len('RETAINED161 '):]for line in text.splitlines()if line.startswith('RETAINED161 ')))
 assert result['passed']and result['genuine160Saves']==8 and result['genuine160ReplayFrames']==480 and result['replayCompatibility']==161 and result['legacyReplayCompatibility']==160
 assert all(sha(f)==h for f,h in sources.items()),'Retained harness changed during candidate run'
 report=dict(build=161,passed=True,sourceSaveSchema=24,targetSaveSchema=25,replayCompatibility=161,legacyReplayCompatibility=160,result=result,compiled=shared,sourceSha256=sources,baselineWriter=writer_report,steps=steps,
  scope='Exact delivered1.8.18 normal, Original opening, observer2/8/closed0, UMS, original Terran4 and Brood War Terran3 saves retain exact world state and12480 continuation frames while depletion recovery is inactive (Original hashes project out the new policy tag only); schema25 watch hashing, restoration, migration and malformed-state atomic rejection; genuine160 observer recording playback480 frames, backward seek240 and continuation240; current observer save, own recording playback and backward seek after natural depletion.',
  limits=['Campaign witnesses cover only early Terran4 and Brood War Terran3 snapshots plus 2400 frames each, not full campaign or retail parity.','Observer replay depletion fixture deliberately uses128 minerals per field for a short deterministic test; standard-resource recovery endurance is validated separately.','No physical Android or live multiplayer testing.'])
 (ROOT/'validation/native-retained161.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
