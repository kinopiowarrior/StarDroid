#!/usr/bin/env python3
"""Bounded async decoder lifecycle and real GLES equivalence; synthetic art only."""
import argparse,hashlib,json,os,shlex,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--include',type=Path,default=ROOT/'build-native/lighting151/include')
 p.add_argument('--work',type=Path,default=ROOT/'build-native/async159')
 p.add_argument('--report',type=Path,default=ROOT/'validation/async159.json');a=p.parse_args()
 a.work.mkdir(parents=True,exist_ok=True)
 sources=[ROOT/'tests/native_async159.cpp',ROOT/'tests/native_async_gpu159.cpp',ROOT/'native/gpu_renderer.cpp']
 inputs={Path(__file__).resolve()}
 for source in sources:
  deps=subprocess.check_output(['g++','-std=c++17','-DUSE_OZONE','-I'+str(a.include),'-MM','-MT','deps',source],text=True)
  inputs|={Path(x).resolve()for x in shlex.split(deps.replace('\\\n',' ').partition(':')[2]) if Path(x).resolve().is_relative_to(ROOT)}
 before={str(p.relative_to(ROOT)):sha(p)for p in sorted(inputs)}
 env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1',ASAN_OPTIONS='detect_leaks=0:halt_on_error=1',UBSAN_OPTIONS='halt_on_error=1')
 runs=[]
 for name,sanitize,gpu in [('concurrency',False,False),('concurrency-asan-ubsan',True,False),('real-gles',False,True),('real-gles-asan-ubsan',True,True)]:
  binary=a.work/name;source=sources[1 if gpu else 0]
  flags=['-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer']if sanitize else ['-O2']
  cmd=['g++','-std=c++17','-pthread',*flags,'-DUSE_OZONE','-I'+str(a.include),str(source)]
  if gpu:cmd += [str(sources[2]),'-l:libGL.so.1','-l:libEGL.so.1']
  cmd+=['-o',str(binary)]
  subprocess.run(cmd,check=True,cwd=ROOT)
  process=subprocess.run([str(binary),str(a.work/(name+'-fixtures'))],env=env,text=True,capture_output=True,timeout=120)
  log=a.work/(name+'.log');log.write_text(process.stdout+process.stderr)
  if process.returncode:raise RuntimeError(log.read_text()[-6000:])
  result=json.loads(next(x[7:]for x in process.stdout.splitlines()if x.startswith('RESULT ')))
  assert result['passed'];runs.append(dict(mode=name,**result,logSha256=sha(log),binarySha256=sha(binary)));print(name,result,flush=True)
 after={str(p.relative_to(ROOT)):sha(p)for p in sorted(inputs)}
 if before!=after:raise RuntimeError('Async input changed during tests; rerun after source freeze')
 a.report.parent.mkdir(parents=True,exist_ok=True)
 a.report.write_text(json.dumps(dict(build=159,passed=True,sourceSha256=before,runs=runs,
   scope='Bounded queues, cold/warm nonblocking reads during gated worker decode, aliases, immutable material upgrades, trim epochs, replacement generations, Classic/HD toggles, exact seven-layer output, malformed assets, borrowed frame lifetimes, pinned pressure recovery, destructor join, concurrent pressure, CPU/GLES equality after ready and actual EGL context destruction/recreation. This focused probe compiles the loader and production GPU compositor, not the full engine/Android frame loop, which requires the separate release build. Synthetic art only; no physical phone frame-rate or full retail campaign result.'),indent=2)+'\n')
 print(a.report)
if __name__=='__main__':main()
