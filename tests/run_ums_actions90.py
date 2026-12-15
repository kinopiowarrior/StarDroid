#!/usr/bin/env python3
"""Run real native cargo-trigger and color regressions; game archives stay external."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, subprocess
root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--data', type=Path, required=True)
parser.add_argument('--engine-dir', type=Path, default=root/'native-engine')
parser.add_argument('--skip-build', action='store_true')
args = parser.parse_args()
stage = args.engine_dir.resolve()
out = root/'build-native/host'
out.mkdir(parents=True, exist_ok=True)
def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()
def hashes():
    inputs = [root/'tests/native_ums_actions90.cpp', root/'tests/native_ums_colors90.cpp', root/'tests/native_ums_triggers89.cpp', root/'native/runtime.cpp', root/'native/save_state.h', root/'native/generated/wasm_main.cpp', root/'native/generated/wasm_backend.cpp', root/'patches/native-ums-actions90.patch', root/'patches/native-ums-colors90.patch', stage/'bwgame.h', stage/'web/campaign.h', stage/'ui/ui.h']
    return {str(p.relative_to(root)): digest(p) for p in inputs}
before = hashes()
smacker = out/'smacker-actions90.o'
if not args.skip_build:
    subprocess.run(['gcc', '-O2', '-c', str(root/'vendor/libsmacker/smacker.c'), '-o', str(smacker)], check=True)
results=[]
for name in ['actions90', 'colors90']:
    binary = out/('native-ums-'+name)
    if not args.skip_build:
        subprocess.run([os.environ.get('CXX','g++'), '-std=c++17', '-O0', '-g1', '-rdynamic', '-pthread', '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER', *['-I'+str(x) for x in [stage, stage/'ui', stage/'web']], str(root/('tests/native_ums_'+name+'.cpp')), str(root/'native/generated/wasm_backend.cpp'), str(smacker), '-o', str(binary)], check=True)
    run = subprocess.run([str(binary), str(args.data.resolve())], cwd=root, capture_output=True, text=True, timeout=180)
    print(run.stdout+run.stderr, end='', flush=True)
    results.append({'test':name, 'passed':run.returncode==0, 'exitCode':run.returncode, 'binarySha256':digest(binary), 'stdout':run.stdout, 'stderr':run.stderr})
unchanged = before == hashes()
report = {'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(), 'passed':unchanged and all(r['passed'] for r in results), 'sourceUnchangedDuringRun':unchanged, 'scope':'Real host runtime with caller-owned game files: cargo action targeting, KillAt counts, elevation, invincibility, raw COLR fallback rendering and save/load. Not device or full original-engine parity.', 'sources':before, 'results':results}
(root/'validation/ums-actions-colors90.json').write_text(json.dumps(report, indent=2)+'\n')
if not report['passed']:
    raise SystemExit(1)
