#!/usr/bin/env python3
"""Test real native/GLES cache snapshots without GL context or simulation effects."""
import argparse,hashlib,json,os,shlex,subprocess,time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(p):
 h=hashlib.sha256()
 with p.open('rb') as f:
  for b in iter(lambda:f.read(4*1024*1024),b''):h.update(b)
 return h.hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for key in ['include','pack','data','work','report']:p.add_argument('--'+key,required=True,type=Path)
 a=p.parse_args();a.work.mkdir(parents=True,exist_ok=True)
 cxx=os.environ.get('CXX','g++');flags=['-std=c++17','-O0','-g0','-pthread','-DUSE_OZONE','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-I'+str(a.include.resolve()),*['-I'+str(ROOT/'native-engine'/s)for s in ['','ui','web']]]
 units=[ROOT/x for x in ['tests/native_cache_diagnostics136.cpp','native/generated/wasm_backend.cpp','native/gpu_renderer.cpp']]
 dependencies={Path(__file__).resolve(),ROOT/'vendor/libsmacker/smacker.c'}
 raw=subprocess.check_output([cxx,*flags,'-MM','-MT','deps',*units],text=True,cwd=ROOT)
 for line in raw.replace('\\\n',' ').splitlines():
  for name in shlex.split(line.partition(':')[2]):dependencies.add((ROOT/name).resolve())
 def binding():
  local={};external={}
  for f in sorted(dependencies):(local if f.is_relative_to(ROOT)else external)[str(f.relative_to(ROOT))if f.is_relative_to(ROOT)else str(f)]=sha(f)
  return dict(sourceSha256=local,externalHeaderSha256=external)
 before=binding();assets={**{'classic/'+f.name:sha(f)for f in sorted(a.data.glob('*.mpq'))},**{str(f.relative_to(a.pack)):sha(f)for f in sorted(a.pack.rglob('*'))if f.is_file()},'map':sha(ROOT/'app/src/main/assets/native/weave.scx')}
 smacker=a.work/'smacker.o';subprocess.run(['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',smacker],check=True)
 exe=a.work/'cache-diagnostics136';start=time.monotonic();cmd=[cxx,*flags,*units,smacker,'-l:libGL.so.1','-l:libEGL.so.1','-o',exe]
 build=subprocess.run(cmd,cwd=ROOT,text=True,capture_output=True);(a.work/'compile.log').write_text(build.stdout+build.stderr)
 if build.returncode:raise RuntimeError(build.stderr[-7000:])
 run=subprocess.run([exe,a.data.resolve(),a.pack.resolve(),ROOT/'app/src/main/assets/native/weave.scx'],cwd=ROOT,text=True,capture_output=True,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'),timeout=300)
 log=a.work/'run.log';log.write_text(run.stdout+run.stderr);print(run.stdout,flush=True)
 if run.returncode:raise RuntimeError(str(run.returncode)+' '+run.stderr[-7000:])
 result=json.loads(next(line[7:]for line in run.stdout.splitlines()if line.startswith('RESULT ')));assert result['passed'];assert before==binding(),'Source changed during test'
 a.report.write_text(json.dumps(dict(passed=True,testedBuild=136,**before,assetSha256=assets,result=result,executableSha256=sha(exe),logSha256=sha(log),seconds=time.monotonic()-start,scope='Actual production native cache snapshot against live sprite/terrain/compositor/GLES ownership counters. Standard/Expanded population, hits, trim, reload and Classic release. Sampling works with no current EGL context and preserves world, save, frame, commands and GPU draw/upload/readback counters. Mesa software GLES and host engine, not physical Android memory or timing.'),indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
