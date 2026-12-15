#!/usr/bin/env python3
"""Verify controller's existing native op33 selection path against local owned data."""
from pathlib import Path
import argparse,hashlib,json,subprocess
r=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--engine',type=Path,required=True);p.add_argument('--data',type=Path,required=True)
p.add_argument('--report',type=Path,required=True);p.add_argument('--skip-build',action='store_true');a=p.parse_args()
b=r/'build-native/gamepad-native143';b.mkdir(parents=True,exist_ok=True)
engine=a.engine.resolve();data=a.data.resolve()
if not a.skip_build:
 subprocess.run(['gcc','-O2','-c',str(r/'vendor/libsmacker/smacker.c'),'-o',str(b/'smacker.o')],check=True)
 cmd=['g++','-std=c++17','-O0','-g0','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
 cmd+=['-I'+str(d)for d in [engine,engine/'ui',engine/'web']]
 cmd += [str(r/'tests/native_gamepad143.cpp'),str(r/'native/generated/wasm_backend.cpp'),str(b/'smacker.o'),'-o',str(b/'test')]
 subprocess.run(cmd,check=True)
run=subprocess.run([str(b/'test'),str(data)],cwd=r,text=True,capture_output=True)
print(run.stdout+run.stderr,end='')
paths=[r/'tests/native_gamepad143.cpp',r/'tests/run_gamepad_native143.py',r/'native/runtime.cpp',r/'native/generated/wasm_backend.cpp']
a.report.parent.mkdir(parents=True,exist_ok=True)
a.report.write_text(json.dumps({'passed':run.returncode==0,'physicalAndroid':False,'scope':'Host native integration against local user-owned game data; actual pointer bridge and selection code','result':run.stdout.strip(),'errors':run.stderr.strip(),'sourceSha256':{str(f.relative_to(r)):hashlib.sha256(f.read_bytes()).hexdigest()for f in paths}},indent=2)+'\n')
run.check_returncode()
