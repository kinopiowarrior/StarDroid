#!/usr/bin/env python3
"""Real native custom-color setup/save/replay test; needs caller game archives."""
from pathlib import Path
import argparse,hashlib,json,os,subprocess
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--engine-dir',type=Path,default=root/'native-engine');p.add_argument('--runtime-dir',type=Path,default=root/'native');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
engine=a.engine_dir.resolve();runtime=a.runtime_dir.resolve();out=root/'build-native/lobby-colors93';out.mkdir(parents=True,exist_ok=True);binary=out/'native-lobby-colors93';smacker=out/'smacker.o'
def digest(f):return hashlib.sha256(f.read_bytes()).hexdigest()
files=[Path(__file__),root/'tests/native_lobby_colors93.cpp',*sorted(runtime.rglob('*.h')),*sorted(runtime.rglob('*.cpp')),*sorted(engine.glob('*.h')),*sorted((engine/'ui').glob('*.h')),*sorted((engine/'web').glob('*.h'))]
def hashes():return {os.path.relpath(f,root):digest(f) for f in files}
before=hashes();inputs=[a.data/n for n in ['STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq']]+[root/'app/src/main/assets/native/weave.scx',root/'app/src/main/assets/ums/EclecticDefense_v1.scx'];inputhashes={str(f):digest(f) for f in inputs}
translation=out/'native_lobby_colors93.cpp';translation.write_text((root/'tests/native_lobby_colors93.cpp').read_text().replace('#include "../native/runtime.cpp"','#include "'+str(runtime/'runtime.cpp')+'"'))
commands=[['gcc','-O2','-c',str(root/'vendor/libsmacker/smacker.c'),'-o',str(smacker)],[os.environ.get('CXX','g++'),'-std=c++17','-O0','-g1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(d) for d in [engine,engine/'ui',engine/'web']],str(translation),str(runtime/'generated/wasm_backend.cpp'),str(smacker),'-o',str(binary)]]
if not a.skip_build:
 for cmd in commands:subprocess.run(cmd,cwd=root,check=True)
r=subprocess.run([str(binary),str(a.data.resolve()),str(inputs[-2]),str(inputs[-1])],cwd=root,capture_output=True,text=True,timeout=180);print(r.stdout+r.stderr,end='');(out/'native.log').write_text(r.stdout+r.stderr)
after=hashes();unchanged=before==after and inputhashes=={str(f):digest(f) for f in inputs};passed=r.returncode==0 and unchanged
(root/'validation/lobby-colors-native93.json').write_text(json.dumps({'passed':passed,'physicalAndroid':False,'sourceUnchangedDuringRun':before==after,'callerInputsUnchangedDuringRun':inputhashes=={str(f):digest(f) for f in inputs},'output':r.stdout+r.stderr,'buildCommands':commands,'buildSkipped':a.skip_build,'sourceSha256':after,'inputSha256':inputhashes,'binarySha256':digest(binary)},indent=2)+'\n')
if not passed:raise SystemExit(1)
