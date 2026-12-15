#!/usr/bin/env python3
"""Build/test ordered pointer memory, Java input routing, save/replay and original-map boundaries."""
from pathlib import Path
import argparse,datetime,hashlib,json,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def snapshot():
 paths=[*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native-engine/web').glob('*.cpp')),*sorted((ROOT/'native').rglob('*.h')),*sorted((ROOT/'native').rglob('*.cpp')),*sorted((ROOT/'app/src/main/java').rglob('*.java')),*[ROOT/'tests'/n for n in ['run_eud_mouse105.py','native_eud_mouse105.cpp','run_desktop_input105.py','create_eud_mouse105.py','native_ums_integration89.cpp','create_eud_vm95.py','create_ums_fixtures89.py','eud_mouse105_reference.json','inspect_eud_mouse105.py']],ROOT/'scripts/rebuild_mission_mpq.py',ROOT/'vendor/libsmacker/smacker.c',ROOT/'vendor/libsmacker/smacker.h']
 # Include embedded vendor C sources and all local C/C++ headers.
 paths.extend(p for folder in ('native','native-engine','vendor') for p in (ROOT/folder).rglob('*')
              if p.is_file() and p.suffix in ('.h','.hpp','.c','.cpp','.cc','.inc','.ipp','.inl'))
 return {str(p.relative_to(ROOT)):sha(p)for p in paths}
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for field in ['data','java-home','android-jar','json-jar']:p.add_argument('--'+field,type=Path,required=True)
 p.add_argument('--retail-exe',type=Path);p.add_argument('--original-map',type=Path);p.add_argument('--compile-lock',type=Path);p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-mouse105');p.add_argument('--report',type=Path,default=ROOT/'validation/eud-mouse105.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);before=snapshot();steps=[];inputs={str((a.data/n).resolve()):sha(a.data/n)for n in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']}
 for f in [a.android_jar,a.json_jar,a.retail_exe,a.original_map]:
  if f:inputs[str(f.resolve())]=sha(f)
 exe=out/'native-eud-mouse105';receipt=exe.with_suffix('.sources.json');fixtures=out/'fixtures'
 def run(name,cmd,timeout=900,accepted=(0,),compile=False):
  cmd=list(map(str,cmd));cmd=['flock',str(a.compile_lock),*cmd]if compile and a.compile_lock else cmd;start=time.monotonic()
  try:r=subprocess.run(cmd,cwd=ROOT,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=timeout);code,output=r.returncode,r.stdout+r.stderr
  except subprocess.TimeoutExpired as ex:code=-1;output=str(ex.stdout or '')+'\nTIMEOUT\n'
  log=out/(name+'.log');log.write_text(output);row=dict(name=name,command=cmd,exitCode=code,passed=code in accepted,seconds=round(time.monotonic()-start,3),log=log.name,logSha256=sha(log))
  for line in output.splitlines():
   for marker in ['RESULT ','BOUNDARY ','PROBE ']:
    if line.startswith(marker):row['summary']=json.loads(line[len(marker):])
  steps.append(row);print(name,'PASS'if row['passed']else'FAIL',flush=True)
  if not row['passed']:print(output[-6000:],flush=True)
  return row['passed']
 okay=run('fixtures',['python3',ROOT/'tests/create_eud_mouse105.py','--output-dir',fixtures]);rows=json.loads((fixtures/'fixtures.json').read_text());fixture_hashes={str((fixtures/r['file']).resolve()):r['sha256']for r in rows}
 if a.skip_build:
  old=json.loads(receipt.read_text());assert old['sourceSha256']==before and old['binarySha256']==sha(exe),'Binary differs from source receipt'
 else:
  okay=run('build-smacker',['gcc','-O0','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],compile=True)and okay
  if okay:okay=run('build-native',['g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s)for s in ['','ui','web']],ROOT/'tests/native_eud_mouse105.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],compile=True)
  if okay:receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe)),indent=2)+'\n')
 built=okay
 if okay:okay=run('native',[exe,a.data.resolve(),fixtures],600)
 if a.original_map and built:
  for timing in [1,2]:
   okay=run('random-hero-'+str(timing),[exe,a.data.resolve(),a.original_map.resolve(),'probe',str(timing)],180,accepted=(0,3))and okay;steps[-1]['compatibilityPass']=steps[-1]['exitCode']==0;steps[-1]['fullPlaythrough']=False
 if a.retail_exe:okay=run('retail',['python3',ROOT/'tests/inspect_eud_mouse105.py','--exe',a.retail_exe])and okay
 okay=run('java-routing',['python3',ROOT/'tests/run_desktop_input105.py','--java-home',a.java_home,'--android-jar',a.android_jar,'--json-jar',a.json_jar])and okay
 gen=out/'generated/org/openbw/androidtest/BuildConfig.java';gen.parent.mkdir(parents=True,exist_ok=True)
 gen.write_text('package org.openbw.androidtest;public final class BuildConfig {public static final boolean DEBUG=false;public static final String APPLICATION_ID="org.openbw.androidtest",BUILD_TYPE="release",VERSION_NAME="1.1.1";public static final int VERSION_CODE=105;}')
 sources=sorted((ROOT/'app/src/main/java').rglob('*.java'))+[gen];argfile=out/'java-sources.txt';argfile.write_text('\n'.join('"'+str(f)+'"'for f in sources)+'\n')
 okay=run('android-api35-compile',[a.java_home/'bin/javac','-encoding','UTF-8','--release','8','-classpath',a.android_jar,'-d',out/'api-classes','@'+str(argfile)])and okay
 stable=before==snapshot();unchanged=all(sha(f)==v for f,v in inputs.items());fixtures_stable=all(sha(f)==v for f,v in fixture_hashes.items())
 report=dict(build=105,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=okay and stable and unchanged and fixtures_stable,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,fixturesUnchangedDuringRun=fixtures_stable,sourceSha256=before,inputSha256=inputs,fixtureSha256=fixture_hashes,fixtures=rows,fixtureGeneratorSha256=sha(ROOT/'tests/create_eud_mouse105.py'),binarySha256=sha(exe)if exe.exists()else None,steps=steps,limits=['Production Java methods use deterministic Android/native-boundary test doubles; no physical phone or USB/Bluetooth mouse test.','Canonical owner input uses classic640x480 coordinates; wider/zoomed world points are projected relative to recorded640x400 camera and clamped.','Mouse fields support reads and restored temporary bit readers; arbitrary persistent memory writes or injected native callbacks remain unsupported.','Original Random Hero probes are bounded diagnostics, not complete map playthroughs.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
