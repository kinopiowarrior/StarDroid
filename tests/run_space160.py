#!/usr/bin/env python3
"""Source-bound private-copy space workload experiment; no production code edits."""
from pathlib import Path
import argparse, hashlib, importlib.util, json, os, shutil, subprocess, time
from space_prototype160 import candidate, instrument
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--include',type=Path,default=ROOT/'build-native/lighting151/include');p.add_argument('--work',type=Path,default=ROOT/'build-native/space160');a=p.parse_args();a.work=a.work.resolve();a.work.mkdir(parents=True,exist_ok=True)
 recipe=ROOT/'tests/run_zoom_diagnosis157.py';spec=importlib.util.spec_from_file_location('fixtures',recipe);fixture=importlib.util.module_from_spec(spec);spec.loader.exec_module(fixture)
 pack=a.work/'synthetic';fixture.fixtures(pack)
 (pack/'hd2/tileset/platform.dds.vr4').write_bytes(fixture.grp([(64,fixture.dds(64,0,0)),(64,fixture.dds(64,255,0x3186)),(64,fixture.dds(64,128,0x764f))]))
 (pack/'hd2/tileset/platform.dds.grp').write_bytes(fixture.grp([(64,fixture.dds(64,0,0)) for _ in range(37)]))
 inputs=[ROOT/'native/gpu_renderer.cpp',ROOT/'native/gpu_renderer.h',ROOT/'native/diagnostics159.h',*sorted((ROOT/'native/remastered').glob('*.h')),*[ROOT/'tests'/name for name in ['native_gpu132.cpp','gpu132_egl.h','native_space160.cpp','space_prototype160.py']],recipe,Path(__file__).resolve()]
 binding=lambda:{str(f.relative_to(ROOT)):sha(f) for f in inputs};before=binding();results={}
 for variant in ('baseline','empty_compact_prototype'):
  stage=a.work/variant;stage.mkdir(exist_ok=True)
  for source in inputs:
   dest=stage/source.relative_to(ROOT);dest.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(source,dest)
  if variant!='baseline':candidate(stage)
  instrument(stage)
  # Capture every actual GPU raster used by the retained/custom correctness
  # cases. Captures never enter measured frames and remain private build files.
  f=stage/'tests/native_gpu132.cpp';text=f.read_text();text='#include <fstream>\n#include <cstdlib>\n'+text
  old='need(cpu.size()==actual.size(),name+": mismatched output size");'
  assert text.count(old)==1
  text=text.replace(old,old+'''if(const char* path=std::getenv("SPACE160_CAPTURES")){std::ofstream capture(std::string(path)+"/case-"+std::to_string(cases)+".rgba",std::ios::binary);capture.write(reinterpret_cast<const char*>(actual.data()),actual.size());}''');f.write_text(text)
  captures=stage/'captures';captures.mkdir(exist_ok=True);exe=stage/'probe';start=time.monotonic()
  cmd=['g++','-std=c++17','-O2','-g0','-pthread','-DUSE_OZONE','-I'+str(a.include.resolve()),str(stage/'tests/native_space160.cpp'),str(stage/'native/gpu_renderer.cpp'),'-l:libGL.so.1','-l:libEGL.so.1','-o',str(exe)]
  with (stage/'compile.log').open('w') as log:subprocess.run(cmd,stdout=log,stderr=subprocess.STDOUT,check=True,cwd=ROOT)
  run=subprocess.run([exe,pack],capture_output=True,text=True,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1',SPACE160_CAPTURES=str(captures)),timeout=600);(stage/'run.log').write_text(run.stdout+run.stderr)
  if run.returncode:raise RuntimeError(run.stdout[-5000:]+run.stderr[-5000:])
  records=lambda prefix:[json.loads(line[len(prefix):])for line in run.stdout.splitlines()if line.startswith(prefix)]
  result=records('RESULT ')[0];assert result['passed'];cache=records('CACHE ')
  assert all(cache[0][k]==cache[1][k]for k in ('draws','uploads','bytes','copies','assetBytes'))
  raster={f.name:sha(f)for f in sorted(captures.glob('case-*.rgba'))};assert len(raster)==result['cases']
  results[variant]=dict(result=result,benchmarks=records('BENCH '),cacheComparison=cache,capturesSha256=raster,binarySha256=sha(exe),logSha256=sha(stage/'run.log'),privateTerrainSha256=sha(stage/'native/remastered/terrain.h'),privateRendererSha256=sha(stage/'native/gpu_renderer.cpp'),seconds=time.monotonic()-start)
  print(variant,result,flush=True)
 assert results['baseline']['capturesSha256']==results['empty_compact_prototype']['capturesSha256'],'Prototype changed raster output'
 assert before==binding(),'Production source changed during probe'
 report=dict(build=160,passed=True,productionChanged=False,hardwarePerformanceEvidence=False,sourceSha256=before,syntheticInputSha256={str(f.relative_to(pack)):sha(f)for f in pack.rglob('*')if f.is_file()},results=results,
  scope='Private-copy transparent terrain skip plus compact dirty-patch prototype. Real GLES backend, retained full blending/material/fog/Classic tests plus synthetic zoom/empty/partial/creep/missing-art matrix. Every baseline/candidate GPU capture must match exactly. CPU/GPU lighting comparisons use existing shader tolerance; all unlit comparisons are exact. Two GPU warmups/five measured frames and one CPU warmup/three measured frames; cache comparison uses warmed assets.',
  limits=['Synthetic terrain/star/material artwork; no physical phone or original HD pack.','Host software GLES completion and CPU timings include adapter allocations and cannot predict phone FPS.','Prototype is unshipped. Counts show submission/bandwidth changes, not an equivalent frame-rate percentage.','Water/heat masks are not present in the platform fixture; skipping empty tiles relies on their existing source-alpha preservation, not a measured water workload.'])
 dest=ROOT/'validation/space160.json';dest.write_text(json.dumps(report,indent=2)+'\n');print(dest)
if __name__=='__main__':main()
