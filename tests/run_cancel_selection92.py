#!/usr/bin/env python3
"""Exercise real construction/cancel commands with caller-supplied core MPQs."""
from pathlib import Path
import argparse,hashlib,json,os,subprocess
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--data',type=Path,required=True);p.add_argument('--engine-dir',type=Path,default=root/'native-engine');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
stage=a.engine_dir.resolve();out=root/'build-native/ums-cancel92';out.mkdir(parents=True,exist_ok=True)
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
inputs=[Path(__file__),root/'tests/native_cancel_selection92.cpp',root/'tests/native_ums_triggers89.cpp',root/'patches/native-cancel-selection92.patch',root/'native/runtime.cpp',root/'native/save_state.h',root/'native/generated/wasm_main.cpp',root/'native/generated/wasm_backend.cpp',stage/'bwgame.h',stage/'web/sandbox.h',stage/'actions.h']
def hashes():return {os.path.relpath(f,root):digest(f) for f in inputs}
before=hashes();exe=out/'native-cancel-selection92';smacker=out/'smacker.o'
if not a.skip_build:
 subprocess.run(['gcc','-O2','-c',str(root/'vendor/libsmacker/smacker.c'),'-o',str(smacker)],check=True)
 subprocess.run(['g++','-std=c++17','-O0','-g1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(x) for x in [stage,stage/'ui',stage/'web']],str(root/'tests/native_cancel_selection92.cpp'),str(root/'native/generated/wasm_backend.cpp'),str(smacker),'-o',str(exe)],check=True)
r=subprocess.run([str(exe),str(a.data.resolve())],cwd=root,capture_output=True,text=True,timeout=240)
print(r.stdout+r.stderr,end='',flush=True)
after=hashes();passed=r.returncode==0 and before==after
report={'passed':passed,'buildSkipped':a.skip_build,'sourceUnchangedDuringRun':before==after,'sources':before,'binarySha256':digest(exe),'scope':'Real production construction/cancel commands and local selection arrays; no Android device rendering.','returncode':r.returncode,'output':r.stdout+r.stderr}
(root/'validation/cancel-selection92.json').write_text(json.dumps(report,indent=2)+'\n')
if not passed:raise SystemExit(1)
