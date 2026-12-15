#!/usr/bin/env python3
"""Verify unchanged GLES pixels and count skipped terrain-lighting draws."""
import argparse,hashlib,json,os,shutil,subprocess,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(p):
 h=hashlib.sha256()
 with p.open('rb') as f:
  for b in iter(lambda:f.read(4*1024*1024),b''):h.update(b)
 return h.hexdigest()
def run(command,log,env=None):
 r=subprocess.run([str(x)for x in command],capture_output=True,text=True,env=env,timeout=600);log.write_text(r.stdout+r.stderr)
 if r.returncode:raise RuntimeError(r.stderr[-6000:])
 return r.stdout
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ('baseline-archive','include','pack','work','report'):p.add_argument('--'+n,type=Path,required=True)
 a=p.parse_args();a.work=a.work.resolve();a.work.mkdir(parents=True,exist_ok=True)
 names=['tests/native_gpu_lighting137.cpp','tests/native_gpu132.cpp','tests/gpu132_egl.h','native/gpu_renderer.cpp','native/gpu_renderer.h']
 files=[ROOT/n for n in names]+list((ROOT/'native/remastered').glob('*.h'))+[Path(__file__)]
 def binding():return {str(f.relative_to(ROOT)):sha(f)for f in files}
 before=binding();assets={str(f.relative_to(a.pack)):sha(f)for f in a.pack.rglob('*')if f.is_file()}
 with zipfile.ZipFile(a.baseline_archive) as z:
  baseline=z.read(next(n for n in z.namelist()if n.endswith('/native/gpu_renderer.cpp')))
 variants={}
 for mode in ('baseline','candidate'):
  stage=a.work/mode
  for f in files:
   d=stage/f.relative_to(ROOT);d.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(f,d)
  if mode=='baseline':(stage/'native/gpu_renderer.cpp').write_bytes(baseline)
  exe=a.work/(mode+'.bin');command=[os.environ.get('CXX','g++'),'-std=c++17','-O2','-pthread','-DUSE_OZONE','-I'+str(a.include),stage/'tests/native_gpu_lighting137.cpp',stage/'native/gpu_renderer.cpp','-l:libGL.so.1','-l:libEGL.so.1','-o',exe]
  run(command,a.work/(mode+'.compile.log'));log=a.work/(mode+'.log');text=run([exe,a.pack.resolve()],log,dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'))
  records=[json.loads(line[5:])for line in text.splitlines()if line.startswith('CASE ')];result=json.loads(next(line[7:]for line in text.splitlines()if line.startswith('RESULT ')));assert result['passed']and len(records)==6
  variants[mode]={'records':records,'result':result,'binarySha256':sha(exe),'logSha256':sha(log)}
 comparisons=[]
 for b,c in zip(variants['baseline']['records'],variants['candidate']['records']):
  for key in ('zoom','lights','terrainDraws','rasterHash','pixels'):assert b[key]==c[key],(key,b,c)
  assert c['litTerrainDraws']<b['litTerrainDraws']
  comparisons.append({'zoomPercent':100//b['zoom'],'lights':b['lights'],'totalTerrainDraws':b['terrainDraws'],'beforeLitDraws':b['litTerrainDraws'],'afterLitDraws':c['litTerrainDraws'],'rasterExact':True,'rasterHash':c['rasterHash']})
 assert before==binding(),'Source changed during GLES comparison'
 assert assets=={str(f.relative_to(a.pack)):sha(f)for f in a.pack.rglob('*')if f.is_file()},'Assets changed'
 report={'passed':True,'sourceSha256':before,'assetSha256':assets,'baselineArchiveSha256':sha(a.baseline_archive),'baselineRendererSha256':hashlib.sha256(baseline).hexdigest(),'comparisons':comparisons,'runs':variants,'hardwarePerformanceEvidence':False,
 'scope':'Production GLES baseline/candidate on Mesa; exact final bytes with actual imported terrain and material sprite art at100/50% zoom,0/1/8 lights, offscreen edge-light influence, material sunlight, shadows, additive/cloak/warp. glGetUniformiv records the real lighting flag after each terrain draw. Fewer lighting-enabled draws prove skipped shader work, not a handset FPS gain. Render target density and world coordinates remain unchanged.'}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
