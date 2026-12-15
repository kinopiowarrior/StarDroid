#!/usr/bin/env python3
"""Drop-window memory, real RoomMatch departure, native save/replay and original map evidence."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def snapshot():
 paths=[*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native-engine/web').glob('*.cpp')),*sorted((ROOT/'native').rglob('*.h')),*sorted((ROOT/'native').rglob('*.cpp')),*sorted((ROOT/'app/src/main/java').rglob('*.java')),
  *[ROOT/'tests'/n for n in ['run_eud_drop105.py','native_eud_drop105.cpp','native_ums_integration89.cpp','create_eud_drop105.py','create_eud_vm95.py','create_ums_fixtures89.py','RoomDrop105Test.java','RoomMatchTest.java','inspect_eud_sniper104.py','inspect_eud_drop105.py','inspect_eud_data99.py']],ROOT/'scripts/rebuild_mission_mpq.py',ROOT/'vendor/libsmacker/smacker.c',ROOT/'vendor/libsmacker/smacker.h']
 # Include embedded vendor C sources and all local C/C++ headers.
 paths.extend(p for folder in ('native','native-engine','vendor') for p in (ROOT/folder).rglob('*')
              if p.is_file() and p.suffix in ('.h','.hpp','.c','.cpp','.cc','.inc','.ipp','.inl'))
 return {str(p.relative_to(ROOT)):sha(p)for p in paths}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True)
 p.add_argument('--retail-exe',type=Path);p.add_argument('--original-map',type=Path);p.add_argument('--compile-lock',type=Path);p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-drop105');p.add_argument('--report',type=Path,default=ROOT/'validation/eud-drop105.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);before=snapshot();inputs={str((a.data/n).resolve()):sha(a.data/n)for n in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']};inputs[str(a.json_jar.resolve())]=sha(a.json_jar)
 for name in [a.retail_exe,a.original_map]:
  if name:inputs[str(name.resolve())]=sha(name)
 steps=[];exe=out/'native-eud-drop105';receipt=exe.with_suffix('.sources.json');fixtures=out/'fixtures';java=out/'java';java.mkdir(exist_ok=True)
 def run(name,command,timeout=900,accepted=(0,),compile=False):
  command=list(map(str,command))
  if compile and a.compile_lock:command=['flock',str(a.compile_lock),*command]
  start=time.monotonic()
  try:r=subprocess.run(command,cwd=ROOT,text=True,encoding='utf-8',errors='replace',stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout);code,text=r.returncode,r.stdout
  except subprocess.TimeoutExpired as ex:code=-1;text=(ex.stdout.decode('utf-8','replace')if isinstance(ex.stdout,bytes)else ex.stdout or '')+'\nTIMEOUT\n'
  log=out/(name+'.log');log.write_text(text);row=dict(name=name,command=command,exitCode=code,passed=code in accepted,seconds=round(time.monotonic()-start,3),log=log.name,logSha256=sha(log))
  for line in text.splitlines():
   for marker in ['RESULT ','BOUNDARY ','PROBE ']:
    if line.startswith(marker):row['summary']=json.loads(line[len(marker):])
  steps.append(row);print(name,'PASS'if row['passed']else'FAIL',flush=True)
  if not row['passed']:print(text[-6000:],flush=True)
  return row['passed']
 okay=run('fixtures',['python3',ROOT/'tests/create_eud_drop105.py','--output-dir',fixtures]);fixture_rows=json.loads((fixtures/'fixtures.json').read_text());fixture_hashes={str((fixtures/r['file']).resolve()):r['sha256']for r in fixture_rows}
 if a.skip_build:
  old=json.loads(receipt.read_text());assert old['sourceSha256']==before and old['binarySha256']==sha(exe),'Binary differs from source receipt'
 else:
  okay=run('build-smacker',['gcc','-O0','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],compile=True)and okay
  if okay:okay=run('build-native',['g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s)for s in ['','ui','web']],ROOT/'tests/native_eud_drop105.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],compile=True)
  if okay:receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe)),indent=2)+'\n')
 if okay:okay=run('native',[exe,a.data.resolve(),fixtures],600)
 if a.original_map and exe.exists():
  for timing in [1,2]:
   okay=run('sniper-'+str(timing),[exe,a.data.resolve(),a.original_map.resolve(),'probe',str(timing)],120,accepted=(0,3))and okay
   steps[-1]['compatibilityPass']=steps[-1]['exitCode']==0;steps[-1]['fullPlaythrough']=False
 if a.retail_exe:okay=run('retail',['python3',ROOT/'tests/inspect_eud_drop105.py','--exe',a.retail_exe])and okay
 names=['MatchSetup','RoomProtocol','RoomSnapshot','RoomMatch','NearbyProtocol','NearbyMapCodec','NearbyMatch','MatchSnapshot','PlayerNames96'];source=ROOT/'app/src/main/java/org/openbw/androidtest'
 okay=run('java-build',[a.java_home/'bin/javac','--release','8','-cp',a.json_jar,'-d',java,*[source/(n+'.java')for n in names],*[ROOT/'tests'/(n+'.java')for n in ['RoomMatchTest','RoomDrop105Test']]])and okay
 if okay:
  for name in ['RoomDrop105Test','RoomMatchTest']:okay=run(name,[a.java_home/'bin/java','-cp',str(java)+os.pathsep+str(a.json_jar),'org.openbw.androidtest.'+name],120)and okay
 stable=before==snapshot();unchanged=all(sha(p)==v for p,v in inputs.items());fixture_stable=all(sha(p)==v for p,v in fixture_hashes.items())
 report=dict(testedBuild=105,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=okay and stable and unchanged and fixture_stable,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,fixturesUnchangedDuringRun=fixture_stable,sourceSha256=before,inputSha256=inputs,fixtureSha256=fixture_hashes,fixtures=fixture_rows,fixtureGeneratorSha256=sha(ROOT/'tests/create_eud_drop105.py'),binarySha256=sha(exe)if exe.exists()else None,buildSkipped=a.skip_build,steps=steps,limits=['Production RoomMatch transport uses a deterministic mock engine; native simulation, removal, save and replay are separately verified against caller-owned game archives.','Host-authoritative portable drop UI uses the actual map countdown with deterministic ordered closing records. No host migration or complete original SNet voting emulation is claimed.','No physical-device test or full original-map playthrough is claimed.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
