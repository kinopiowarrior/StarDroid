#!/usr/bin/env python3
"""Real owned-cloak rendering, point/click/box input and enemy detection boundaries."""
from pathlib import Path
import argparse,hashlib,json,subprocess,shutil
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['data','pack','output']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--compile-only',action='store_true');p.add_argument('--run-only',action='store_true');p.add_argument('--report',type=Path,default=ROOT/'validation/cloak-renderer131.json');a=p.parse_args();out=a.output;out.mkdir(parents=True,exist_ok=True)
 sources=[f for d in ['native','native-engine','vendor']for f in (ROOT/d).rglob('*')if f.is_file()and f.suffix in ['.cpp','.h','.c']]+[ROOT/'tests/native_cloak131.cpp',ROOT/'tests/native_hd2_regression130.cpp',ROOT/'tests/renderer130_stats.h',Path(__file__)]
 bindings={str(f.relative_to(ROOT)):sha(f)for f in sources}
 if not a.run_only:
  subprocess.run(['gcc','-O2','-c',str(ROOT/'vendor/libsmacker/smacker.c'),'-o',str(out/'smacker.o')],check=True)
  cmd=['g++','-std=c++17','-O2','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-include',str(ROOT/'tests/renderer130_stats.h'),*['-I'+str(ROOT/'native-engine'/d)for d in ['','ui','web']],str(ROOT/'tests/native_cloak131.cpp'),str(ROOT/'native/generated/wasm_backend.cpp'),str(out/'smacker.o'),'-o',str(out/'cloak131')];r=subprocess.run(cmd,capture_output=True,text=True);(out/'compile.log').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr[-4000:];assert bindings=={str(f.relative_to(ROOT)):sha(f)for f in sources};(out/'build.json').write_text(json.dumps({'sourceSha256':bindings,'executableSha256':sha(out/'cloak131')},indent=2)+'\n')
 if a.compile_only:return
 meta=json.loads((out/'build.json').read_text());assert meta['executableSha256']==sha(out/'cloak131');captures=out/'captures';cmd=[str(out/'cloak131'),str(a.data),str(ROOT/'app/src/main/assets/native/weave.scx'),str(a.pack),str(captures),'check'];r=subprocess.run(cmd,capture_output=True,text=True,timeout=300);(out/'run.log').write_text(r.stdout+r.stderr);assert r.returncode==0,(r.stdout+r.stderr)[-7000:];result=json.loads(next(x[7:]for x in r.stdout.splitlines()if x.startswith('RESULT ')));cases=[json.loads(x[5:])for x in r.stdout.splitlines()if x.startswith('CASE ')];result.update(**meta,cases=cases,capturesSha256={f.name:sha(f)for f in captures.glob('*.ppm')},physicalAndroidTested=False,scope='Actual engine, game assets, fully cloaked DT/Ghost/Wraith/Observer and Arbiter aura; both Classic and HD renderers plus real point/click/drag events. Enemy detected/undetected/fog selection boundaries remain enforced. Classic-to-HD screenshot differences are intentional half-opacity art restoration; no frame-rate claim.');a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({'passed':result['passed'],'checks':result['checks'],'cases':len(cases)}))
if __name__=='__main__':main()
