#!/usr/bin/env python3
"""Real GLES water pipeline comparison against exactly delivered163 source."""
from pathlib import Path
import argparse,fcntl,hashlib,json,os,shutil,struct,subprocess,zipfile
ROOT=Path(__file__).resolve().parents[1]
BASE='50de393670c90bee4a2299faf0469f84958d4ac11814e2a272988b544d3efc6c'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def dds(width,height,kind,frame=0):
 b=bytearray(128);put=lambda at,v:struct.pack_into('<I',b,at,v)
 for at,v in [(0,0x20534444),(4,124),(8,0x81007),(12,height),(16,width),(20,width*height),(76,32),(80,4),(84,0x35545844),(108,0x1000)]:put(at,v)
 rgb565=lambda r,g,blue:((r*31//255)<<11)|((g*63//255)<<5)|(blue*31//255)
 for by in range(height//4):
  for bx in range(width//4):
   alpha=255;asel=0
   if kind in ('terrain','alpha'):
    c0=rgb565((bx*17+by*7+31)%220,(bx*11+by*23+60)%220,(bx*29+by*13+80)%220);c1=rgb565(12,32,55);sel=0xe4e4e4e4
    if kind=='alpha':alpha=145 if (bx+by)%4 else 0
   elif kind in ('mask','full'):
    amount=255 if kind=='full' else [0,80,170,255][min(3,bx//4)]
    c0=c1=rgb565(amount,amount,amount);sel=0
   else:
    # Vary normals in both dimensions and frames, across BC block boundaries.
    family=1 if kind=='normal1' else 2
    c0=rgb565(70+(bx*11+by*7+frame*19*family)%116,55+(by*17+bx*3+frame*23)%144,175+(bx*7+frame*5)%80)
    c1=rgb565(100+(by*13+frame*3)%70,100+(bx*5+frame*11)%70,220);sel=(0xe4e4e4e4 if (bx+by+frame)%2 else 0x1b1b1b1b)
   b.extend(bytes([alpha,0])+asel.to_bytes(6,'little')+struct.pack('<HHI',c0,c1,sel))
 return bytes(b)
def container(images,width=64,height=64):
 data=bytearray(8)
 for image in images:data.extend(struct.pack('<IHHI',0,width,height,len(image))+image)
 struct.pack_into('<IHH',data,0,len(data),len(images),0x1002)
 return data
def fixtures(root):
 (root/'hd2/tileset').mkdir(parents=True,exist_ok=True);(root/'hd2/effect').mkdir(parents=True,exist_ok=True)
 tiles=container([dds(64,64,k)for k in ('terrain','alpha','terrain','terrain')]);masks=container([dds(64,64,'mask'),dds(64,64,'full')])
 mapping=b'KSMT\x01\x00'+struct.pack('<H',3)+struct.pack('<HHHHHH',0,0,1,0,3,1)
 for name in ('badlands','ashworld'):
  (root/f'hd2/tileset/{name}.dds.vr4').write_bytes(tiles);(root/f'hd2/tileset/{name}_mask.dds.grp').write_bytes(masks);(root/f'hd2/tileset/{name}.tmsk').write_bytes(mapping)
 for n in (1,2):
  width,height=(32,64)if n==1 else(128,32)
  (root/f'hd2/effect/water_normal_{n}.dds.grp').write_bytes(container([dds(width,height,f'normal{n}',f)for f in range(7)],width,height))
 noise=bytearray(16512)
 for at,value in [(0,0x20534444),(4,124),(12,64),(16,64),(20,256),(76,32),(80,65),(88,32),(92,255),(96,65280),(100,16711680),(104,4278190080)]:struct.pack_into('<I',noise,at,value)
 for y in range(64):
  for x in range(64):noise[128+(y*64+x)*4:128+(y*64+x+1)*4]=bytes([(x*13+y*7)%256,(x*19+y*23)%256,0,255])
 (root/'hd2/effect/noise.dds').write_bytes(noise)
 alternate=root/'alternate';(alternate/'hd2/tileset').mkdir(parents=True,exist_ok=True);(alternate/'hd2/effect').mkdir(parents=True,exist_ok=True)
 for path in (root/'hd2').rglob('*'):
  if path.is_file():shutil.copyfile(path,alternate/path.relative_to(root))
 (alternate/'hd2/tileset/badlands.dds.vr4').write_bytes(container([dds(64,64,'normal2',8)]+[dds(64,64,k)for k in ('alpha','terrain','terrain')]))
 maximum=root/'maximum';(maximum/'hd2/tileset').mkdir(parents=True,exist_ok=True);(maximum/'hd2/effect').mkdir(parents=True,exist_ok=True)
 for name,data in [('badlands.dds.vr4',tiles),('badlands_mask.dds.grp',masks),('badlands.tmsk',mapping)]: (maximum/'hd2/tileset'/name).write_bytes(data)
 for n in (1,2):(maximum/f'hd2/effect/water_normal_{n}.dds.grp').write_bytes(container([dds(512,512,f'normal{n}',f)for f in range(7)],512,512))

 return {str(p.relative_to(root)):sha(p)for p in sorted(root.rglob('*'))if p.is_file()}
def instrument(path):
 s=path.read_text();namespace='namespace stardroid { namespace remastered { namespace live {';assert s.count(namespace)==1
 s=s.replace(namespace,namespace+'\ninline uint64_t water164_cpu_pixels=0,water164_heat_pixels=0;\n')
 needle='for(int y=0;y<64;++y)for(int x=0;x<64;++x) {';assert s.count(needle)==1
 s=s.replace(needle,'if(heat_)water164_heat_pixels+=4096;else water164_cpu_pixels+=4096;\n            '+needle)
 path.write_text(s)
def delta(a,b):
 assert len(a)==len(b)
 ds=[abs(x-y)for x,y in zip(a,b)]
 return {'maxChannelDelta':max(ds,default=0),'changedChannels':sum(d!=0 for d in ds),'meanAbsoluteDelta':sum(ds)/max(1,len(ds)),'channels':len(ds)}
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--baseline',type=Path,default=ROOT.parent/'baseline163/StarDroid-1.8.21-source.zip');ap.add_argument('--work',type=Path,default=ROOT/'build-native/water164');ap.add_argument('--include',type=Path);ap.add_argument('--variant',choices=['all','baseline','candidate','fallback'],default='all');a=ap.parse_args();a.work=a.work.resolve();a.work.mkdir(parents=True,exist_ok=True);assert sha(a.baseline)==BASE
 files=[ROOT/'native/gpu_renderer.cpp',ROOT/'native/gpu_renderer.h',ROOT/'native/diagnostics159.h',*sorted((ROOT/'native/remastered').glob('*.h')),*[ROOT/'tests'/n for n in ['native_gpu132.cpp','gpu132_egl.h','native_water164.cpp']],Path(__file__).resolve()]
 bindings=lambda:{str(p.relative_to(ROOT)):sha(p)for p in files};before=bindings();fixture=a.work/'fixtures';fixtureHashes=fixtures(fixture)
 inc=a.include.resolve()if a.include else a.work/'include';ndk=ROOT/'.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include'
 if not a.include:
  for n in ('EGL','GLES2','GLES3','KHR'):shutil.copytree(ndk/n,inc/n,dirs_exist_ok=True)
 else:assert a.variant!='all','Final receipt requires pinned NDK headers'
 results={}
 with zipfile.ZipFile(a.baseline)as z:
  for variant in ('baseline','candidate','fallback'):
   if a.variant!='all'and variant!=a.variant:continue
   stage=a.work/variant;stage.mkdir(parents=True,exist_ok=True)
   for p in files:
    rel=p.relative_to(ROOT);dest=stage/rel;dest.parent.mkdir(parents=True,exist_ok=True);key='StarDroid-1.8.21/'+str(rel)
    if variant=='baseline'and str(rel).startswith('native/'):
     if key not in z.namelist():continue
     dest.write_bytes(z.read(key))
    else:shutil.copyfile(p,dest)
   instrument(stage/'native/remastered/terrain.h')
   if variant=='fallback':
    renderer=stage/'native/gpu_renderer.cpp';source=renderer.read_text();needle='if(waterUnavailable164)return false;';assert source.count(needle)==1;renderer.write_text(source.replace(needle,'waterUnavailable164=true;return false; // Test-only unsupported water shader'))
   retained=stage/'tests/native_gpu132.cpp';s=retained.read_text();needle='need(cpu.size()==actual.size(),name+": mismatched output size");';assert s.count(needle)==1
   retained.write_text('#include <cstdlib>\n#include <fstream>\n'+s.replace(needle,needle+'if(const char* path=std::getenv("WATER164_CAPTURES")){std::ofstream o(std::string(path)+"/retained-"+name+".rgba",std::ios::binary);o.write(reinterpret_cast<const char*>(actual.data()),actual.size());}'))
   exe=stage/'probe';command=['g++','-std=c++17','-O2','-g0','-pthread','-DUSE_OZONE','-I'+str(inc),*(['-DWATER164_BASELINE']if variant=='baseline'else[]),str(stage/'tests/native_water164.cpp'),str(stage/'native/gpu_renderer.cpp'),'-l:libGL.so.1','-l:libEGL.so.1','-o',str(exe)]
   with open('/tmp/stardroid-compile164.lock','w')as lock,(stage/'compile.log').open('w')as log:
    fcntl.flock(lock,fcntl.LOCK_EX);subprocess.run(command,stdout=log,stderr=subprocess.STDOUT,cwd=ROOT,check=True)
    captures=stage/'captures';captures.mkdir(exist_ok=True)
    for p in captures.glob('*.rgba'):p.unlink()
    run=subprocess.run([exe,str(fixture)],capture_output=True,text=True,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1',WATER164_CAPTURES=str(captures),**({'WATER164_FALLBACK':'1'}if variant=='fallback'else{})),cwd=ROOT,timeout=300)
   (stage/'run.log').write_text(run.stdout+run.stderr)
   if run.returncode:raise RuntimeError(variant+' failed:\n'+run.stdout[-3000:]+run.stderr[-4000:])
   records=lambda prefix:[json.loads(line[len(prefix):])for line in run.stdout.splitlines()if line.startswith(prefix)]
   result=records('RESULT ')[0];assert result['passed'];result={'passed':True,'result':result,'work':records('WORK '),'reuse':records('REUSE '),'cache':records('CACHE '),'benchmarks':records('BENCH '),'animation':records('ANIMATION '),'capturesSha256':{p.name:sha(p)for p in captures.glob('*.rgba')},'binarySha256':sha(exe),'logSha256':sha(stage/'run.log'),'compilerCommand':command,'basicCases':records('BASIC ')[0]['cases'],'driver':next(line[7:]for line in run.stdout.splitlines()if line.startswith('DRIVER '))}
   (stage/'result.json').write_text(json.dumps(result,indent=2)+'\n');results[variant]=result;print(variant,result['result'],flush=True)
 if a.variant!='all':return
 comparisons={}
 unchangedRetained={'retained-'+r['name']+'.rgba' for r in results['baseline']['result']['results'][:results['baseline']['basicCases']]}
 baseDir=a.work/'baseline/captures';candidateDir=a.work/'candidate/captures'
 for name in results['baseline']['capturesSha256']:
  comparison=delta((baseDir/name).read_bytes(),(candidateDir/name).read_bytes());comparisons[name]=comparison
  if name.endswith('-cpu.rgba')or name in ('unmapped-dry.rgba','effects-off.rgba')or name.startswith('heat-')or name in unchangedRetained:assert comparison['maxChannelDelta']==0,(name,'unchanged path differs',comparison)
  else:assert comparison['maxChannelDelta']<=3,(name,'water exceeds allowed floating-point tolerance',comparison)
 for name,value in results['baseline']['capturesSha256'].items():assert results['fallback']['capturesSha256'][name]==value,(name,'unsupported shader fallback differs from delivered163')
 for w in results['candidate']['work']:
  if w['name'].startswith('heat-'):assert w['cpuHeatPixels']>0
  elif w['name']not in ('unmapped-dry','effects-off'):assert w['cpuWaterPixels']==0,(w['name'],'GPU still computed water pixels on CPU')
  if w['name']not in ('unmapped-dry','effects-off','offscreen')and not w['name'].startswith('heat-'):assert w['gpuWaterDraws']>0 and w['gpuWaterFragmentSamples']>0,(w['name'],'water shader did not execute')
 assert results['candidate']['reuse'][0]['waterImageUploads']==0,'Paused water reuploads mask or normals'
 assert results['candidate']['reuse'][0]['uploads']<=3,'Paused water reuploads terrain assets'
 assert all(w['cpuWaterPixels']==0 for w in results['candidate']['benchmarks']+results['candidate']['animation'])
 for old,new in zip(results['baseline']['benchmarks'],results['candidate']['benchmarks']):
  assert old['name']==new['name']
  assert old['cpuWaterPixels']>0 and new['cpuWaterPixels']==0 and new['gpuWaterDraws']>0
  assert new['uploads']*8<old['uploads'] and new['uploadedBytes']*8<old['uploadedBytes'],'Actual repeated water uploads were not eliminated'
 assert before==bindings(),'Production sources changed during verification; rerun to bind final sources'
 report={'build':164,'passed':True,'sourceSha256':before,'baselineSourceSha256':BASE,'fixtureSha256':fixtureHashes,'fixtureDescription':'Authored BC3 terrain/masks and two seven-frame water normal DDS containers, plus uncompressed heat noise; not retail map data.','defaultExact':False,'unchangedPathsExact':True,'unsupportedFallbackExact':True,'maxAllowedWaterChannelDelta':3,'actualWaterWorkReduced':True,'cacheReuseVerified':True,'results':results,'baselineComparisons':comparisons,'physicalAndroidTested':False,'limitations':['Real Mesa software GLES, not Android phone FPS.','No retail water map or physical Android device in this test.','Floating-point shader evaluation may differ by up to the measured channel delta; masks, animation, source alpha, frame/camera parameters and resolution are retained.','Timing includes Terrain::draw, production GPU submission and glFinish; excludes readback and does not predict phone speedup.']}
 target=ROOT/'validation/water164.json';target.write_text(json.dumps(report,indent=2)+'\n');print(target)
if __name__=='__main__':main()
