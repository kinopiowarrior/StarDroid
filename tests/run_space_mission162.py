#!/usr/bin/env python3
"""Exact161/current OFF/experimental Braxis captures, using explicitly surrogate HD art."""
from pathlib import Path
import argparse,hashlib,importlib.util,json,os,shlex,shutil,struct,subprocess,time,zipfile
ROOT=Path(__file__).resolve().parents[1]
BASE_SHA='2270e524a6538cf100e74ee63e8cd13f76297e9bb4f54d281b6eabd65502d401'
def sha(p):
 h=hashlib.sha256()
 with Path(p).open('rb')as f:
  for b in iter(lambda:f.read(4<<20),b''):h.update(b)
 return h.hexdigest()
def run(cmd,log,cwd=ROOT,timeout=None,env=None):
 with Path(log).open('w')as f:r=subprocess.run(list(map(str,cmd)),cwd=cwd,stdout=f,stderr=subprocess.STDOUT,timeout=timeout,env=env)
 if r.returncode:raise RuntimeError(str(log)+'\n'+Path(log).read_text()[-7000:])
def unpack(archive,dest):
 with zipfile.ZipFile(archive)as z:
  for n in z.namelist():
   p=Path(n);assert p.parts[0]=='StarDroid-1.8.19' and '..'not in p.parts and not p.is_absolute()
   q=dest.joinpath(*p.parts[1:])
   if n.endswith('/'):q.mkdir(parents=True,exist_ok=True)
   else:q.parent.mkdir(parents=True,exist_ok=True);q.write_bytes(z.read(n))
