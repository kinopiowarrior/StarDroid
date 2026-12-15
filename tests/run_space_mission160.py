#!/usr/bin/env python3
"""Private full-engine Braxis workload with surrogate HD art and real star metadata."""
from pathlib import Path
import argparse,hashlib,importlib.util,json,os,shutil,struct,subprocess,time
from space_prototype160 import candidate,instrument
ROOT=Path(__file__).resolve().parents[1]
def sha(path):
 h=hashlib.sha256()
 with path.open('rb') as f:
  for chunk in iter(lambda:f.read(4*1024*1024),b''):h.update(chunk)
 return h.hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--terrain-input',type=Path,default=ROOT/'build-native/stars158/private');p.add_argument('--include',type=Path,default=ROOT/'build-native/lighting151/include');p.add_argument('--work',type=Path,default=ROOT/'build-native/space-mission160');a=p.parse_args();a.work=a.work.resolve();a.work.mkdir(parents=True,exist_ok=True);a.data=a.data.resolve();a.terrain_input=a.terrain_input.resolve()
 recipe=ROOT/'tests/run_zoom_diagnosis157.py';spec=importlib.util.spec_from_file_location('fixtures',recipe);fixture=importlib.util.module_from_spec(spec);spec.loader.exec_module(fixture)
 input_files=[a.data/n for n in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq','BroodWar.mpq']]+[a.terrain_input/n for n in ['tileset_platform.vr4','tileset_platform.vx4','tileset_platform.wpe','modern-parallax_star.spk','modern-SD_TileSet_platform.spk']]
 private_binding={str(f):sha(f)for f in input_files}
 pack=a.work/'private-pack';fixture.fixtures(pack)
 vr4=(a.terrain_input/'tileset_platform.vr4').read_bytes();vx4=(a.terrain_input/'tileset_platform.vx4').read_bytes();wpe=(a.terrain_input/'tileset_platform.wpe').read_bytes()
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
 # Preserve exact modern positions, layer dimensions and crop sizes. Only
 # synthetic constant-alpha texture pixels stand in for unavailable HD artwork.
 shutil.copyfile(a.terrain_input/'modern-parallax_star.spk',pack/'hd2/parallax/star.spk')
 (pack/'hd2/parallax/star.dds.grp').write_bytes(fixture.grp([(256,fixture.dds(256,128,0xffff))for _ in range(5)]))
 snapshot=a.work/'snapshot';snapshot.mkdir(exist_ok=True)
 for directory in ['native','native-engine','vendor']:
  shutil.copytree(ROOT/directory,snapshot/directory,dirs_exist_ok=True)
 for name in ['native_space_mission160.cpp','native_stars158.cpp','gpu132_egl.h']:
  target=snapshot/'tests'/name;target.parent.mkdir(exist_ok=True);shutil.copyfile(ROOT/'tests'/name,target)
 source_binding={str(f.relative_to(ROOT)):sha(f)for f in snapshot.rglob('*')if f.is_file()and f.suffix in ['.cpp','.h','.c']}
 runners={str(f.relative_to(ROOT)):sha(f)for f in [Path(__file__).resolve(),ROOT/'tests/space_prototype160.py',recipe]}
 results={}
 for variant in ['baseline','empty_compact_prototype']:
  stage=a.work/variant;shutil.copytree(snapshot,stage,dirs_exist_ok=True)
  if variant!='baseline':candidate(stage)
  instrument(stage);out=stage/'private-captures';out.mkdir(exist_ok=True)
  for capture in out.glob('case-*.rgba'):capture.unlink()
  exe=stage/'probe';start=time.monotonic()
  subprocess.run(['gcc','-O2','-c',stage/'vendor/libsmacker/smacker.c','-o',stage/'smacker.o'],check=True)
  flags=['-std=c++17','-O1','-g0','-pthread','-DUSE_OZONE','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-I'+str(a.include.resolve()),*['-I'+str(stage/'native-engine'/x)for x in ['','ui','web']]]
  with (stage/'compile.log').open('w')as log:subprocess.run(['flock','/tmp/stardroid-compile160.lock','g++',*flags,stage/'tests/native_space_mission160.cpp',stage/'native/generated/wasm_backend.cpp',stage/'native/gpu_renderer.cpp',stage/'smacker.o','-l:libGL.so.1','-l:libEGL.so.1','-o',exe],stdout=log,stderr=subprocess.STDOUT,check=True,cwd=ROOT)
  run=subprocess.run([exe,a.data,pack,a.terrain_input/'modern-SD_TileSet_platform.spk',out],capture_output=True,text=True,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'),cwd=ROOT,timeout=600);(stage/'run.log').write_text(run.stdout+run.stderr)
  if run.returncode:raise RuntimeError(run.stdout[-5000:]+run.stderr[-5000:])
  records=lambda prefix:[json.loads(line[len(prefix):])for line in run.stdout.splitlines()if line.startswith(prefix)]
  result=records('RESULT ')[0];assert result['passed']and result['rasterCases']==12
  captures={f.name:sha(f)for f in out.glob('case-*.rgba')};assert len(captures)==24
  results[variant]=dict(result=result,benchmarks=records('BENCH '),capturesSha256=captures,binarySha256=sha(exe),logSha256=sha(stage/'run.log'),privateTerrainSha256=sha(stage/'native/remastered/terrain.h'),privateRendererSha256=sha(stage/'native/gpu_renderer.cpp'),seconds=time.monotonic()-start);print(variant,result,flush=True)
 assert results['baseline']['capturesSha256']==results['empty_compact_prototype']['capturesSha256'],'Prototype changed full mission pixels'
 assert private_binding=={str(f):sha(f)for f in input_files},'Private inputs changed'
 assert runners=={f:sha(ROOT/f)for f in runners},'Experiment changed during run'
 report=dict(build=160,passed=True,productionRendererChanged=False,hardwarePerformanceEvidence=False,engineSnapshotSha256=source_binding,runnerSha256=runners,privateInputSha256=private_binding,surrogate=dict(originalHdArtwork=False,terrainFrames=len(frames),emptyFrames=empty,opaqueFrames=opaque,partialFrames=partial,modernStarCrops=2832,description='HD terrain uses private Classic tile shapes and average-color BC3 blocks; star positions/crop geometry are the exact modern SPK, with synthetic alpha128 atlas texels. Unit sprites use original Classic fallback.'),results=results,
  scope='Actual original campaign305 startup, simulation, terrain placement, units and fog through full native world CPU/GLES renderer. Original Classic and private surrogate HD modes at100/75/50% zoom, original fogged start and revealed space. All12 baseline/prototype CPU frames and all12 GPU frames exact within their own backend; simulation hashes unchanged. Existing baseline CPU/GPU differences are separately counted, not treated as backend parity. Snapshot isolates concurrent unrelated build160 development.',
  limits=['No original HD terrain/star pixels or phone hardware. Surrogate translucency cannot establish actual HD star fragment or blended-pixel cost.','Host timings are software-driver observations only, including glFinish; no Android FPS prediction.','Presentation snapshot is private experiment code, not final release validation.','No original/surrogate game artwork or captures are distributed.'])
 dest=ROOT/'validation/space-mission160.json';dest.write_text(json.dumps(report,indent=2)+'\n');print(dest)
if __name__=='__main__':main()
