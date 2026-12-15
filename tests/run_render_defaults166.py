#!/usr/bin/env python3
"""Real GLES automatic-default regression against exact165 both-switches-on.
Fault injection touches staged copies only; fixtures and production are hashed.
"""
from pathlib import Path
import argparse,fcntl,hashlib,importlib.util,json,os,shutil,subprocess,zipfile
ROOT=Path(__file__).resolve().parents[1]
BASE='1fe62fc7e1fcbf7d9fa071c3e64452a06d6a5231780305cb4eb77f575acb763d'
def module(name,path):
 s=importlib.util.spec_from_file_location(name,path);m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m
old=module('render165fixtures',ROOT/'tests/run_render165.py')
star=module('stars157fixtures',ROOT/'tests/run_zoom_diagnosis157.py')
sha=old.sha
HELPERS=['native_gpu132.cpp','gpu132_egl.h','native_render165.cpp','render165_extra.h','render165_fog.h','render165_underlay.h','native_render_defaults166.cpp']
def once(s,needle,replacement):
 assert s.count(needle)==1,(needle,s.count(needle));return s.replace(needle,replacement)
def stage_harness(stage):
 # Retained fixture renderers gain the actual automatic call at the same
 # frame boundary, while all their scene generation and draw order stay fixed.
 for name in ('native_render165.cpp','render165_extra.h'):
  p=stage/'tests'/name;s=p.read_text();needle='hd::enhanced_effects.store(s.effects);gpu::set_lighting_test163(s.field);gpu::set_optimization_test(s.adaptive,s.adaptive?.5f:1.f);'
  s=once(s,needle,'hd::enhanced_effects.store(s.effects);automatic166(s.adaptive?.5f:1.f,s.effects);')
  if name=='native_render165.cpp':s=once(s,'int main(int argc,char**argv)','int retained_render165_main(int argc,char**argv)')
  p.write_text(s)
 p=stage/'tests/render165_underlay.h';s=p.read_text();s=once(s,'gpu::set_optimization_test(false,1.f);gpu::set_lighting_test163(false);hd::enhanced_effects.store(true);Frame','automatic166(underlayZoom166,true);hd::enhanced_effects.store(true);Frame');p.write_text(s)
 p=stage/'tests/render165_fog.h';s=p.read_text();s=once(s,'gpu::set_lighting_test163(false);gpu::set_optimization_test(s.adaptive,s.adaptive?.5f:1.f);','automatic166(s.adaptive?.5f:1.f,true);');p.write_text(s)
 # Record retained CPU/GPU regression outputs independently of comparison.
 p=stage/'tests/native_gpu132.cpp';s=p.read_text();n='need(cpu.size()==actual.size(),name+": mismatched output size");';s=once(s,n,n+'if(const char* path=std::getenv("WATER165_CAPTURES")){std::ofstream o(std::string(path)+"/legacy-"+name+".rgba",std::ios::binary);o.write(reinterpret_cast<const char*>(actual.data()),actual.size());}');p.write_text('#include <cstdlib>\n#include <fstream>\n'+s)
 old.instrument(stage)
