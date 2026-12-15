#!/usr/bin/env python3
"""Read-only observer winner metadata against production engine types and external data."""
from pathlib import Path
import argparse,hashlib,json,os,shlex,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--development',action='store_true');a=p.parse_args()
 out=ROOT/'build-native/observer-stats159';out.mkdir(parents=True,exist_ok=True)
 subprocess.run(['python3',ROOT/'tests/create_observer159.py',out/'maps'],check=True,capture_output=True)
 (out/'runtime').mkdir(exist_ok=True)
 flags=['-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d)for d in ('','ui','web')]]
 cxx=os.environ.get('CXX','g++');units=[ROOT/'tests/native_observer_results163.cpp',ROOT/'native/generated/wasm_backend.cpp']
 deps={Path(__file__).resolve(),ROOT/'patches/native-observer-results163.patch',ROOT/'scripts/prepare_native.py',ROOT/'vendor/libsmacker/smacker.c',ROOT/'tests/create_observer159.py',ROOT/'tests/create_ums_fixtures89.py'}
 raw=subprocess.check_output([cxx,*flags,'-MM','-MT','deps',*map(str,units)],text=True,cwd=ROOT)
 for line in raw.replace('\\\n',' ').splitlines():
  for name in shlex.split(line.partition(':')[2]):deps.add((ROOT/name).resolve())
 before={str(f.relative_to(ROOT)):sha(f)for f in deps if f.is_relative_to(ROOT)}
 translated=[]
 for i,u in enumerate(units):
  path=out/f'input{i}.ii';subprocess.run([cxx,*flags,'-E',u,'-o',path],check=True);translated.append(path)
 subprocess.run(['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],check=True)
 start=time.monotonic()
 with (out/'compile.log').open('w')as log:
  build=subprocess.run(['flock','/tmp/stardroid-compile163.lock',cxx,'-std=c++17','-O0','-g0','-pthread',*translated,out/'smacker.o','-o',out/'results163'],stdout=log,stderr=subprocess.STDOUT)
 if build.returncode:raise RuntimeError((out/'compile.log').read_text()[-8000:])
 run=subprocess.run([out/'results163',a.data.resolve(),out/'maps'],cwd=out/'runtime',text=True,capture_output=True);(out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr);run.check_returncode()
 changed=[name for name,h in before.items()if sha(ROOT/name)!=h]
 if a.development:
  print('Development pass; current-source changes:',changed);return
 assert not changed,'Production source changed during run: '+repr(changed)
 result=json.loads(next(s[7:]for s in run.stdout.splitlines()if s.startswith('RESULT ')))
 report={'passed':True,'build':163,'result':result,'checks':result['checks'],'cases':result['cases'],'worldUnchanged':result['worldUnchanged'],'rngUnchanged':result['rngUnchanged'],'outgoingUnchanged':result['outgoingUnchanged'],'sourceSha256':before,'seconds':time.monotonic()-start,'executableSha256':sha(out/'results163'),'privateDataSha256':{n:sha(a.data/n)for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')},'scope':'Compiled production observer end predicate and score header against original external data and generated maps: all nine race pairings with each elimination winner, eight slots, mutually allied survivors, one-way alliances, active enemies, defeat/leave, no survivors, unset events and ordinary matches; synchronized world/RNG/outgoing inputs unchanged by repeated score reads.','limits':['Native state is deliberately constructed; not a physical Android UI run.']}
 (ROOT/'validation/observer-results163.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
