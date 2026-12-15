#!/usr/bin/env python3
"""Run real native UMS actions against caller-owned game archives."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, subprocess
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser()
p.add_argument('--data',type=Path,required=True)
p.add_argument('--engine-dir',type=Path,default=root/'native-engine')
p.add_argument('--skip-build',action='store_true')
args=p.parse_args();stage=args.engine_dir.resolve()
out=root/'build-native/host';out.mkdir(parents=True,exist_ok=True)
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def hashes():
    inputs=[root/'tests/native_ums_actions91.cpp',root/'tests/native_ums_triggers89.cpp',root/'native/runtime.cpp',root/'native/save_state.h',root/'native/generated/wasm_main.cpp',root/'native/generated/wasm_backend.cpp',root/'patches/native-ums-actions91.patch',stage/'bwgame.h',stage/'web/campaign.h']
    return {str(path.relative_to(root)):digest(path) for path in inputs}
before=hashes();smacker=out/'smacker-actions91.o';binary=out/'native-ums-actions91'
if not args.skip_build:
    subprocess.run(['gcc','-O2','-c',str(root/'vendor/libsmacker/smacker.c'),'-o',str(smacker)],check=True)
    subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-O0','-g1','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(x) for x in [stage,stage/'ui',stage/'web']],str(root/'tests/native_ums_actions91.cpp'),str(root/'native/generated/wasm_backend.cpp'),str(smacker),'-o',str(binary)],check=True)
run=subprocess.run([str(binary),str(args.data.resolve())],cwd=root,capture_output=True,text=True,timeout=180)
print(run.stdout+run.stderr,end='',flush=True)
unchanged=before==hashes()
report={'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'passed':unchanged and run.returncode==0,'sourceUnchangedDuringRun':unchanged,'scope':'Real host runtime: global boards and divergent legacy saves, action57 global allied-victory mode, outgoing player groups, both Create actions, force initialization, one-target Doodad State and save continuation. Caller-owned archives; not original-engine differential or physical-device validation.','sources':before,'binarySha256':digest(binary),'exitCode':run.returncode,'stdout':run.stdout,'stderr':run.stderr}
(root/'validation/ums-actions91.json').write_text(json.dumps(report,indent=2)+'\n')
if not report['passed']:raise SystemExit(1)
