#!/usr/bin/env python3
"""Compare authored Classic stars through real CPU and GLES compositors."""
from pathlib import Path
import argparse,hashlib,json,os,shlex,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def block(text,token):
 start=text.index(token);at=text.index('{',start);level=1;end=at+1
 while level:level+=(text[end]=='{')-(text[end]=='}');end+=1
 return text[start:end]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--spk',type=Path,required=True);p.add_argument('--include',type=Path,default=ROOT/'build-native/lighting151/include');a=p.parse_args();out=ROOT/'build-native/stars-gpu157';out.mkdir(parents=True,exist_ok=True)
 ui=ROOT/'native-engine/ui/ui.h';template=ROOT/'tests/stars_gpu157.cpp.in';u=ui.read_text();part=block(u,'inline void put_indexed(')+'\n'+block(u,'inline void fill_indexed(')
 source=out/'stars_gpu157.cpp';source.write_text(template.read_text().replace('/* INDEXED_WRITES */',part));exe=out/'stars-gpu157'
 cxx=os.environ.get('CXX','g++');flags=['-std=c++17','-O2','-g0','-pthread','-DUSE_OZONE','-I'+str(a.include.resolve()),'-I'+str(ROOT/'tests')];units=[source,ROOT/'native/gpu_renderer.cpp'];deps={Path(__file__).resolve(),ui,template,ROOT/'patches/native-stars157.patch',ROOT/'scripts/prepare_native.py'}
 raw=subprocess.check_output([cxx,*flags,'-MM','-MT','deps',*map(str,units)],text=True,cwd=ROOT)
 for line in raw.replace('\\\n',' ').splitlines():
  for name in shlex.split(line.partition(':')[2]):
   f=(ROOT/name).resolve()
   if f!=source:deps.add(f)
 def binding():return {str(f.relative_to(ROOT)):sha(f)for f in sorted(deps)if f.is_relative_to(ROOT)}
 before=binding();start=time.monotonic();build=subprocess.run([cxx,*flags,*map(str,units),'-l:libGL.so.1','-l:libEGL.so.1','-o',str(exe)],capture_output=True,text=True,cwd=ROOT);(out/'compile.log').write_text(build.stdout+build.stderr)
 if build.returncode:raise RuntimeError(build.stderr[-10000:])
 run=subprocess.run([str(exe),str(a.spk.resolve())],capture_output=True,text=True,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'),timeout=120,cwd=ROOT);(out/'run.log').write_text(run.stdout+run.stderr)
 if run.returncode:raise RuntimeError(run.stdout[-4000:]+run.stderr[-4000:])
 result=json.loads(next(line[7:]for line in run.stdout.splitlines()if line.startswith('RESULT ')));assert result['passed'] and result['cases']==8 and result['negativeControls']==2;assert before==binding(),'Sources changed during GPU validation'
 report={'passed':True,'sourceSha256':before,'generatedSourceSha256':sha(source),'executableSha256':sha(exe),'logSha256':sha(out/'run.log'),'originalSpkSha256':sha(a.spk),'indexedWritesSha256':hashlib.sha256(part.encode()).hexdigest(),'seconds':time.monotonic()-start,'result':result,'scope':'Production ClassicStars157 parser/draw with original 425-star SPK and exact production indexed writes, actual CPU DetailPlane and real GLES renderer. Independent raw-SPK raster oracle covers camera parallax, large zoomed-out logical view, negative/edge cameras, padding, synthetic terrain opacity, foreground, fog, backend resizing and HD-to-Classic transition. Missing-star negative control fails both backends.','limits':['Original SPK artwork with synthetic palette/terrain/fog geometry, not a full mission capture.','Mesa software GLES correctness only; no physical Android driver or phone performance claim.']}
 (ROOT/'validation/stars-gpu157.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(result))
if __name__=='__main__':main()
