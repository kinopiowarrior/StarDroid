#!/usr/bin/env python3
"""Rebuild retained memory/graphics/vision/pause checks against frozen engine105."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,re,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
SUITES=('memory','palette','graphics','vision','redraw','pause')
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def snapshot(kind):
 files={Path(__file__),ROOT/f'tests/retained105_{kind}.cpp'}
 for folder in ('native','native-engine','vendor'):
  files.update(p for p in (ROOT/folder).rglob('*') if p.is_file() and p.suffix in ('.h','.hpp','.c','.cpp','.cc','.ipp','.inc','.inl'))
 files.update(ROOT/'tests'/n for n in ('create_eud_vm95.py','create_ums_fixtures89.py'))
 files.add(ROOT/'scripts/rebuild_mission_mpq.py')
 if kind in ('vision','redraw','pause'):
  origin=104 if kind=='pause' else 103
  files.add(ROOT/f'tests/create_eud_{kind}{origin}.py')
 if kind=='vision':files.add(ROOT/'tests/create_eud_vision100.py')
 if kind=='pause':
  files.add(ROOT/'tests/native_eud_pause104.cpp');files.add(ROOT/'tests/eud_pause104.cpp')
  files.update((ROOT/'app/src/main/java').rglob('*.java'))
  files.update(ROOT/'tests'/n for n in ('RoomMatchTest.java','RoomPause104Test.java','EudPause104Test.java'))
 if kind=='memory':files.add(ROOT/'tests/native_eud_memory101.cpp')
 files={p.resolve() for p in files}
 pending=list(files)
 while pending:
  p=pending.pop()
  if p.suffix not in ('.cpp','.cc','.c','.h','.hpp','.inc','.ipp'):continue
  for name in re.findall(r'^\s*#\s*include\s*"([^"]+)"',p.read_text(errors='replace'),re.M):
   for base in (p.parent,ROOT/'native-engine',ROOT/'native-engine/ui',ROOT/'native-engine/web'):
    q=(base/name).resolve()
    if q.is_file() and q.is_relative_to(ROOT):
     if q not in files:files.add(q);pending.append(q)
     break
 return {str(p.relative_to(ROOT)):sha(p) for p in sorted(files)}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--suite',choices=(*SUITES,'all'),default='all');p.add_argument('--data',type=Path,required=True);p.add_argument('--map',type=Path,required=True);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True);p.add_argument('--compile-lock',type=Path,required=True);p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 assert re.search(r'ENGINE\s*=\s*105\b',(ROOT/'native/replay.h').read_text()),'Current engine must be105'
 for kind in SUITES if a.suite=='all' else (a.suite,):
  out=ROOT/'build-native'/('retained105-'+kind);out.mkdir(parents=True,exist_ok=True);exe=out/('native-'+kind+'105');before=snapshot(kind);steps=[];inputs={};fixtures={};okay=True
  if kind!='memory':inputs={str((a.data/n).resolve()):sha(a.data/n) for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
  if kind in ('palette','graphics'):inputs[str(a.map.resolve())]=sha(a.map)
  if kind=='pause':inputs[str(a.json_jar.resolve())]=sha(a.json_jar)
  def run(name,command,compile=False,env=None,timeout=1200):
   command=list(map(str,command))
   if compile:command=['flock',str(a.compile_lock),*command]
   started=time.monotonic();log=out/(name+'.log')
   try:
    result=subprocess.run(command,cwd=ROOT,text=True,encoding='utf-8',errors='replace',stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout,env=env);code,output=result.returncode,result.stdout
   except subprocess.TimeoutExpired as err:code=-1;output=(err.stdout.decode('utf-8','replace') if isinstance(err.stdout,bytes) else err.stdout or '')+'\nTIMEOUT\n'
   log.write_text(output);entry=dict(name=name,command=command,exitCode=code,passed=code==0,seconds=round(time.monotonic()-started,3),log=str(log),logSha256=sha(log))
   for line in output.splitlines():
    if line.startswith('RESULT '):entry['summary']=json.loads(line[7:])
   steps.append(entry);print(kind,name,'PASS' if code==0 else 'FAIL',flush=True)
   if code:print(output[-7000:],flush=True)
   return code==0
  if kind in ('vision','redraw','pause'):
   origin=104 if kind=='pause' else 103
   okay=run('fixtures',['python3',ROOT/f'tests/create_eud_{kind}{origin}.py','--output-dir',out/'fixtures'])
   fixtures={str(q):sha(q) for q in sorted((out/'fixtures').glob('*.scx'))}
  receipt=out/'sources.json'
  if a.skip_build:
   old=json.loads(receipt.read_text());assert old['sourceSha256']==before and old['binarySha256']==sha(exe),'Existing binary differs from current source receipt'
  elif okay:
   if kind=='memory':
    okay=run('compile',['g++','-std=c++17','-O1','-g1','-fsanitize=address,undefined','-fno-sanitize=null','-fno-omit-frame-pointer','-I'+str(ROOT/'native-engine'),ROOT/'tests/retained105_memory.cpp','-o',exe],True)
   else:
    okay=run('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],True)
    if okay:okay=run('compile',['g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/n) for n in ('','ui','web')],ROOT/f'tests/retained105_{kind}.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],True)
   if okay and before==snapshot(kind):receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe)),indent=2)+'\n')
  if okay:
   args=[] if kind=='memory' else [a.data.resolve(),a.map.resolve() if kind in ('palette','graphics') else out/'fixtures']
   env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0:halt_on_error=1',UBSAN_OPTIONS='halt_on_error=1:print_stacktrace=1') if kind=='memory' else None
   okay=run('native',[exe,*args],env=env,timeout=900)
  if kind=='pause' and okay:
   okay=run('pure-build',['g++','-std=c++17','-O0',ROOT/'tests/eud_pause104.cpp','-o',out/'pure'],True)
   if okay:okay=run('pure',[out/'pure'])
   src=ROOT/'app/src/main/java/org/openbw/androidtest';java=out/'java';java.mkdir(exist_ok=True)
   names=['MatchSetup','RoomProtocol','RoomSnapshot','RoomMatch','NearbyProtocol','NearbyMapCodec','NearbyMatch','MatchSnapshot','EudPause104','PlayerNames96']
   okay=run('java-build',[a.java_home/'bin/javac','--release','8','-cp',a.json_jar,'-d',java,*[src/(n+'.java') for n in names],*[ROOT/'tests'/(n+'.java') for n in ('RoomMatchTest','RoomPause104Test','EudPause104Test')]]) and okay
   if okay:
    for name in ('EudPause104Test','RoomPause104Test','RoomMatchTest'):okay=run(name,[a.java_home/'bin/java','-cp',str(java)+os.pathsep+str(a.json_jar),'org.openbw.androidtest.'+name],timeout=120) and okay
  stable=before==snapshot(kind);input_stable=all(sha(n)==h for n,h in inputs.items());fixture_stable=all(sha(n)==h for n,h in fixtures.items())
  report=dict(build=105,testedBuild=105,retainedSuiteBuild=104 if kind in ('pause','palette') else 101 if kind=='memory' else 103,passed=okay and stable and input_stable and fixture_stable,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),sourceSha256=before,inputSha256=inputs,fixtureSha256=fixtures,binary=str(exe),binarySha256=sha(exe) if exe.exists() else None,sourcesUnchangedDuringRun=stable,inputsUnchangedDuringRun=input_stable,fixturesUnchangedDuringRun=fixture_stable,steps=steps,limits=['Fresh current105 source compilation; historical labels identify assertion origins only.','Native/host-Java validation, not physical Android or complete community-map playthroughs.','Genuine legacy save migration is verified separately.'])
  if kind=='memory':report['adaptations']=['Raw Flingy movement byte3 now roundtrips; separate new movement105 tests verify actual consumers.'];report['sanitizerExclusions']=['Legacy intrusive-list null-member offset idiom.','LeakSanitizer unsupported in this host process environment.']
  if kind=='pause':report['adaptations']=['Engine guard105 and current forged-save defaultschema18; explicit schema16 migration case retained.']
  (ROOT/'validation'/('eud-retained-'+kind+'105.json')).write_text(json.dumps(report,indent=2)+'\n')
  if not report['passed']:return 1
 return 0
if __name__=='__main__':raise SystemExit(main())
