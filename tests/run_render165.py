#!/usr/bin/env python3
"""Real production GLES tests for build165 against the exact delivered164 ZIP."""
from pathlib import Path
import argparse,fcntl,hashlib,importlib.util,json,os,shutil,struct,subprocess,zipfile
ROOT=Path(__file__).resolve().parents[1]
BASE='0fd0acd55c4cff65d2df7c830954b2a983f16f4ba3a9c2e4ab6fd2884aab6659'
spec=importlib.util.spec_from_file_location('water_fixture164',ROOT/'tests/run_water164.py');old=importlib.util.module_from_spec(spec);spec.loader.exec_module(old)
sha=old.sha
def rgba_dds(w,h,seed):
 b=bytearray(old.dds(w,h,'alpha'))
 for i in range(w*h//16):
  at=128+i*16;b[at]=[0,64,127,191,255][i%5]
  c=struct.unpack_from('<H',b,at+8)[0];struct.pack_into('<H',b,at+8,(c+seed*117)%65536)
 return b
def foliage_fixture(root,seed=0):
 (root/'tileset').mkdir(parents=True,exist_ok=True);(root/'hd2/tileset').mkdir(parents=True,exist_ok=True)
 anim=bytearray(4328);anim[:8]=b'ANIM\x02\x01\0\0';struct.pack_into('<HH',anim,8,1,3);anim[12:20]=b'diffuse\0'
 crops=[(1,2,0,0,31,29),(39,3,2,1,27,37),(5,43,1,2,35,19),(46,47,3,4,21,23)]
 for i in range(3):
  entry=len(anim);struct.pack_into('<I',anim,332+i*4,entry);anim.extend(bytes(24));frames=len(anim)
  for crop in crops:anim.extend(struct.pack('<HHhhHHHH',*crop,0,0))
  tex=len(anim);dds=rgba_dds(80,80,i*19+seed);anim.extend(dds)
  # entry: count, unknown, reserved, frame offset, texture offset,size, dimensions
  struct.pack_into('<HHIIIIHH',anim,entry,4,65535,0,frames,tex,len(dds),80,80)
 (root/'hd2/tileset/foliage.anim').write_bytes(anim)
 catalog=bytearray(79*60)
 for i in range(79):
  at=i*60
  for off,val in [(0,.61 if i%3==0 else 1.0),(4,1.45 if i%3==0 else 1.0),(12,.12),(16,.9),(20,.08),(24,.85),(28,1.),(32,1.)]:struct.pack_into('<f',catalog,at+off,val)
  for off,val in [(36,4),(44,i%3),(48,0),(52,64),(56,64)]:struct.pack_into('<I',catalog,at+off,val)
 (root/'tileset/foliage.bin').write_bytes(catalog)
 table=bytearray(struct.pack('<III',4,79,10))
 for kind in (49,50,0,72):
  bits=bytearray(10);bits[kind//8]|=1<<(kind%8);table.extend(struct.pack('<f',100.0)+bits)
 for name in ('badlands','ashworld'):(root/f'tileset/{name}.fol').write_bytes(table)
def fixtures(root):
 old.fixtures(root);foliage_fixture(root);foliage_fixture(root/'alternate',33)
 (root/'alternate/hd2/tileset/ashworld.dds.vr4').write_bytes(old.container([old.dds(64,64,'normal1',9)]+[old.dds(64,64,k)for k in ('alpha','terrain','terrain')]))
 noise=root/'alternate/hd2/effect/noise.dds';data=bytearray(noise.read_bytes())
 for at in range(128,len(data),4):data[at]=(data[at]+53)%256;data[at+1]=(data[at+1]+119)%256
 noise.write_bytes(data)
 return {str(p.relative_to(root)):sha(p)for p in sorted(root.rglob('*'))if p.is_file()}
def instrument(stage):
 p=stage/'native/remastered/terrain.h';s=p.read_text();namespace='namespace stardroid { namespace remastered { namespace live {';assert s.count(namespace)==1;s=s.replace(namespace,namespace+'\ninline uint64_t water165_cpu_pixels=0,water165_heat_pixels=0,foliage165_cpu_pixels=0,foliage165_cpu_bytes=0;\n')
 needle='for(int y=0;y<64;++y)for(int x=0;x<64;++x) {';assert s.count(needle)==1;s=s.replace(needle,'if(heat_)water165_heat_pixels+=4096;else water165_cpu_pixels+=4096;\n'+needle);p.write_text(s)
 p=stage/'native/remastered/terrain_foliage.h';s=p.read_text();needle='scratch_.assign(size_t(w+4)*h,Texel{});';assert s.count(needle)==1;s=s.replace(needle,'foliage165_cpu_pixels+=size_t(w)*h;foliage165_cpu_bytes+=size_t(w+4)*h*sizeof(Texel);'+needle);p.write_text(s)
def disable_new_programs(stage):
 p=stage/'native/gpu_renderer.cpp';s=p.read_text()
 # Rejection is injected only in the staged copy; real fallback callers run.
 for needle in ('std::string heat_sprite_shader165(bool field) {','std::string foliage_sprite_shader165(bool field) {','std::string fog_grid_shader165() {'):
  assert s.count(needle)==1,needle;s=s.replace(needle,needle+'throw Error("test-only unsupported new shader");')
 p.write_text(s)
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--baseline',type=Path,default=ROOT.parent/'deliverables164/StarDroid-1.8.22-source.zip');ap.add_argument('--work',type=Path,default=ROOT/'build-native/render165');ap.add_argument('--variant',choices=['all','baseline','candidate','fallback'],default='all');a=ap.parse_args();a.work=a.work.resolve();a.work.mkdir(parents=True,exist_ok=True);assert sha(a.baseline)==BASE
 files=[ROOT/'native/gpu_renderer.cpp',ROOT/'native/gpu_renderer.h',ROOT/'native/diagnostics159.h',*sorted((ROOT/'native/remastered').glob('*.h')),*[ROOT/'tests'/n for n in ('native_gpu132.cpp','gpu132_egl.h','native_render165.cpp','render165_extra.h','render165_fog.h','render165_underlay.h','run_water164.py')],Path(__file__).resolve()]
 bindings=lambda:{str(p.relative_to(ROOT)):sha(p)for p in files};before=bindings();fixture=a.work/'fixtures';fixtureHashes=fixtures(fixture);inc=a.work/'include';ndk=ROOT/'.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include'
 for n in ('EGL','GLES2','GLES3','KHR'):shutil.copytree(ndk/n,inc/n,dirs_exist_ok=True)
 results={}
 with zipfile.ZipFile(a.baseline)as z:
  for variant in ('baseline','candidate','fallback'):
   if a.variant!='all'and variant!=a.variant:continue
   stage=a.work/variant;stage.mkdir(parents=True,exist_ok=True)
   for p in files:
    rel=p.relative_to(ROOT);dest=stage/rel;dest.parent.mkdir(parents=True,exist_ok=True);key='StarDroid-1.8.22/'+str(rel)
    if variant=='baseline'and str(rel).startswith('native/'):
     if key not in z.namelist():continue
     dest.write_bytes(z.read(key))
    else:shutil.copyfile(p,dest)
   instrument(stage)
   if variant=='fallback':disable_new_programs(stage)
   retained=stage/'tests/native_gpu132.cpp';s=retained.read_text();needle='need(cpu.size()==actual.size(),name+": mismatched output size");';assert s.count(needle)==1;retained.write_text('#include <cstdlib>\n#include <fstream>\n'+s.replace(needle,needle+'if(const char* path=std::getenv("WATER165_CAPTURES")){std::ofstream o(std::string(path)+"/retained-"+name+".rgba",std::ios::binary);o.write(reinterpret_cast<const char*>(actual.data()),actual.size());}'))
   exe=stage/'probe';command=['g++','-std=c++17','-O2','-g0','-pthread','-DUSE_OZONE','-I'+str(inc),*(['-DRENDER165_BASELINE']if variant=='baseline'else[]),str(stage/'tests/native_render165.cpp'),str(stage/'native/gpu_renderer.cpp'),'-l:libGL.so.1','-l:libEGL.so.1','-o',str(exe)]
   with open('/tmp/stardroid-compile165.lock','w')as lock,(stage/'compile.log').open('w')as log:
    fcntl.flock(lock,fcntl.LOCK_EX);subprocess.run(command,stdout=log,stderr=subprocess.STDOUT,cwd=ROOT,check=True);captures=stage/'captures';captures.mkdir(exist_ok=True)
    for p in captures.glob('*.rgba'):p.unlink()
    run=subprocess.run([exe,str(fixture)],capture_output=True,text=True,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1',WATER165_CAPTURES=str(captures),**({'WATER165_FALLBACK':'1'}if variant=='fallback'else{})),cwd=ROOT,timeout=600)
   (stage/'run.log').write_text(run.stdout+run.stderr)
   if run.returncode:raise RuntimeError(variant+' failed:\n'+run.stdout[-4000:]+run.stderr[-6000:])
   records=lambda prefix:[json.loads(line[len(prefix):])for line in run.stdout.splitlines()if line.startswith(prefix)]
   result=records('RESULT ')[0];assert result['passed'];result={'passed':True,'result':result,**{key:records(tag+' ')for key,tag in [('work','WORK'),('reuse','REUSE'),('cache','CACHE'),('benchmarks','BENCH'),('animation','ANIMATION'),('foliage','FOLIAGE'),('foliageReuse','FOLIAGE_REUSE'),('foliageBenchmarks','FOLIAGE_BENCH'),('foliageCache','FOLIAGE_CACHE'),('heatReuse','HEAT_REUSE'),('fog','FOG'),('fogReuse','FOG_REUSE'),('fogBenchmarks','FOG_BENCH'),('fogCache','FOG_CACHE'),('underlay','UNDERLAY'),('underlayBenchmarks','UNDERLAY_BENCH')]},'capturesSha256':{p.name:sha(p)for p in captures.glob('*.rgba')},'binarySha256':sha(exe),'logSha256':sha(stage/'run.log'),'compilerCommand':command,'basicCases':records('BASIC ')[0]['cases'],'driver':next(line[7:]for line in run.stdout.splitlines()if line.startswith('DRIVER '))};(stage/'result.json').write_text(json.dumps(result,indent=2)+'\n');results[variant]=result;print(variant,'passed',result['result']['cases'],'cases',flush=True)
 if a.variant!='all':return
 comparisons={};baseDir=a.work/'baseline/captures';candidateDir=a.work/'candidate/captures'
 for name in results['baseline']['capturesSha256']:
  comparison=old.delta((baseDir/name).read_bytes(),(candidateDir/name).read_bytes());comparison['tolerance']=0;comparisons[name]=comparison
  tolerance=(3 if 'dynamic-lights' in name or 'field-' in name else 1) if (name.startswith('heat-') or name.startswith('retained-heat-')) and not name.endswith('-cpu.rgba') else 0
  comparison['tolerance']=tolerance
  assert comparison['maxChannelDelta']<=tolerance,(name,'baseline differs',comparison,tolerance)
  assert results['fallback']['capturesSha256'][name]==results['baseline']['capturesSha256'][name],(name,'new feature rejection did not preserve exact164')
 for oldWork,newWork in zip(results['baseline']['benchmarks'],results['candidate']['benchmarks']):
  assert oldWork['name']==newWork['name'];assert newWork['cpuWaterPixels']==0
  if newWork['name'].startswith('heat-'):
   assert oldWork['cpuHeatPixels']>0 and newWork['cpuHeatPixels']==0 and newWork['gpuHeatDraws']>0
   assert newWork['uploadedBytes']*8<oldWork['uploadedBytes'] and newWork['uploads']*8<oldWork['uploads']
 for oldWork,newWork in zip(results['baseline']['foliageBenchmarks'],results['candidate']['foliageBenchmarks']):
  assert oldWork['name']==newWork['name'];assert oldWork['cpuFoliagePixels']>0 and newWork['cpuFoliagePixels']==0 and newWork['gpuFoliageDraws']>0
  assert newWork['cpuScratchBytes']==0 and newWork['uploadedBytes']<oldWork['uploadedBytes'] and newWork['uploads']<oldWork['uploads']
 assert results['candidate']['foliageReuse'][0]['atlasUploads']==0
 for oldWork,newWork in zip(results['baseline']['fogBenchmarks'],results['candidate']['fogBenchmarks']):
  assert oldWork['name']==newWork['name'];assert oldWork['cpuInterpolatedPixels']>0 and newWork['cpuInterpolatedPixels']==0 and newWork['gpuGridPasses']==1
  assert newWork['uploadedBytes']<oldWork['uploadedBytes']
 assert results['candidate']['fogReuse'][0]['gridUploadedBytes']==0

 assert results['baseline']['underlayBenchmarks'][0]['cpuUnderlayPixels']==512*384
 assert results['candidate']['underlayBenchmarks'][0]['cpuUnderlayPixels']==0 and results['candidate']['underlayBenchmarks'][0]['deferredTiles']==192
 assert before==bindings(),'Production or test sources changed during verification; rerun against final sources'
 report={'build':165,'passed':True,'sourceSha256':before,'baselineSourceSha256':BASE,'fixtureSha256':fixtureHashes,'fixtureDescription':'Authored DDS terrain, masks, normals, heat noise and three-atlas foliage animation/catalog; no retail game assets.','waterUnchangedWithinInheritedTolerance':True,'cpuFallbackExact':True,'heatWorkReduced':True,'foliageWorkReduced':True,'compactFogExact':True,'compactFogWorkReduced':True,'underlayExact':True,'underlayWorkReduced':True,'lifecycleChecksPassed':True,'cacheBoundsPassed':True,'maxAllowedHeatUnlitChannelDelta':1,'maxAllowedHeatLitChannelDelta':3,'sourceUnchangedDuringRun':True,'results':results,'baselineComparisons':comparisons,'physicalAndroidTested':False,'limitations':['Real Mesa software GLES, not Android phone FPS.','Synthetic authored assets are used; no retail campaign capture.','Timings include production submission and glFinish; exclude capture readback.']}
 target=ROOT/'validation/performance165.json';target.write_text(json.dumps(report,indent=2)+'\n');print(target)
if __name__=='__main__':main()