def fault_hooks(stage,baseline):
 p=stage/'native/gpu_renderer.cpp';s=p.read_text();prefix='#include <cstdlib>\n#include <cstring>\nstatic bool renderFault166(const char*name){const char*v=std::getenv("RENDER166_FAULT");return v&&std::strcmp(v,name)==0;}\n'
 if baseline:
  n='bool draw_stars162(const Pose& atlas,const std::vector<StarQuad162>& quads) override {';s=once(s,n,n+'if(renderFault166("star-crop"))return false;')
 else:
  n='*selected=program(source.c_str(),vertex,true,activeWater164!=nullptr,activeFoliage165!=nullptr);'
  injection='if((activeWater164&&!activeWater164->heat165&&renderFault166("water-field"))||(activeWater164&&activeWater164->heat165&&renderFault166("heat-field"))||(activeFoliage165&&renderFault166("foliage-field")))throw Error("injected optional effect shader rejection166");'
  s=once(s,n,injection+n)
  n='starProgram162=program(star_shader162,star_vertex162);';s=once(s,n,'if(renderFault166("star-shader"))throw Error("injected star shader rejection166");'+n)
  n='glGenVertexArrays(1,&starVao162);glGenBuffers(1,&starBuffer162);';s=once(s,n,n+'if(renderFault166("star-vao"))throw Error("injected star VAO allocation rejection166");')
  n='const size_t budget=std::min<size_t>(16u<<20,cacheLimit()/16);';s=once(s,n,'const size_t budget=renderFault166("field-budget")?0:std::min<size_t>(16u<<20,cacheLimit()/16);')
  n='if(!fieldSpriteProgram163){const auto source=field_sprite_shader163();';s=once(s,n,'if(renderFault166("field-shader"))throw Error("injected field shader rejection166");'+n)
  n='if(error!=GL_NO_ERROR||glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw Error("Half-float lighting target unavailable");';s=once(s,n,'if(renderFault166("field-fbo")||error!=GL_NO_ERROR||glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw Error("Half-float lighting target unavailable");')
 p.write_text(prefix+s)
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--baseline',type=Path,default=ROOT.parent/'deliverables165/StarDroid-1.8.23-source.zip');ap.add_argument('--work',type=Path,default=ROOT/'build-native/render-defaults166');a=ap.parse_args();a.work=a.work.resolve();a.work.mkdir(parents=True,exist_ok=True);assert sha(a.baseline)==BASE
 files=[ROOT/'native/runtime.cpp',ROOT/'native/gpu_renderer.cpp',ROOT/'native/gpu_renderer.h',ROOT/'native/diagnostics159.h',*sorted((ROOT/'native/remastered').glob('*.h')),*[ROOT/'tests'/n for n in HELPERS+['run_render165.py','run_water164.py','run_zoom_diagnosis157.py']],Path(__file__).resolve()]
 bindings=lambda:{str(p.relative_to(ROOT)):sha(p)for p in files};before=bindings()
 fixture=a.work/'fixtures';shutil.rmtree(fixture,ignore_errors=True);fixture.mkdir(exist_ok=True);old.fixtures(fixture);star.fixtures(fixture);fixtureHashes={str(p.relative_to(fixture)):sha(p)for p in sorted(fixture.rglob('*'))if p.is_file()}
 inc=a.work/'include';ndk=ROOT/'.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include'
 for n in ('EGL','GLES2','GLES3','KHR'):shutil.copytree(ndk/n,inc/n,dirs_exist_ok=True)
 compiled={}
 with zipfile.ZipFile(a.baseline)as z:
  for variant in ('baseline','candidate'):
   stage=a.work/variant;stage.mkdir(parents=True,exist_ok=True)
   for p in files:
    rel=p.relative_to(ROOT);dest=stage/rel;dest.parent.mkdir(parents=True,exist_ok=True)
    if str(rel).startswith('tests/')and rel.name!='native_render_defaults166.cpp'and p!=Path(__file__).resolve():assert p.read_bytes()==z.read('StarDroid-1.8.23/'+str(rel)),('historical fixture changed',rel)
    if variant=='baseline'and str(rel).startswith('native/'):dest.write_bytes(z.read('StarDroid-1.8.23/'+str(rel)))
    else:shutil.copyfile(p,dest)
   stage_harness(stage);fault_hooks(stage,variant=='baseline');exe=stage/'probe';cmd=['g++','-std=c++17','-O2','-g0','-pthread','-DUSE_OZONE','-I'+str(inc),*(['-DRENDER166_BASELINE']if variant=='baseline'else[]),str(stage/'tests/native_render_defaults166.cpp'),str(stage/'native/gpu_renderer.cpp'),'-l:libGL.so.1','-l:libEGL.so.1','-o',str(exe)]
   with open('/tmp/stardroid-compile166.lock','w')as lock,(stage/'compile.log').open('w')as log:
    fcntl.flock(lock,fcntl.LOCK_EX);subprocess.run(cmd,stdout=log,stderr=subprocess.STDOUT,cwd=ROOT,check=True)
   compiled[variant]={'binarySha256':sha(exe),'command':cmd,'stagedSourceSha256':{str(p.relative_to(stage)):sha(p)for p in sorted(stage.rglob('*'))if p.is_file()and p.suffix in('.cpp','.h')}}
 results={}
 def execute(label,variant,fault='',direct=False):
  stage=a.work/variant;captures=a.work/'runs'/label/'captures';captures.mkdir(parents=True,exist_ok=True)
  for p in captures.glob('*.rgba'):p.unlink()
  env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1',WATER165_CAPTURES=str(captures),RENDER166_FAULT=fault)
  if direct:env['RENDER166_DIRECT']='1'
  else:env.pop('RENDER166_DIRECT',None)
  with open('/tmp/stardroid-compile166.lock','w')as lock:
   fcntl.flock(lock,fcntl.LOCK_EX);r=subprocess.run([stage/'probe',fixture],capture_output=True,text=True,env=env,cwd=ROOT,timeout=600)
  log=captures.parent/'run.log';log.write_text(r.stdout+r.stderr)
  if r.returncode:raise RuntimeError(label+' failed:\n'+r.stdout[-5000:]+r.stderr[-4000:])
  records=lambda tag:[json.loads(x[len(tag)+1:])for x in r.stdout.splitlines()if x.startswith(tag+' ')]
  res={'result':records('RESULT166')[0],'work':records('WORK166'),'zoom':records('ZOOM166'),'capturesSha256':{p.name:sha(p)for p in captures.glob('*.rgba')},'logSha256':sha(log),'driver':next(x[7:]for x in r.stdout.splitlines()if x.startswith('DRIVER '))}
  assert res['result']['passed']and res['result']['automaticPolicyCalls']>20
  results[label]=res;print(label,'passed',len(res['capturesSha256']),'captures',flush=True)
 execute('baseline','baseline');execute('candidate','candidate');execute('direct-oracle','baseline','oracle',True);execute('crop-oracle','baseline','star-crop')
 faults=['water-field','heat-field','foliage-field','field-shader','field-fbo','field-budget','star-shader','star-vao']
 for fault in faults:execute(fault,'candidate',fault)
 comparisons={}
 def exact(label,name,oracle):
  aa=results[label]['capturesSha256'][name];bb=results[oracle]['capturesSha256'][name];assert aa==bb,(label,name,'differs from '+oracle)
  comparisons[label+':'+name]={'oracle':oracle,'sha256':aa,'maxChannelDelta':0}
 for name in results['baseline']['capturesSha256']:exact('candidate',name,'baseline')
 for fault in faults:
  for name in results[fault]['capturesSha256']:
   oracle='baseline'
   if fault in ('field-shader','field-fbo','field-budget')and not name.startswith('stars-'):oracle='direct-oracle'
   if fault.endswith('-field'):
    kind=fault[:-6];index={'water':0,'heat':1,'foliage':2}[kind]
    if name.startswith(kind+'-')or name=='changed-light-'+str(index)+'.rgba':oracle='direct-oracle'
   if fault.startswith('star-')and name.startswith('stars-'):oracle='crop-oracle'
   exact(fault,name,oracle)
  for row in results[fault]['work']:
   assert row['cpuWaterPixels']==row['cpuHeatPixels']==row['cpuFoliagePixels']==0,(fault,row)
   assert not(row['waterFallback']or row['heatFallback']or row['foliageFallback']),(fault,row)
  if fault.endswith('-field'):
   kind=fault[:-6];rows=[r for r in results[fault]['work']if r['name'].startswith(kind+'-')];assert all(r[kind+'FieldFallback']and r[kind+'Draws']>0 for r in rows)
   changed=next(r for r in results[fault]['work']if r['name']=='changed-light-'+str({'water':0,'heat':1,'foliage':2}[kind]));assert changed['fieldPasses']==0
  if fault.startswith('star-'):assert all(r['starFallback']and r['starBatches']==0 for r in results[fault]['work']if r['name'].startswith('stars-'))
  if fault.startswith('field-'):assert all(r['fieldFallback']and r['fieldPasses']==0 for r in results[fault]['work']if not r['name'].startswith('stars-'))
 assert results['candidate']['zoom']==results['baseline']['zoom']and len(results['candidate']['zoom'])==10
 assert any(r['batchedStars']>0 for r in results['candidate']['work'])
 assert any(r['fieldPasses']>0 for r in results['candidate']['work'])
 assert any(r['fogGridPasses']>0 for r in results['candidate']['work'])
 for row in results['candidate']['work']:
  assert row['automatic162']
  if row['name'].startswith('terrain-flags-0-')or row['name'].startswith('material-0-'):assert not row['fieldEnabled']
 work={r['name']:r for r in results['candidate']['work']};densityWork={}
 for kind in ('water','heat','foliage'):
  field=kind+'FragmentSamples';full=work[kind+'-0-11'][field];adaptive=work[kind+'-1-11'][field];assert 0<adaptive<full;densityWork[kind]={'fullDensityFragmentSamples':full,'adaptiveDensityFragmentSamples':adaptive,'reductionFraction':1-adaptive/full}
 assert all(r['cpuWaterPixels']==r['cpuHeatPixels']==r['cpuFoliagePixels']==0 for r in results['candidate']['work'])
 assert before==bindings(),'Sources changed during run; rerun final'
 report={'build':166,'passed':True,'baselineSourceSha256':BASE,'sourceSha256':before,'sourceStableDuringRun':True,'fixtureSha256':fixtureHashes,'automaticPolicyExercised':True,'normalMatches165BothEnabled':True,'classicAndEffectsOffPreserved':True,'zoomHysteresisPassed':True,'contextAndCacheRecoveryPassed':True,'fallbackIsolationPassed':True,'realGLES':True,'physicalAndroidTested':False,'coverage':{'isolatedEffects':['water','heat','foliage'],'artContracts':['classic','remastered-material','cartoon-no-material'],'fogAndDeferredUnderlay':True,'sharedFrameWaterFoliageMaterialFog':True,'starsBatchingAndAtomicFallback':True,'enhancedEffectsOffOn':True,'densityTransitions':[.70,.75],'optionalFailures':faults,'legacyBasicCases':results['candidate']['result']['legacyCases'],'normalCaptureCount':len(results['candidate']['capturesSha256']),'exactComparisonCount':len(comparisons)},'densityWork':densityWork,'compiled':compiled,'runs':results,'comparisons':comparisons,'limitations':['Real Mesa software GLES; no physical Android FPS or retail campaign assets.','Automatic adaptive density and bounded dynamic light fields intentionally match165 opted-in paths, not165 default-off pixels.','Synthetic material and no-material fixtures exercise Remastered/Carbot asset contracts, not licensed retail art.','Faults are injected only into copied production source before compilation; rejected optional effects retain direct GPU rendering.']}
 target=ROOT/'validation/render-defaults166.json';target.write_text(json.dumps(report,indent=2)+'\n');print(target)
if __name__=='__main__':main()
