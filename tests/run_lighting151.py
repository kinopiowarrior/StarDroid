#!/usr/bin/env python3
"""Asset-free real GLES lighting regression and CPU light-preparation benchmark.

Optional --baseline-source compares with a previous source ZIP. Software Mesa
checks output and upload traffic; it is not evidence of Android GPU frame rate.
"""
import argparse,hashlib,json,os,shutil,statistics,subprocess,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--ndk',type=Path,required=True);p.add_argument('--baseline-source',type=Path)
 p.add_argument('--work',type=Path,default=ROOT/'build-native/lighting151')
 p.add_argument('--report',type=Path,default=ROOT/'validation/lighting151.json')
 p.add_argument('--sanitize',action='store_true');a=p.parse_args();a.work=a.work.resolve();a.work.mkdir(parents=True,exist_ok=True)
 inc=a.work/'include';inc.mkdir(exist_ok=True)
 for d in ('EGL','GLES2','GLES3','KHR'):shutil.copytree(a.ndk/'toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include'/d,inc/d,dirs_exist_ok=True)
 env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1',ASAN_OPTIONS='detect_leaks=0:halt_on_error=1',UBSAN_OPTIONS='halt_on_error=1')
 current=[ROOT/'native/gpu_renderer.cpp',ROOT/'native/gpu_renderer.h',*sorted((ROOT/'native/remastered').glob('*.h')),
          ROOT/'tests/native_gpu132.cpp',ROOT/'tests/gpu132_egl.h',ROOT/'tests/native_lighting151.cpp',ROOT/'tests/native_light_geometry151.cpp',Path(__file__).resolve()]
 hashes={str(x.relative_to(ROOT)):sha(x)for x in current}
 def run(cmd):
  proc=subprocess.run(list(map(str,cmd)),cwd=ROOT,env=env,text=True,capture_output=True)
  if proc.returncode:raise RuntimeError(proc.stderr[-6000:]+proc.stdout[-2000:])
  return proc.stdout
 def result(log):return json.loads(next(x[7:]for x in log.splitlines()if x.startswith('RESULT ')))
 def gpu(name,source,sanitize=False):
  binary=a.work/name;output=a.work/(name+'.rgba');log=a.work/(name+'.log')
  flags=['-O1','-fno-omit-frame-pointer','-fsanitize=address,undefined']if sanitize else ['-O2']
  run(['g++','-std=c++17','-g0','-DUSE_OZONE',*flags,'-I'+str(inc),'-I'+str(ROOT/'native'),
       ROOT/'tests/native_lighting151.cpp',source,'-l:libGL.so.1','-l:libEGL.so.1','-o',binary])
  text=run([binary,output]);log.write_text(text);r=result(text);assert r['passed'];r.update(pixelSha256=sha(output),logSha256=sha(log));return r
 def geometry(name,header=None):
  binary=a.work/name;flags=['-I'+str(ROOT/'native/remastered')]
  if header:flags+=['-DLIGHTING_HEADER="'+str(header)+'"']
  run(['g++','-std=c++17','-O2',*flags,ROOT/'tests/native_light_geometry151.cpp','-o',binary])
  runs=[result(run([binary]))for _ in range(5)];r=runs[0];r['add192000LightsMs']=statistics.median(x['add192000LightsMs']for x in runs);r['timingSamplesMs']=[x['add192000LightsMs']for x in runs];return r
 report={'passed':True,'sourceSha256':hashes,'gpu':gpu('gpu',ROOT/'native/gpu_renderer.cpp'),'cpu':geometry('geometry'),
         'scope':'Synthetic real production GLES3 rendering on Mesa software driver and CPU light preparation. Exact baseline/candidate framebuffer comparison; CPU/GPU material-light tolerance <=3. No proprietary game assets, phone FPS, power, thermal, or Android device claims.'}
 if a.sanitize:
  report['sanitizedGpu']=gpu('gpu-sanitized',ROOT/'native/gpu_renderer.cpp',True)
  assert report['sanitizedGpu']['pixelSha256']==report['gpu']['pixelSha256']
 if a.baseline_source:
  base=a.work/'baseline';base.mkdir(exist_ok=True)
  with zipfile.ZipFile(a.baseline_source)as z:
   for suffix in ('native/gpu_renderer.cpp','native/remastered/lighting.h'):
    names=[n for n in z.namelist()if n.endswith('/'+suffix)or n==suffix];assert len(names)==1
    (base/Path(suffix).name).write_bytes(z.read(names[0]))
  report['baselineSourceZipSha256']=sha(a.baseline_source)
  report['baselineGpu']=gpu('gpu-baseline',base/'gpu_renderer.cpp');report['baselineCpu']=geometry('geometry-baseline',base/'lighting.h')
  assert report['baselineGpu']['pixelSha256']==report['gpu']['pixelSha256'],'Framebuffer output changed'
  assert report['baselineCpu']['shadeDigest']==report['cpu']['shadeDigest'],'CPU lighting output changed'
  report['identicalFrameUploadReductionPercent']=100*(1-report['gpu']['identicalTwoLightDrawBytes']/report['baselineGpu']['identicalTwoLightDrawBytes'])
  report['cpuLightPreparationSpeedup']=report['baselineCpu']['add192000LightsMs']/report['cpu']['add192000LightsMs']
 assert hashes=={str(x.relative_to(ROOT)):sha(x)for x in current},'Source changed during tests'
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps({k:v for k,v in report.items()if k not in ('sourceSha256','scope')},indent=2));print(a.report)
if __name__=='__main__':main()
