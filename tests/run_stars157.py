#!/usr/bin/env python3
"""Check Classic stars using a private original SPK/demo MPQ and actual runtime."""
from pathlib import Path
import argparse,hashlib,json,os,shlex,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--spk',type=Path,required=True);p.add_argument('--mpq',type=Path,required=True);a=p.parse_args();out=ROOT/'build-native/stars157';out.mkdir(parents=True,exist_ok=True)
 flags=['-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d)for d in ('','ui','web')]]
 cxx=os.environ.get('CXX','g++');units=[ROOT/'tests/native_stars157.cpp',ROOT/'native/generated/wasm_backend.cpp'];deps={Path(__file__).resolve(),ROOT/'vendor/libsmacker/smacker.c',ROOT/'patches/native-stars157.patch',ROOT/'scripts/prepare_native.py'}
 raw=subprocess.check_output([cxx,*flags,'-MM','-MT','deps',*map(str,units)],text=True,cwd=ROOT)
 for line in raw.replace('\\\n',' ').splitlines():
  for name in shlex.split(line.partition(':')[2]):deps.add((ROOT/name).resolve())
 def binding():return {str(f.relative_to(ROOT)):sha(f)for f in sorted(deps)if f.is_relative_to(ROOT)}
 before=binding();start=time.monotonic();subprocess.run(['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],check=True)
 build=subprocess.run([cxx,*flags,*units,out/'smacker.o','-o',out/'stars157'],capture_output=True,text=True,cwd=ROOT);(out/'compile.log').write_text(build.stdout+build.stderr)
 if build.returncode:raise RuntimeError(build.stderr[-10000:])
 run=subprocess.run([out/'stars157',a.spk.resolve(),a.mpq.resolve()],text=True,capture_output=True,cwd=ROOT);(out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr);run.check_returncode();assert before==binding(),'Sources changed during run'
 result=json.loads(next(s[7:]for s in run.stdout.splitlines()if s.startswith('RESULT ')))
 report={'passed':True,'result':result,'sourceSha256':before,'seconds':time.monotonic()-start,'executableSha256':sha(out/'stars157'),'privateInputSha256':{'originalSPK':sha(a.spk),'originalDemoMPQ':sha(a.mpq)},'scope':'Original 425-star SPK decoded from original demo mounted through the actual MPQ reader; production draw_tiles tests zero-key terrain preservation, different tilesets, HD/SD route switching, and production draw_fog concealment. Parser truncation/corruption/aliased-image draw-work bounds, camera movement/repeat/clipping/padding/negative/extreme offsets. No original game files are distributed.','limits':['Synthetic platform terrain and fog map; full original mission and platform tileset not present.','CPU runtime checks; real GPU composition is tested separately.','No physical Android playthrough or phone performance claim.']}
 (ROOT/'validation/stars157.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(result))
if __name__=='__main__':main()
