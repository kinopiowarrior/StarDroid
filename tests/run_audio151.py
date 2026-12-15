#!/usr/bin/env python3
"""Compile synthetic production allocator/event regressions without game data."""
from pathlib import Path
import subprocess, json, hashlib, time, os
root=Path(__file__).resolve().parents[1];out=root/'build-native/audio151';out.mkdir(parents=True,exist_ok=True)
flags=['-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(root/'native-engine'/d) for d in ('','ui','web')]]
subprocess.run(['gcc','-O2','-c',root/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],check=True)
start=time.monotonic();build=subprocess.run([os.environ.get('CXX','g++'),*flags,root/'tests/native_audio151.cpp',root/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'audio151'],text=True,capture_output=True)
(out/'compile.log').write_text(build.stdout+build.stderr)
if build.returncode:raise RuntimeError(build.stderr[-6000:])
run=subprocess.run([out/'audio151'],text=True,capture_output=True);print(run.stdout+run.stderr);run.check_returncode()
mixer=out/'mixer151'
subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-O2','-pthread',root/'tests/native_mixer151.cpp','-o',mixer],check=True)
mixed=subprocess.run([mixer],text=True,capture_output=True);print(mixed.stdout+mixed.stderr);mixed.check_returncode()
files=['tests/native_mixer151.cpp','tests/native_audio151.cpp','tests/run_audio151.py','patches/native-audio151.patch','native/audio.h','native/save_state.h']
(root/'validation/audio151.json').write_text(json.dumps({'passed':True,'scope':'Synthetic original allocator, mixer and event callbacks. No original audio files or phone tests.','checks':run.stdout.splitlines(),'mixerComparisonsAndBenchmark':mixed.stdout.splitlines(),'seconds':time.monotonic()-start,'sha256':{p:hashlib.sha256((root/p).read_bytes()).hexdigest() for p in files}},indent=2)+'\n')
