#!/usr/bin/env python3
"""Production Classic GLES integer rendering vs an independent CPU oracle."""
import argparse,hashlib,json,os,shlex,subprocess,time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--include',type=Path,required=True);p.add_argument('--sanitize',action='store_true')
 p.add_argument('--report',type=Path,default=ROOT/'validation/classic-gpu169.json');a=p.parse_args()
 work=ROOT/'build-native/classic169';work.mkdir(parents=True,exist_ok=True)
 compiler=os.environ.get('CXX','g++');flags=['-std=c++17','-g0','-pthread','-DUSE_OZONE','-I'+str(a.include.resolve())]
 sources=[ROOT/'tests/native_classic_gpu169.cpp',ROOT/'native/gpu_renderer.cpp'];deps={Path(__file__).resolve()}
 for src in sources:
  output=subprocess.check_output([compiler,*flags,'-MM','-MT','deps',str(src)],text=True)
  deps.update(Path(n).resolve()for n in shlex.split(output.replace('\\\n',' ').partition(':')[2]))
 def inputs():return {str(f.relative_to(ROOT)):digest(f)for f in sorted(deps)if f.is_relative_to(ROOT)}
 before=inputs();results=[]
 for mode in (['optimized','asan-ubsan']if a.sanitize else['optimized']):
  executable=work/('parity-'+mode);opt=['-O2']if mode=='optimized'else['-O1','-fno-omit-frame-pointer','-fsanitize=address,undefined']
  command=[compiler,*flags,*opt,*map(str,sources),'-l:libGL.so.1','-l:libEGL.so.1','-o',str(executable)]
  build=subprocess.run(command,capture_output=True,text=True,cwd=ROOT);(work/(mode+'.compile.log')).write_text(build.stdout+build.stderr)
  if build.returncode:raise RuntimeError(build.stderr[-5000:])
  start=time.monotonic();run=subprocess.run([executable],capture_output=True,text=True,timeout=180,cwd=ROOT,
    env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1',ASAN_OPTIONS='detect_leaks=0:halt_on_error=1',UBSAN_OPTIONS='halt_on_error=1'))
  log=work/(mode+'.log');log.write_text(run.stdout+run.stderr);print(run.stdout,end='')
  if run.returncode:raise RuntimeError(run.stderr[-5000:])
  parsed=json.loads(next(x[7:]for x in run.stdout.splitlines()if x.startswith('RESULT ')));assert parsed['passed']
  results.append({'mode':mode,'seconds':time.monotonic()-start,'result':parsed,'executableSha256':digest(executable),'logSha256':digest(log)})
 assert before==inputs(),'Renderer sources changed during validation'
 a.report.parent.mkdir(parents=True,exist_ok=True)
 a.report.write_text(json.dumps({'passed':True,'sourceSha256':before,'runs':results,
  'scope':'Real production GLES3 on Mesa software driver, exact indexed/palette CPU oracle. Covers clipping, transparency, remaps, cloak, shadows, fog and fallback, ordered batching, cache eviction, EUD invalidation, HD transition, release and fresh EGL context. No physical Android FPS or battery result.'},indent=2)+'\n')
 print(a.report)
if __name__=='__main__':main()
