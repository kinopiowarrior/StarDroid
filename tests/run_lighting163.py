#!/usr/bin/env python3
"""Production GLES lighting experiment: exact OFF and isolated ON work/quality checks."""
from pathlib import Path
import argparse,fcntl,hashlib,json,os,shutil,subprocess,zipfile
ROOT=Path(__file__).resolve().parents[1]
BASE='e2c476355f9c1fe1b251eea6832196f51f79008620d6b13d0a96220e10b4b9f8'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--baseline',type=Path,default=ROOT.parent/'deliverables-1.8.20/StarDroid-1.8.20-source.zip');ap.add_argument('--work',type=Path,default=ROOT/'build-native/lighting163');a=ap.parse_args();a.work=a.work.resolve();a.work.mkdir(parents=True,exist_ok=True);assert sha(a.baseline)==BASE
 files=[ROOT/'native/gpu_renderer.cpp',ROOT/'native/gpu_renderer.h',ROOT/'native/diagnostics159.h',*sorted((ROOT/'native/remastered').glob('*.h')),*[ROOT/'tests'/n for n in ['native_gpu132.cpp','gpu132_egl.h','native_lighting163.cpp']],Path(__file__).resolve()]
 binding=lambda:{str(p.relative_to(ROOT)):sha(p)for p in files};before=binding();results={}
 inc=a.work/'include';ndk=ROOT/'.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include'
 for n in ('EGL','GLES2','GLES3','KHR'):shutil.copytree(ndk/n,inc/n,dirs_exist_ok=True)
 with zipfile.ZipFile(a.baseline)as z:
  for variant in ('baseline','candidate','unsupported','budget'):
   stage=a.work/variant;stage.mkdir(parents=True,exist_ok=True)
   for p in files:
    rel=p.relative_to(ROOT);dest=stage/rel;dest.parent.mkdir(parents=True,exist_ok=True);key='StarDroid-1.8.20/'+str(rel)
    if variant=='baseline'and str(rel).startswith('native/'):
     if key not in z.namelist():continue
     dest.write_bytes(z.read(key))
    else:shutil.copyfile(p,dest)
   retained=stage/'tests/native_gpu132.cpp';s=retained.read_text();needle='need(cpu.size()==actual.size(),name+": mismatched output size");';assert s.count(needle)==1
   s=s.replace(needle,needle+'if(const char* path=std::getenv("LIGHTING163_CAPTURES")){std::ofstream o(std::string(path)+"/case-"+name+".rgba",std::ios::binary);o.write(reinterpret_cast<const char*>(actual.data()),actual.size());}')
   retained.write_text('#include <cstdlib>\n#include <fstream>\n'+s)
   if variant=='unsupported':
    renderer=stage/'native/gpu_renderer.cpp';s=renderer.read_text().replace('glCheckFramebufferStatus(', 'rejectHalfFloat163(').replace('glTexImage2D(', 'trackHalfFloat163(')
    prefix='''#include <GLES3/gl3.h>
#include <unordered_set>
static std::unordered_set<GLuint> halfFloatTargets163;
static void trackHalfFloat163(GLenum target,GLint level,GLint internal,GLsizei width,GLsizei height,GLint border,GLenum format,GLenum type,const void* data){GLint tex=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&tex);if(internal==GL_RGBA16F||internal==GL_RGB16F)halfFloatTargets163.insert(GLuint(tex));else halfFloatTargets163.erase(GLuint(tex));glTexImage2D(target,level,internal,width,height,border,format,type,data);}
static GLenum rejectHalfFloat163(GLenum target){
 GLint kind=0;glGetFramebufferAttachmentParameteriv(target,GL_COLOR_ATTACHMENT0,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,&kind);
 if(kind==GL_TEXTURE){GLint texture=0;glGetFramebufferAttachmentParameteriv(target,GL_COLOR_ATTACHMENT0,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&texture);if(halfFloatTargets163.count(GLuint(texture)))return GL_FRAMEBUFFER_UNSUPPORTED;}
 return glCheckFramebufferStatus(target);
}
'''
    renderer.write_text(prefix+s)
   if variant=='budget':
    renderer=stage/'native/gpu_renderer.cpp';s=renderer.read_text();needle='const size_t budget=std::min<size_t>(16u<<20,cacheLimit()/16);';assert s.count(needle)==1;renderer.write_text(s.replace(needle,'const size_t budget=0; // Test-only bounded-allocation denial'))
   exe=stage/'probe';command=['g++','-std=c++17','-O2','-g0','-pthread','-DUSE_OZONE','-I'+str(inc),*(['-DLIGHTING163_BASELINE']if variant=='baseline'else[]),str(stage/'tests/native_lighting163.cpp'),str(stage/'native/gpu_renderer.cpp'),'-l:libGL.so.1','-l:libEGL.so.1','-o',str(exe)]
   with open('/tmp/stardroid-compile163.lock','w')as lock,(stage/'compile.log').open('w')as log:
    fcntl.flock(lock,fcntl.LOCK_EX);subprocess.run(command,stdout=log,stderr=subprocess.STDOUT,cwd=ROOT,check=True)
   captures=stage/'captures';captures.mkdir(exist_ok=True)
   for p in captures.glob('*.rgba'):p.unlink()
   run=subprocess.run([exe],capture_output=True,text=True,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1',LIGHTING163_CAPTURES=str(captures),**({'LIGHTING163_UNSUPPORTED':'1'}if variant in ('unsupported','budget')else{})),cwd=ROOT,timeout=240)
   (stage/'run.log').write_text(run.stdout+run.stderr)
   if run.returncode:raise RuntimeError(variant+' failed:\n'+run.stdout[-4000:]+run.stderr[-3000:])
   records=lambda prefix:[json.loads(line[len(prefix):])for line in run.stdout.splitlines()if line.startswith(prefix)]
   result=records('RESULT ')[0];assert result['passed'];raster={p.name:sha(p)for p in captures.glob('*.rgba')}
   results[variant]={'passed':True,'result':result,'work':records('WORK '),'quality':records('QUALITY '),'cache':records('CACHE '),'benchmarks':records('BENCH '),'capturesSha256':raster,'binarySha256':sha(exe),'logSha256':sha(stage/'run.log'),'compilerCommand':command}
   print(variant,result,flush=True)
 base=results['baseline']['capturesSha256'];candidate=results['candidate']['capturesSha256'];fallback=results['unsupported']['capturesSha256'];budget=results['budget']['capturesSha256']
 assert all(candidate[k]==v for k,v in base.items()),'Lighting OFF differs from delivered162'
 assert all(fallback[k]==v for k,v in base.items()),'Unsupported-context default differs from delivered162'
 assert fallback['light-field.rgba']==fallback['light-original.rgba'],'Unsupported field did not restore exact original lighting'
 assert all(budget[k]==v for k,v in base.items()),'Budget-denied default differs from delivered162'
 assert budget['light-field.rgba']==budget['light-original.rgba'],'Budget-denied field did not restore exact original lighting'
 work=results['candidate']['work'][0];assert work['fieldPasses']>0 and work['fieldSamples']>0 and work['fieldBytes']>0,'Experiment did not execute GPU field'
 assert work['fieldLightEvaluations']*16<work['baseLightEvaluations'],'Lighting field did not reduce theoretical per-fragment loop work by16x'
 assert work['worldDensity']==2,'Lighting test changed world resolution'
 assert before==binding(),'Production sources changed during verification'
 report={'build':163,'passed':True,'sourceSha256':before,'baselineSourceSha256':BASE,'baselinePixelCases':len(base),'defaultExact':True,'unsupportedFallbackExact':True,'budgetFallbackExact':True,'cacheReuseVerified':True,'workReduced':True,'results':results,'physicalAndroidTested':False,'limitations':['Real Mesa software GLES, not Android phone FPS.','Dynamic light field is an explicit approximation; material sun lighting and world/HUD resolution stay full.','Loop-work comparison is a deterministic workload count, not a measured wall-clock speedup.']}
 target=ROOT/'validation/lighting163.json';target.write_text(json.dumps(report,indent=2)+'\n');print(target)
if __name__=='__main__':main()