def prepare(a,out):
 recipe=ROOT/'tests/run_zoom_diagnosis157.py';spec=importlib.util.spec_from_file_location('fixtures',recipe);fixture=importlib.util.module_from_spec(spec);spec.loader.exec_module(fixture)
 private=out/'private';private.mkdir(exist_ok=True)
 extract=out/'extract162'
 run(['g++','-std=c++17','-O2','-I'+str(ROOT/'native-engine'),ROOT/'tests/extract_interface46.cpp','-o',extract],out/'extract-compile.log')
 for suffix in ('vr4','vx4','wpe'):run([extract,a.data/'StarDat.mpq','tileset\\platform.'+suffix,private/('platform.'+suffix)],out/('extract-'+suffix+'.log'))
 run([extract,a.data/'StarDat.mpq','parallax\\star.spk',private/'classic-platform.spk'],out/'extract-spk.log')
 pack=out/'private-pack';fixture.fixtures(pack)
 vr4=(private/'platform.vr4').read_bytes();vx4=(private/'platform.vx4').read_bytes();wpe=(private/'platform.wpe').read_bytes()
 frames=[];empty=opaque=partial=0;header=fixture.dds(64,0,0)[:128]
 for offset in range(0,len(vx4),32):
  tile=bytearray(32*32)
  for cell,reference in enumerate(struct.unpack_from('<16H',vx4,offset)):
   source=vr4[(reference//2)*64:(reference//2+1)*64];assert len(source)==64
   for y in range(8):
    row=source[y*8:y*8+8];row=row[::-1]if reference&1 else row
    start=(cell//4*8+y)*32+cell%4*8;tile[start:start+8]=row
  blocks=[];alphas=[]
  for by in range(16):
   for bx in range(16):
    colors=[wpe[tile[(by*2+dy)*32+bx*2+dx]*4:][:3]for dy in range(2)for dx in range(2)]
    r,g,b=[sum(c[channel]for c in colors)//4 for channel in range(3)];alpha=255 if r or g or b else 0;alphas.append(alpha)
    color=(r>>3)<<11|(g>>2)<<5|(b>>3);blocks.append(bytes([alpha,alpha])+bytes(6)+struct.pack('<HHI',color,0,0))
  empty+=not any(alphas);opaque+=all(x==255 for x in alphas);partial+=any(alphas)and not all(x==255 for x in alphas)
  frames.append((64,header+b''.join(blocks)))
 (pack/'hd2/tileset/platform.dds.vr4').write_bytes(fixture.grp(frames))
 # Exact modern SPK metadata is optional caller-owned input. Otherwise keep
 # the declared synthetic320-crop fixture, never relabel it as retail geometry.
 modern=False
 if a.modern_spk:
  raw=a.modern_spk.read_bytes();assert len(raw)>=48 and struct.unpack_from('<II',raw)==(5,48)
  shutil.copyfile(a.modern_spk,pack/'hd2/parallax/star.spk');modern=True
  (pack/'hd2/parallax/star.dds.grp').write_bytes(fixture.grp([(256,fixture.dds(256,128,0xffff))for _ in range(5)]))
 meta=(pack/'hd2/parallax/star.spk').read_bytes();crops=sum(struct.unpack_from('<I',meta,8+i*8)[0]for i in range(5))
 return dict(originalHdArtwork=False,originalModernStarMetadata=modern,starCrops=crops,terrainFrames=len(frames),emptyFrames=empty,opaqueFrames=opaque,partialFrames=partial),pack,private
COPY_WRAPPER='''#include <GLES3/gl3.h>
#include <cstdint>
uint64_t copies162=0,copyPixels162=0;
static void countedCopy162(GLenum target,GLint level,GLint xo,GLint yo,GLint x,GLint y,GLsizei w,GLsizei h){++copies162;copyPixels162+=uint64_t(w)*h;glCopyTexSubImage2D(target,level,xo,yo,x,y,w,h);}
'''
def compile_variant(stage,label,include,out):
 for name in ('native_space_mission162.cpp','native_stars158.cpp','gpu132_egl.h'):
  target=stage/'tests'/name;target.parent.mkdir(exist_ok=True);shutil.copyfile(ROOT/'tests'/name,target)
 renderer=stage/'native/gpu_renderer.cpp';original=sha(renderer);renderer.write_text(COPY_WRAPPER+renderer.read_text().replace('glCopyTexSubImage2D(','countedCopy162('))
 flags=['-std=c++17','-O1','-g0','-pthread','-DUSE_OZONE','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-I'+str(include),*['-I'+str(stage/'native-engine'/x)for x in ('','ui','web')]]
 if label=='baseline':flags+=['-DSTARDROID_BASELINE161']
 units=[stage/'tests/native_space_mission162.cpp',stage/'native/generated/wasm_backend.cpp',renderer]
 raw=subprocess.check_output(['g++',*flags,'-MM','-MT','deps',*map(str,units)],text=True,cwd=ROOT)
 deps={stage/'vendor/libsmacker/smacker.c'}
 for line in raw.replace('\\\n',' ').splitlines():
  for n in shlex.split(line.partition(':')[2]):deps.add((ROOT/n).resolve())
 before={str(p):sha(p)for p in sorted(deps)}
 run(['gcc','-O2','-c',stage/'vendor/libsmacker/smacker.c','-o',stage/'smacker.o'],stage/'smacker-compile.log')
 exe=stage/'probe162';start=time.monotonic()
 run(['flock','/tmp/stardroid-compile162.lock','g++',*flags,*units,stage/'smacker.o','-l:libGL.so.1','-l:libEGL.so.1','-o',exe],stage/'compile.log')
 assert before=={str(p):sha(p)for p in sorted(deps)},'Sources changed while compiling'
 return exe,dict(dependenciesSha256=before,originalRendererSha256=original,compiledRendererSha256=sha(renderer),executableSha256=sha(exe),compiler=subprocess.check_output(['g++','--version'],text=True).splitlines()[0],flags=flags,seconds=time.monotonic()-start)
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--baseline-archive',type=Path,required=True);p.add_argument('--include',type=Path,default=ROOT/'build-native/render162/include');p.add_argument('--modern-spk',type=Path);p.add_argument('--prepare-only',action='store_true');p.add_argument('--work',type=Path,default=ROOT/'build-native/space-mission162');a=p.parse_args()
 a.data=a.data.resolve();a.baseline_archive=a.baseline_archive.resolve();a.include=a.include.resolve();out=a.work.resolve();out.mkdir(parents=True,exist_ok=True)
 assert sha(a.baseline_archive)==BASE_SHA,'Unexpected161 source archive'
 surrogate,pack,private=prepare(a,out)
 private_inputs=[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq','BroodWar.mpq')]+[p for d in (pack,private)for p in d.rglob('*')if p.is_file()]
 if a.modern_spk:private_inputs.append(a.modern_spk)
 private_binding={str(p):sha(p)for p in private_inputs}
 if a.prepare_only:print(json.dumps(dict(prepared=True,surrogate=surrogate)));return
 sources=[Path(__file__).resolve(),ROOT/'tests/native_space_mission162.cpp',ROOT/'tests/native_stars158.cpp',ROOT/'tests/gpu132_egl.h',ROOT/'tests/run_zoom_diagnosis157.py',ROOT/'tests/extract_interface46.cpp',ROOT/'scripts/prepare_native.py']
 sources += [p for d in ('native','native-engine','vendor')for p in (ROOT/d).rglob('*')if p.is_file()]
 binding=lambda:{str(p.relative_to(ROOT)):sha(p)for p in sorted(set(sources))};before=binding();results={}
 for label in ('baseline','candidate'):
  stage=out/(label+'-source')
  if stage.exists():shutil.rmtree(stage)
  stage.mkdir()
  if label=='baseline':
   unpack(a.baseline_archive,stage);run(['python3',stage/'scripts/prepare_native.py'],stage/'prepare.log',cwd=stage)
  else:
   for directory in ('native','native-engine','vendor'):shutil.copytree(ROOT/directory,stage/directory)
  exe,compiled=compile_variant(stage,label,a.include,out)
  captures=stage/'private-captures';captures.mkdir();run([exe,a.data,pack,private/'classic-platform.spk',captures],stage/'run.log',timeout=600,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'))
  text=(stage/'run.log').read_text();records=lambda prefix:[json.loads(line[len(prefix):])for line in text.splitlines()if line.startswith(prefix)]
  result=records('RESULT ')[0];assert result['passed'] and result['rasterCases']==(12 if label=='baseline' else 30)
  assert result['fullResolutionExact']==(0 if label=='baseline' else 16)
  results[label]=dict(result=result,compiled=compiled,benchmarks=records('BENCH '),capturesSha256={p.name:sha(p)for p in captures.glob('*.rgba')},logSha256=sha(stage/'run.log'))
  print(label,result,flush=True)
 old,new=results['baseline'],results['candidate'];assert len(old['capturesSha256'])==24 and len(new['capturesSha256'])==42
 assert all(new['capturesSha256'][name]==digest for name,digest in old['capturesSha256'].items()),'Default OFF changed baseline161 raster'
 old_rows={r['key']:r for r in old['benchmarks']};off=[r for r in new['benchmarks']if r['variant']=='off']
 assert len(off)==12 and all(r['simulationHash']==old_rows[r['key']]['simulationHash']for r in off),'Mission simulation changed from161'
 assert before==binding(),'Production sources changed during mission probe'
 assert private_binding=={str(p):sha(p)for p in private_inputs},'Private inputs changed'
 report=dict(build=162,passed=True,sourceSha256=before,baselineSourceArchiveSha256=BASE_SHA,privateInputSha256=private_binding,surrogate=surrogate,results=results,defaultRasterMatches161=True,fullResolutionExperimentalExact=True,simulationUnchanged=True,hardwarePerformanceEvidence=False,
  scope='Original Braxis startup, units, fog and terrain layout, Classic and surrogate HD at100/75/50 percent zoom in fogged and revealed views. Exact161 baseline and candidateOFF CPU/GPU captures match independently. Candidate full-resolutionON matchesOFF exactly; adaptive density1 captures retain separate quality deltas. All rendering leaves synchronized mission hashes unchanged.',
  limits=['No original HD artwork or physical phone GPU.','Modern star metadata is synthetic unless surrogate.originalModernStarMetadata is true; synthetic fixture has320 authored crops rather than the unavailable2832-crop retail field.','Host Mesa softwareGLES medians include glFinish and adapter work; operation counts are evidence, not phone FPS gains.','Adaptive density is an explicit quality tradeoff, compared against nearest-downsampled full resolution rather than asserted identical.','Private core game data, surrogate art and raster captures are excluded from distributed source.'])
 (ROOT/'validation/space-mission162.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({k:v['result']for k,v in results.items()}))
if __name__=='__main__':main()
