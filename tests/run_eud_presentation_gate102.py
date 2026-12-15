#!/usr/bin/env python3
"""Run native, actual Android-method/pixel and static-reference presentation gates."""
from pathlib import Path
import argparse,datetime,hashlib,json,subprocess,sys,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def snapshot():
 files=[*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native').rglob('*.h')),*sorted((ROOT/'native').rglob('*.cpp')),*sorted((ROOT/'app/src/main/java').rglob('*.java')),
  *[ROOT/'tests'/n for n in ['run_eud_presentation_gate102.py','run_eud_presentation102.py','native_eud_presentation102.cpp','create_eud_presentation102.py','run_desktop_input102.py','run_desktop_input95.py','run_gamepad102.py','run_gamepad81.py','run_map_scroll79.py','run_menu_recovery.py','inspect_eud_presentation102.py']]]
 return {str(p.relative_to(ROOT)):sha(p) for p in files}
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['data','java-home','android-jar','json-jar','exe','extract']:p.add_argument('--'+name,type=Path,required=True)
 p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-presentation102')
 p.add_argument('--report',type=Path,default=ROOT/'validation/eud-presentation-gate102.json');p.add_argument('--skip-build',action='store_true')
 a=p.parse_args()
 for name,value in vars(a).items():
  if isinstance(value,Path):setattr(a,name,value.resolve())
 a.output.mkdir(parents=True,exist_ok=True);a.report.parent.mkdir(parents=True,exist_ok=True)
 before=snapshot();rows=[]
 def run(name,script,args):
  report=a.report.parent/(name+'.json');command=[sys.executable,str(ROOT/'tests'/script),*map(str,args),'--report',str(report)];start=time.monotonic()
  result=subprocess.run(command,cwd=ROOT,capture_output=True,text=True);log=a.output/(name+'-gate.log');log.write_text(result.stdout+result.stderr)
  receipt=json.loads(report.read_text()) if report.exists() else {}
  passed=result.returncode==0 and receipt.get('passed') is True
  rows.append(dict(name=name,passed=passed,command=command,exitCode=result.returncode,seconds=round(time.monotonic()-start,3),report=str(report),reportSha256=sha(report) if report.exists() else None,log=str(log),logSha256=sha(log)))
  print(name,'PASS' if passed else 'FAIL',flush=True)
  if not passed:print((result.stdout+result.stderr)[-4000:],flush=True)
  return passed
 run('eud-presentation102','run_eud_presentation102.py',['--data',a.data,'--output',a.output]+(['--skip-build'] if a.skip_build else []))
 java=['--java-home',a.java_home,'--android-jar',a.android_jar,'--json-jar',a.json_jar]
 run('desktop-input102','run_desktop_input102.py',java)
 run('gamepad102','run_gamepad102.py',java+['--data',a.data,'--extract',a.extract])
 run('eud-presentation-reference102','inspect_eud_presentation102.py',['--exe',a.exe])
 stable=before==snapshot();passed=all(row['passed'] for row in rows) and stable
 a.report.write_text(json.dumps(dict(build=102,passed=passed,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),sourcesUnchangedDuringRun=stable,sourceSha256=before,steps=rows,
  physicalAndroid=False,limits=['Portable42ms Android input ramp, not retail polling parity.','Resource packed origin only; other dialog fields and callbacks remain unsupported.','AWT/JNI drawing/input shims plus actual native simulation; no physical Android test or complete community-map playthrough.']),indent=2)+'\n')
 return 0 if passed else 1
if __name__=='__main__':raise SystemExit(main())
