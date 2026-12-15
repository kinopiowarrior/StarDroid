#!/usr/bin/env python3
"""Refresh inherited full-engine GLES pixel, command, cloak, and simulation regression."""
import argparse, hashlib, json, os, shlex, subprocess, time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(p):
 h=hashlib.sha256()
 with p.open('rb') as f:
  for b in iter(lambda:f.read(4*1024*1024),b''):h.update(b)
 return h.hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['include','pack','data','work','report']:p.add_argument('--'+n,type=Path,required=True)
 a=p.parse_args();a.work.mkdir(parents=True,exist_ok=True)
 cxx=os.environ.get('CXX','g++');flags=['-std=c++17','-O0','-g0','-rdynamic','-pthread','-DUSE_OZONE','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-I'+str(a.include.resolve()),*['-I'+str(ROOT/'native-engine'/d)for d in ['','ui','web']]]
 units=[ROOT/x for x in ['tests/native_gpu_engine132.cpp','native/generated/wasm_backend.cpp','native/gpu_renderer.cpp']]
 dependencies={Path(__file__).resolve(),ROOT/'vendor/libsmacker/smacker.c'}
 raw=subprocess.check_output([cxx,*flags,'-MM','-MT','deps',*units],text=True,cwd=ROOT)
 for line in raw.replace('\\\n',' ').splitlines():
  for s in shlex.split(line.partition(':')[2]):dependencies.add((ROOT/s).resolve())
 def binding():
  local={};external={}
  for f in sorted(dependencies):
   (local if f.is_relative_to(ROOT)else external)[str(f.relative_to(ROOT))if f.is_relative_to(ROOT)else str(f)]=sha(f)
  return {'sourceSha256':local,'externalHeaderSha256':external}
 def inputs():return {**{str(f.relative_to(a.pack)):sha(f)for f in sorted(a.pack.rglob('*'))if f.is_file()},**{'classic/'+f.name:sha(f)for f in sorted(a.data.glob('*.mpq'))},'map':sha(ROOT/'app/src/main/assets/native/weave.scx')}
 before=binding();assets=inputs();smacker=a.work/'smacker.o';subprocess.run(['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',smacker],check=True)
 exe=a.work/'gpu-engine133';start=time.monotonic()
 cmd=[cxx,*flags,*units,smacker,'-l:libGL.so.1','-l:libEGL.so.1','-o',exe];build=subprocess.run(cmd,cwd=ROOT,text=True,capture_output=True);(a.work/'compile.log').write_text(build.stdout+build.stderr)
 if build.returncode:raise RuntimeError(build.stderr[-7000:])
 compile_seconds=time.monotonic()-start;start=time.monotonic();run=subprocess.run([exe,a.data.resolve(),a.pack.resolve(),ROOT/'app/src/main/assets/native/weave.scx'],cwd=ROOT,text=True,capture_output=True,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'),timeout=1200);log=a.work/'run.log';log.write_text(run.stdout+run.stderr);print(run.stdout,flush=True)
 if run.returncode:raise RuntimeError(str(run.returncode)+' '+run.stderr[-6000:])
 result=json.loads(next(s[7:]for s in run.stdout.splitlines()if s.startswith('RESULT ')));assert result['passed'];cases=[s for s in run.stdout.splitlines()if s.startswith(('PIXELS ','EFFECT_INK ','PASS '))]
 assert before==binding(),'Source changed during full-engine validation';assert assets==inputs(),'Inputs changed during validation'
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps({'passed':True,**before,'assetSha256':assets,'assetsVerifiedBeforeAndAfter':True,'result':result,'cases':cases,'compileSeconds':compile_seconds,'runSeconds':time.monotonic()-start,'executableSha256':sha(exe),'logSha256':sha(log),'scope':'Inherited actual full-engine GPU raster regression on real software Mesa GLES: Classic exact, HD material bounded tolerance, positive cloak/warp effects, owned stealth visibility/box input, fog, EUD, widescreen and zoom, exact commands and 96 simulation ticks plus final serialized world. O0 correctness only; no physical phone performance or Android lifecycle claim.'},indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
