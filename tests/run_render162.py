#!/usr/bin/env python3
"""Source-bound GLES comparison: shipped161, testOFF, testON, adaptive quality."""
from pathlib import Path
import argparse,hashlib,importlib.util,json,os,shutil,subprocess,time,zipfile
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--baseline',type=Path,required=True);ap.add_argument('--work',type=Path,default=ROOT/'build-native/render162/full');a=ap.parse_args();a.baseline=a.baseline.resolve();a.work=a.work.resolve();a.work.mkdir(parents=True,exist_ok=True)
 assert sha(a.baseline)=='2270e524a6538cf100e74ee63e8cd13f76297e9bb4f54d281b6eabd65502d401','Wrong baseline source'
 files=[ROOT/'native/gpu_renderer.cpp',ROOT/'native/gpu_renderer.h',ROOT/'native/diagnostics159.h',*sorted((ROOT/'native/remastered').glob('*.h')),*[ROOT/'tests'/n for n in ['native_gpu132.cpp','gpu132_egl.h','native_render162.cpp','native_render_adaptive162.h','run_zoom_diagnosis157.py']],Path(__file__).resolve()]
 binding=lambda:{str(p.relative_to(ROOT)):sha(p)for p in files};before=binding()
 inc=a.work/'include';ndk=ROOT/'.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include'
 for n in ('EGL','GLES2','GLES3','KHR'):shutil.copytree(ndk/n,inc/n,dirs_exist_ok=True)
 spec=importlib.util.spec_from_file_location('fixture162',ROOT/'tests/run_zoom_diagnosis157.py');f=importlib.util.module_from_spec(spec);spec.loader.exec_module(f)
 pack=a.work/'synthetic';f.fixtures(pack);(pack/'hd2/tileset/platform.dds.vr4').write_bytes(f.grp([(64,f.dds(64,0,0)),(64,f.dds(64,255,0x3186)),(64,f.dds(64,128,0x764f))]));(pack/'hd2/tileset/platform.dds.grp').write_bytes(f.grp([(64,f.dds(64,0,0))for _ in range(37)]))
 results={};baselineZip=zipfile.ZipFile(a.baseline)
 for variant in ('baseline','candidate'):
  stage=a.work/variant;stage.mkdir(parents=True,exist_ok=True)
  for p in files:
   rel=p.relative_to(ROOT);dest=stage/rel;dest.parent.mkdir(parents=True,exist_ok=True)
   key='StarDroid-1.8.19/'+str(rel)
   if variant=='baseline'and str(rel).startswith('native/'):
    if key not in baselineZip.namelist():continue
    dest.write_bytes(baselineZip.read(key))
   else:shutil.copyfile(p,dest)
  renderer=stage/'native/gpu_renderer.cpp';s=renderer.read_text().replace('glCopyTexSubImage2D(','countedCopy160(')
  renderer.write_text('#include <GLES3/gl3.h>\n#include <cstdint>\nuint64_t copies160=0,copyPixels160=0;\nstatic void countedCopy160(GLenum t,GLint l,GLint xo,GLint yo,GLint x,GLint y,GLsizei w,GLsizei h){++copies160;copyPixels160+=uint64_t(w)*h;glCopyTexSubImage2D(t,l,xo,yo,x,y,w,h);}\n'+s)
  retained=stage/'tests/native_gpu132.cpp';s=retained.read_text();old='need(cpu.size()==actual.size(),name+": mismatched output size");';assert s.count(old)==1
  s=s.replace(old,old+'if(const char* path=std::getenv("RENDER162_CAPTURES")){std::ofstream o(std::string(path)+"/case-"+std::to_string(cases)+".rgba",std::ios::binary);o.write(reinterpret_cast<const char*>(actual.data()),actual.size());}')
  retained.write_text('#include <fstream>\n#include <cstdlib>\n'+s)
  exe=stage/'probe';command=['g++','-std=c++17','-O2','-g0','-pthread','-DUSE_OZONE','-I'+str(inc),*(['-DRENDER_BASELINE162']if variant=='baseline'else[]),str(stage/'tests/native_render162.cpp'),str(renderer),'-l:libGL.so.1','-l:libEGL.so.1','-o',str(exe)]
  with(stage/'compile.log').open('w')as log:subprocess.run(command,stdout=log,stderr=subprocess.STDOUT,cwd=ROOT,check=True)
  for enabled in ([False]if variant=='baseline'else[False,True]):
   key=variant+('-on'if enabled else'-off');out=a.work/key;out.mkdir(exist_ok=True);captures=out/'captures';captures.mkdir(exist_ok=True)
   for p in captures.glob('case-*.rgba'):p.unlink()
   env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1',RENDER162_CAPTURES=str(captures));env.pop('RENDER162_ON',None)
   if enabled:env['RENDER162_ON']='1'
   start=time.monotonic();r=subprocess.run([exe,pack],capture_output=True,text=True,env=env,cwd=ROOT,timeout=900);(out/'run.log').write_text(r.stdout+r.stderr)
   if r.returncode:raise RuntimeError(key+' failed:\n'+r.stdout[-2500:]+r.stderr[-3000:])
   records=lambda p:[json.loads(line[len(p):])for line in r.stdout.splitlines()if line.startswith(p)]
   result=records('RESULT ')[0];assert result['passed'];raster={p.name:sha(p)for p in captures.glob('case-*.rgba')};assert len(raster)==result['cases']
   results[key]={'passed':True,'result':result,'benchmarks':records('BENCH '),'adaptive':records('ADAPTIVE '),'capturesSha256':raster,'binarySha256':sha(exe),'logSha256':sha(out/'run.log'),'seconds':time.monotonic()-start,'compilerCommand':command}
   print(key,result,flush=True)
 base=results['baseline-off']['capturesSha256'];off=results['candidate-off']['capturesSha256'];on=results['candidate-on']['capturesSha256']
 assert all(off[k]==v for k,v in base.items()),'Default renderer differs from shipped161'
 assert all(on[k]==v for k,v in base.items()),'Full-resolution experiment changed pixels'
 assert before==binding(),'Production sources changed during run'
 report={'build':162,'passed':True,'sourceSha256':before,'baselineSourceSha256':sha(a.baseline),'results':results,'baselinePixelCases':len(base),'defaultExact':True,'fullResolutionExact':True,'physicalAndroidTested':False,'limits':['Real Mesa software GLES; no phone FPS or imported retailHD texture benchmark.','Full-resolution off/on raster equivalence is required. Adaptive1x is an explicit nearest-sample quality tradeoff tested separately.','Renderer-only feature; no simulation rules changed. Fullmission and terrain-mask proofs are separate reports.']}
 target=ROOT/'validation/render-optimizations162.json';target.write_text(json.dumps(report,indent=2)+'\n');print(target)
if __name__=='__main__':main()
