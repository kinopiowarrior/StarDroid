#!/usr/bin/env python3
"""Run production GLES shaders/composition on Mesa; optionally run full native game."""
import argparse,hashlib,json,os,shlex,shutil,subprocess,time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(p):
 h=hashlib.sha256()
 with p.open('rb') as f:
  for chunk in iter(lambda:f.read(4*1024*1024),b''):h.update(chunk)
 return h.hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['work','report','ndk','pack']:p.add_argument('--'+name,type=Path,required=True)
 p.add_argument('--data',type=Path);p.add_argument('--engine',action='store_true');p.add_argument('--sanitize',action='store_true');p.add_argument('--run-only',action='store_true');a=p.parse_args()
 a.work=a.work.resolve();a.work.mkdir(parents=True,exist_ok=True);inc=a.work/'include';inc.mkdir(exist_ok=True)
 for directory in ['EGL','GLES2','GLES3','KHR']:shutil.copytree(a.ndk/'toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include'/directory,inc/directory,dirs_exist_ok=True)
 compiler=os.environ.get('CXX','g++');base=['-std=c++17','-g0','-pthread','-DUSE_OZONE','-I'+str(inc)];link=['-l:libGL.so.1','-l:libEGL.so.1']
 suites=[('raster','tests/native_gpu132.cpp',['native/gpu_renderer.cpp'],[str(a.pack.resolve())]),('composition','tests/native_gpu_composition132.cpp',[],[]),('elision','tests/native_gpu_elision132.cpp',['native/gpu_renderer.cpp'],[])]
 if a.engine:
  if not a.data:p.error('--engine requires --data')
  suites.append(('engine','tests/native_gpu_engine132.cpp',['native/generated/wasm_backend.cpp','native/gpu_renderer.cpp'],[str(a.data.resolve()),str(a.pack.resolve()),str(ROOT/'app/src/main/assets/native/weave.scx')]))
 dependencies={Path(__file__).resolve()};specs=[]
 if a.engine:dependencies.add(ROOT/'vendor/libsmacker/smacker.c')
 for name,unit,extra,args in suites:
  flags=base+(['-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d)for d in ['','ui','web']]]if name=='engine'else[])
  units=[ROOT/unit,*[ROOT/x for x in extra]]
  text=subprocess.check_output([compiler,*flags,'-MM','-MT','gpu-deps',*units],text=True,cwd=ROOT)
  for line in text.replace('\\\n',' ').splitlines():
   for path in shlex.split(line.partition(':')[2]):
    path=(ROOT/path).resolve()
    if path.is_relative_to(ROOT):dependencies.add(path)
  specs.append((name,flags,units,args))
 def binding():return {str(f.relative_to(ROOT)):sha(f)for f in sorted(dependencies)}
 def input_binding():
  inputs={str(f.relative_to(a.pack)):sha(f)for f in a.pack.rglob('*')if f.is_file()}
  if a.engine:inputs.update({'classic/'+f.name:sha(f)for f in a.data.glob('*.mpq')});inputs['map']=sha(ROOT/'app/src/main/assets/native/weave.scx')
  return inputs
 before=binding();inputs=input_binding();runs=[];env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1',ASAN_OPTIONS='detect_leaks=0:halt_on_error=1',UBSAN_OPTIONS='halt_on_error=1')
 for name,flags,units,args in specs:
  for mode in (['optimized','asan-ubsan']if a.sanitize and name!='engine'else['optimized']):
   out=a.work/(name+'-'+mode);exe=out.with_suffix('.bin');meta=out.with_suffix('.build.json');log=out.with_suffix('.log')
   # Full engine O0 is correctness only. Software Mesa is never phone timing.
   opt=['-O0']if name=='engine'else['-O2']
   if mode=='asan-ubsan':opt=['-O1','-fno-omit-frame-pointer','-fsanitize=address,undefined']
   if not a.run_only:
    objects=[]
    if name=='engine':
     smacker=a.work/'smacker.o';subprocess.run(['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',smacker],check=True);objects.append(smacker)
    command=[compiler,*flags,*opt,*units,*objects,*link,'-o',exe];start=time.monotonic();built=subprocess.run(command,capture_output=True,text=True,cwd=ROOT);out.with_suffix('.compile.log').write_text(built.stdout+built.stderr)
    if built.returncode:raise RuntimeError(built.stderr[-6000:])
    meta.write_text(json.dumps({'sourceSha256':before,'executableSha256':sha(exe),'compileSeconds':time.monotonic()-start,'command':[str(x)for x in command]},indent=2)+'\n')
   else:
    built=json.loads(meta.read_text());compiled_before={k:v for k,v in built['sourceSha256'].items()if k!='tests/run_gpu132.py'};compiled_now={k:v for k,v in before.items()if k!='tests/run_gpu132.py'};assert compiled_before==compiled_now,'C++ source changed since compiled executable';assert built['executableSha256']==sha(exe),'Executable changed'
   start=time.monotonic();result=subprocess.run([exe,*args],cwd=ROOT,capture_output=True,text=True,env=env,timeout=1200);log.write_text(result.stdout+result.stderr)
   for line in result.stdout.splitlines():
    if line.startswith(('CASE ','PIXELS ')):print(line,flush=True)
   if result.returncode:raise RuntimeError(f'{name}/{mode} failed: '+result.stderr[-5000:]+result.stdout[-3000:])
   parsed=json.loads(next(line[7:]for line in result.stdout.splitlines()if line.startswith('RESULT ')));assert parsed['passed'];runs.append({'suite':name,'mode':mode,'seconds':time.monotonic()-start,'result':parsed,'logSha256':sha(log),'executableSha256':sha(exe)})
 assert before==binding(),'Source changed during GPU validation; rerun final revision'
 assert inputs==input_binding(),'Assets changed during GPU validation'
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps({'passed':True,'sourceSha256':before,'assetSha256':inputs,'assetsVerifiedBeforeAndAfter':True,'runs':runs,'scope':'Production GLES3 shaders and native command submission on real EGL Mesa software rasterizer. Exact no-light effect/indexed/fog/ownership CPU oracle; bounded floating material lighting delta reported per case. Production display shaders include actual EGLImage external OES texture, premultiplied alpha, crop/guard rows, matrices, widescreen and smooth filtering. Nearest sampling accepts either complete neighboring texel only at mathematically exact texel-boundary ties. Android SurfaceTexture/BufferQueue lifecycle and physical phone GPU performance are not claimed.'},indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
