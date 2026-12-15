#!/usr/bin/env python3
"""Positive actual-image ink and opaque-elision guard oracle on real Mesa GLES."""
import argparse,json,os,shlex,shutil,subprocess
from pathlib import Path
from run_gpu132 import sha
ROOT=Path(__file__).resolve().parents[1]
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['work','report','ndk','pack']:p.add_argument('--'+n,type=Path,required=True)
 a=p.parse_args();a.work.mkdir(parents=True,exist_ok=True);inc=a.work/'include'
 for d in ['EGL','GLES2','GLES3','KHR']:shutil.copytree(a.ndk/'toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include'/d,inc/d,dirs_exist_ok=True)
 flags=['-std=c++17','-DUSE_OZONE','-I'+str(inc)];units=[ROOT/'tests/native_gpu_asset_coverage132.cpp',ROOT/'native/gpu_renderer.cpp'];deps={Path(__file__).resolve(),ROOT/'tests/run_gpu132.py'}
 raw=subprocess.check_output(['g++',*flags,'-MM','-MT','deps',*units],text=True,cwd=ROOT)
 for line in raw.replace('\\\n',' ').splitlines():
  for n in shlex.split(line.partition(':')[2]):
   f=(ROOT/n).resolve()
   if f.is_relative_to(ROOT):deps.add(f)
 def binding():return {str(f.relative_to(ROOT)):sha(f)for f in sorted(deps)}
 def assets():return {str(f.relative_to(a.pack)):sha(f)for f in a.pack.rglob('*')if f.is_file()}
 before=binding();inputs=assets();runs=[]
 for mode,opt in [('optimized',['-O2']),('asan-ubsan',['-O1','-g0','-fno-omit-frame-pointer','-fsanitize=address,undefined'])]:
  exe=a.work/mode;subprocess.run(['g++',*flags,*opt,*units,'-l:libGL.so.1','-l:libEGL.so.1','-o',exe],check=True,cwd=ROOT);r=subprocess.run([exe,a.pack.resolve()],cwd=ROOT,text=True,capture_output=True,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1',ASAN_OPTIONS='detect_leaks=0:halt_on_error=1',UBSAN_OPTIONS='halt_on_error=1'));(a.work/(mode+'.log')).write_text(r.stdout+r.stderr);print(r.stdout,flush=True);assert r.returncode==0,r.stderr;result=json.loads(next(x[7:]for x in r.stdout.splitlines()if x.startswith('RESULT ')));assert result['passed'];runs.append({'mode':mode,'result':result,'executableSha256':sha(exe)})
 assert before==binding(),'Source changed during validation';assert inputs==assets(),'Asset changed during validation';a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps({'passed':True,'sourceSha256':before,'assetSha256':inputs,'assetsVerifiedBeforeAndAfter':True,'runs':runs},indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
