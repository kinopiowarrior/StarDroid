#!/usr/bin/env python3
"""Identical physical viewport, real full-native frames and independent HD box sampling."""
from pathlib import Path
import argparse,hashlib,json,shutil,subprocess,time
from run_hd2_regression130 import instrument
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['source','data','pack','output']:p.add_argument('--'+name,type=Path,required=True)
 p.add_argument('--compile-only',action='store_true');p.add_argument('--run-only',action='store_true');p.add_argument('--zoom-scale',type=int,default=2);a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);s=out/'source';build=out/'build';build.mkdir(exist_ok=True)
 files=[f for folder in ['native','native-engine','vendor']for f in (a.source/folder).rglob('*')if f.is_file()and f.suffix in ['.cpp','.h','.c']]+[a.source/'app/src/main/java/org/openbw/androidtest/Hd2FrameSize.java',a.source/'app/src/main/java/org/openbw/androidtest/NativeSurface.java',a.source/'app/src/main/assets/native/weave.scx']
 bindings={str(f.relative_to(a.source)):sha(f)for f in files};tests={str(f.relative_to(ROOT)):sha(f)for f in [Path(__file__),ROOT/'tests/native_zoom131.cpp',ROOT/'tests/run_hd2_regression130.py',ROOT/'tests/renderer130_stats.h']}
 if not a.run_only:
  if s.exists():shutil.rmtree(s)
  for folder in ['native','native-engine','vendor']:shutil.copytree(a.source/folder,s/folder)
  (s/'tests').mkdir();shutil.copy2(ROOT/'tests/native_zoom131.cpp',s/'tests/native_zoom131.cpp');shutil.copy2(ROOT/'tests/renderer130_stats.h',s/'tests/renderer130_stats.h');instrument(s)
  subprocess.run(['gcc','-O2','-c',str(s/'vendor/libsmacker/smacker.c'),'-o',str(build/'smacker.o')],check=True)
  flags=['-std=c++17','-O2','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-include',str(s/'tests/renderer130_stats.h'),*['-I'+str(s/'native-engine'/d)for d in ['', 'ui','web']]];cmd=['g++',*flags,str(s/'tests/native_zoom131.cpp'),str(s/'native/generated/wasm_backend.cpp'),str(build/'smacker.o'),'-o',str(build/'zoom131')];r=subprocess.run(cmd,capture_output=True,text=True);(build/'compile.log').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr[-6000:]
  assert bindings=={str(f.relative_to(a.source)):sha(f)for f in files};assert tests=={n:sha(ROOT/n)for n in tests}
  (out/'build.json').write_text(json.dumps({'sourceSha256':bindings,'testSha256':tests,'flags':flags,'executableSha256':sha(build/'zoom131'),'compiler':subprocess.check_output(['g++','--version'],text=True).splitlines()[0]},indent=2)+'\n')
 if a.compile_only:return
 meta=json.loads((out/'build.json').read_text());assert sha(build/'zoom131')==meta['executableSha256'];results=[]
 for width,height in [(1040,480),(2080,960)]:
  for effects in [1,0]:
   name=f'{width}x{height}-effects{effects}';dst=out/name;dst.mkdir(exist_ok=True);scale=a.zoom_scale if width==2080 else 2;cmd=[str(build/'zoom131'),str(a.data),str(a.source/'app/src/main/assets/native/weave.scx'),str(a.pack),str(dst),str(width),str(height),str(scale),str(effects)];r=subprocess.run(cmd,capture_output=True,text=True,timeout=900);(dst/'run.log').write_text(r.stdout+r.stderr);assert r.returncode==0,(r.stdout+r.stderr)[-5000:];result=json.loads(next(x[7:]for x in r.stdout.splitlines()if x.startswith('RESULT ')));result.update(scenario=name,captures={f.name:sha(f)for f in dst.glob('*.ppm')},frameTraceSha256=sha(dst/'frames.jsonl'));results.append(result);print(name,result['meanDrawMs'],result['p95DrawMs'],flush=True)
 meta.update(results=results,classicSha256={f.name:sha(f)for f in a.data.glob('*.mpq')},assetsSha256={str(f.relative_to(a.pack)):sha(f)for f in a.pack.rglob('*')if f.is_file()},scope='Host full native frame CPU; same2080x960 physical viewport with logical1040x480 at100% and2080x960 at50%. Independent presentation oracle averages four final HD samples with(sum+2)/4, then masks rows at752 to match the unconditional Android HUD clip. GPU Canvas performance is not measured; The1x native box filter is intentional; default prior Canvas presentation was bilinear (nearest when SmoothGraphics was off), and byte-exact old Canvas output is not asserted.')
 (out/'results.json').write_text(json.dumps(meta,indent=2)+'\n')
if __name__=='__main__':main()
