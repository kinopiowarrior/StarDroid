#!/usr/bin/env python3
"""Use only normal player input to test the unchanged Single Dark Defense map."""
from pathlib import Path
import argparse,datetime,fcntl,hashlib,json,os,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
ORIGINAL_SHA='0d9161c4ff25fd6a6e85fc4455518af43ff9be72be4b82b8853eb8dcecf5d60d'
CASES={'classic-multiplayer':(1,0),'classic-solo':(1,1),'modern-multiplayer':(2,0),'modern-solo':(2,1)}
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources():
 suffixes={'.h','.hpp','.c','.cc','.cpp','.inc','.ipp','.inl'}
 paths=sorted(p for directory in ('native-engine','native','vendor')for p in(ROOT/directory).rglob('*')if p.is_file()and p.suffix in suffixes)
 paths +=[Path(__file__),ROOT/'tests/native_eud_single_dark106.cpp',ROOT/'tests/native_ums_integration89.cpp']
 return {str(p.relative_to(ROOT)):sha(p)for p in paths}
def main():
 p=argparse.ArgumentParser();p.add_argument('--data',type=Path,required=True);p.add_argument('--map',type=Path,required=True)
 p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-single-dark106');p.add_argument('--report',type=Path,default=ROOT/'validation/eud-single-dark106.json')
 p.add_argument('--expected-engine',type=int,default=106,help='Older engines are diagnostic only and never produce a release pass');p.add_argument('--compile-lock',type=Path,default=ROOT/'build-native/compile106.lock');p.add_argument('--case',choices=CASES,action='append',default=[]);p.add_argument('--skip-build',action='store_true');p.add_argument('--build-only',action='store_true')
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);data=a.data.resolve();mapfile=a.map.resolve();assert sha(mapfile)==ORIGINAL_SHA,'Original Single Dark Defense archive differs'
 a.compile_lock=a.compile_lock.resolve();a.compile_lock.parent.mkdir(parents=True,exist_ok=True);exe=out/'native-eud-single-dark106';receipt=exe.with_suffix('.sources.json');before=sources()
 inputs={str(f):sha(f)for f in[mapfile,*[data/n for n in('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]]};steps=[];commands=[];results=[];complete=False;binary=None
 def run(name,command,timeout,cwd=None):
  command=list(map(str,command));commands.append(command);started=time.monotonic();log=out/(name+'.log')
  with log.open('w')as stream:
   try:code=subprocess.run(command,cwd=cwd or ROOT,stdout=stream,stderr=subprocess.STDOUT,timeout=timeout).returncode
   except subprocess.TimeoutExpired:code=-1;stream.write('\nTIMEOUT\n')
  text=log.read_text(errors='replace');row=dict(name=name,exitCode=code,passed=code==0,seconds=round(time.monotonic()-started,3),log=str(log),logSha256=sha(log));steps.append(row)
  print(name,'PASS'if code==0 else'FAIL',row['seconds'],flush=True)
  if code:print(text[-5000:],flush=True)
  return row,text
 try:
  if a.skip_build:
   old=json.loads(receipt.read_text());assert old['sourceSha256']==before and old['binarySha256']==sha(exe),'Current source differs from compile receipt'
  else:
   with a.compile_lock.open('a')as lock:
    fcntl.flock(lock,fcntl.LOCK_EX)
    row,_=run('build-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],600)
    if not row['passed']:raise RuntimeError('Smacker compilation failed')
    row,_=run('build-native',[os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s)for s in('','ui','web')],ROOT/'tests/native_eud_single_dark106.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],3600)
    if not row['passed']:raise RuntimeError('Native compilation failed')
   assert before==sources(),'Sources changed during compilation'
   receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe)),indent=2)+'\n')
  binary=sha(exe)
  for name in ([]if a.build_only else a.case or list(CASES)):
   timing,solo=CASES[name];cwd=out/(name+'-cwd');cwd.mkdir(exist_ok=True)
   row,text=run(name,[exe,data,mapfile,timing,solo],1800,cwd)
   summaries=[json.loads(line[7:])for line in text.splitlines()if line.startswith('RESULT ')]
   samples=[json.loads(line[12:])for line in text.splitlines()if line.startswith('TEXT_SAMPLE ')]
   observations=[json.loads(line[12:])for line in text.splitlines()if line.startswith('OBSERVATION ')]
   row.update(summaries=summaries,textSamples=samples,observations=observations)
   row['requiredEvidenceSatisfied']=row['passed']and len(summaries)==1 and summaries[0]['testedBuild']==a.expected_engine and len(observations)==3 and {s['phase']for s in samples}=={'initial','choices','start','wave','prices'} and summaries[0]['frames']==1800 and summaries[0]['waveCounter']==1 and summaries[0]['createdSCVs']==171 and summaries[0]['authoredSpawnBatches']==19 and summaries[0]['outcome']==0 and summaries[0]['peakSCV']>=9 and summaries[0]['saveContinuationVerified'] and summaries[0]['exactVisibleTextReplay'] and summaries[0]['replayFrames']==1800
   samples_folder=out/(name+'-text-samples');samples_folder.mkdir(exist_ok=True);sample_files=[]
   for sample in samples:
    if sample.get('variant')!=0:continue
    target=samples_folder/(sample['phase']+'.txt');target.write_text(sample['wire'])
    sample_files.append(dict(phase=sample['phase'],frame=sample['frame'],path=str(target),sha256=sha(target)))
   row['sampleFiles']=sample_files
   results.append(row)
  complete=True
 finally:
  stable=before==sources();unchanged=all(sha(path)==h for path,h in inputs.items());binaryStable=binary is not None and sha(exe)==binary
  diagnostic_pass=complete and stable and unchanged and binaryStable and all(r['requiredEvidenceSatisfied']for r in results)
  acceptance_complete=complete and not a.build_only and len(results)==len(CASES) and {r['name']for r in results}==set(CASES)
  report=dict(build=106,expectedEngine=a.expected_engine,diagnosticOnly=a.expected_engine!=106,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=diagnostic_pass and acceptance_complete and a.expected_engine==106,complete=acceptance_complete,executionComplete=complete,diagnosticPassed=diagnostic_pass,buildOnly=a.build_only,sourceSha256=before,inputSha256=inputs,binarySha256=binary,sourcesUnchangedDuringRun=stable,originalInputsUnchanged=unchanged,binaryUnchangedDuringRun=binaryStable,commands=commands,steps=steps,cases=results,limits=['The original archive and authored triggers remain unchanged. Only native Select, Move, and Insert key input are issued.','The full first-wave spawn sequence is checked; this is not a winning map playthrough.','Text is captured from the actual native visible-text view; Android glyph pixels require the separate renderer checks.','No physical Android or multi-phone radio test is implied.'])
  a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
 return 0 if report['diagnosticPassed']else 1
if __name__=='__main__':raise SystemExit(main())
