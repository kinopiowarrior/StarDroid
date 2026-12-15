#!/usr/bin/env python3
"""Build and run production extended-sight regression without game archives."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-sight103')
 p.add_argument('--report',type=Path,default=ROOT/'validation/eud-sight103.json')
 p.add_argument('--compiler',default='g++')
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 paths=sorted((ROOT/'native-engine').rglob('*.h'))+[ROOT/'tests/native_eud_sight103.cpp',Path(__file__)]
 before={str(x.relative_to(ROOT)):sha(x) for x in paths}
 exe=out/'native-eud-sight103';steps=[];okay=True
 commands=[('compile',[a.compiler,'-std=c++17','-O1','-g1','-fsanitize=address','-fno-omit-frame-pointer','-I'+str(ROOT/'native-engine'),ROOT/'tests/native_eud_sight103.cpp','-o',exe]),('vision',[exe])]
 summary=None
 for name,command in commands:
  start=time.monotonic();command=list(map(str,command))
  try:
   env=dict(os.environ)
   # The execution host uses ptrace; LeakSanitizer cannot run there.
   # AddressSanitizer memory bounds/use-after-free checks remain enabled.
   if name=='vision': env['ASAN_OPTIONS']='detect_leaks=0'
   r=subprocess.run(command,cwd=ROOT,env=env,capture_output=True,text=True,timeout=600)
   code=r.returncode;log=r.stdout+r.stderr
  except subprocess.TimeoutExpired:
   code=-1;log='TIMEOUT\n'
  path=out/(name+'.log');path.write_text(log)
  steps.append(dict(name=name,command=command,exitCode=code,passed=code==0,seconds=round(time.monotonic()-start,3),log=str(path),logSha256=sha(path)))
  print(name,'PASS' if code==0 else 'FAIL',flush=True)
  for line in log.splitlines():
   if line.startswith('RESULT '): summary=json.loads(line[7:])
  if code:
   print(log[-6000:]);okay=False;break
 stable=before=={str(x.relative_to(ROOT)):sha(x) for x in paths}
 report=dict(build=103,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=okay and stable and summary is not None,sourcesUnchangedDuringRun=stable,sourceSha256=before,binarySha256=sha(exe) if exe.exists() else None,steps=steps,summary=summary,
  limits=['LeakSanitizer disabled for ptrace-based execution host; AddressSanitizer remains enabled.','Synthetic native terrain regression, no original community-map playthrough.','Portable mask-table extension to range32; no claim of arbitrary client layout or executable-code emulation.','No physical Android test or network-radio test.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
 return 0 if report['passed'] else 1
if __name__=='__main__': raise SystemExit(main())
