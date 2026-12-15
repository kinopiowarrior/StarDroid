#!/usr/bin/env python3
"""Check production placement-cell overlays with real Mesa GLES and CPU HD."""
from pathlib import Path
import argparse,hashlib,json,os,re,shlex,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def block(text,token):
 start=text.index(token);at=text.index('{',start);level=1;end=at+1
 while level:
  level+=(text[end]=='{')-(text[end]=='}');end+=1
 return text[start:end]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--include',type=Path,default=ROOT/'build-native/lighting151/include');p.add_argument('--output',type=Path,default=ROOT/'build-native/placement-gpu156');p.add_argument('--report',type=Path,default=ROOT/'validation/placement-gpu156.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 sandbox=ROOT/'native-engine/web/sandbox.h';ui=ROOT/'native-engine/ui/ui.h';template=ROOT/'tests/placement_gpu156.cpp.in'
 s=sandbox.read_text();u=ui.read_text()
 parts={'/* INDEXED_WRITES */':block(u,'inline void put_indexed(')+'\n'+block(u,'inline void fill_indexed('),'/* TILE_MASK */':block(s,'    struct PlacementTiles156 {')+';','/* LINE_RECTANGLE */':block(u,'\tvoid line_rectangle('),'/* DRAW_TILES */':block(s,'    void draw_placement_tiles156(')}
 text=template.read_text()
 for token,value in parts.items():assert text.count(token)==1;text=text.replace(token,value)
 source=out/'placement_gpu156.cpp';source.write_text(text);exe=out/'placement-gpu156'
 compiler=os.environ.get('CXX','g++');flags=['-std=c++17','-O2','-g0','-pthread','-DUSE_OZONE','-I'+str(a.include.resolve()),'-I'+str(ROOT/'tests')]
 units=[source,ROOT/'native/gpu_renderer.cpp'];dependencies={Path(__file__).resolve(),sandbox,ui,template,ROOT/'patches/native-placement156.patch',ROOT/'scripts/prepare_native.py'}
 raw=subprocess.check_output([compiler,*flags,'-MM','-MT','deps',*map(str,units)],text=True,cwd=ROOT)
 for line in raw.replace('\\\n',' ').splitlines():
  for name in shlex.split(line.partition(':')[2]):
   f=(ROOT/name).resolve()
   if f!=source:dependencies.add(f)
 def binding():return {str(f.relative_to(ROOT)):sha(f) for f in sorted(dependencies) if f.is_relative_to(ROOT)}
 before=binding();start=time.monotonic();r=subprocess.run([compiler,*flags,*map(str,units),'-l:libGL.so.1','-l:libEGL.so.1','-o',str(exe)],capture_output=True,text=True,cwd=ROOT);(out/'compile.log').write_text(r.stdout+r.stderr)
 if r.returncode:raise RuntimeError(r.stderr[-8000:])
 compile_seconds=time.monotonic()-start;start=time.monotonic();r=subprocess.run([str(exe)],capture_output=True,text=True,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'),timeout=120);(out/'run.log').write_text(r.stdout+r.stderr)
 if r.returncode:raise RuntimeError(r.stdout[-4000:]+r.stderr[-4000:])
 result=json.loads(next(line[7:]for line in r.stdout.splitlines()if line.startswith('RESULT ')));assert result['passed'] and result['cases']==40 and result['negativeControls']==2
 assert before==binding(),'Sources changed during GPU validation'
 report={'passed':True,'sourceSha256':before,'generatedSourceSha256':sha(source),'executableSha256':sha(exe),'logSha256':sha(out/'run.log'),'extractedProductionSha256':{key:hashlib.sha256(value.encode()).hexdigest()for key,value in parts.items()},'compileSeconds':compile_seconds,'runSeconds':time.monotonic()-start,'result':result,'scope':'Exact production PlacementTiles156, draw_placement_tiles156, line_rectangle and indexed write helpers compiled over production CPU DetailPlane and real GLES gpu_renderer; original game files are not needed. Forty full-frame comparisons cover Classic/HD, clear/partial/moving/all-blocked masks, cleared-red recovery with stationary cursor, padded rows, edge and HUD clipping, synthetic opaque terrain and translucent HD ghost. Independent palette/hatch oracle checks every output pixel; missing coverage retirement is detected in both backends.','limits':['Synthetic masks and imagery; this test validates rendering and HD coverage ordering, not engine obstruction classification.','Mesa software GLES correctness only; no physical Android driver or phone performance claim.']}
 a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(result))
if __name__=='__main__':main()
