#!/usr/bin/env python3
"""Compile and exercise the exact bundled CC0 feature labs with caller MPQs."""
from pathlib import Path
import argparse, hashlib, json, subprocess, sys
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('core',type=Path);p.add_argument('--fast',action='store_true');a=p.parse_args()
subprocess.run([sys.executable,str(ROOT/'scripts/prepare_native.py')],cwd=ROOT,check=True)
paths=sorted([*ROOT.joinpath('native').rglob('*.cpp'),*ROOT.joinpath('native').rglob('*.h'),
              *ROOT.joinpath('patches').glob('*.patch'),ROOT/'tests/native_ums_labs90.cpp',
              ROOT/'tests/create_ums_fixtures90.py',ROOT/'app/src/main/assets/ums/StarDroid_UmsNamesTextCarrierLab.scx',
              ROOT/'app/src/main/assets/ums/StarDroid_UmsLightsStackingLab.scx'])
def hashes():return {x.relative_to(ROOT).as_posix():hashlib.sha256(x.read_bytes()).hexdigest() for x in paths}
before=hashes()
command=[sys.executable,str(ROOT/'tests/build_native_host.py'),'ums_labs90','--skip-prepare']
if a.fast:command.append('--fast')
subprocess.run(command,cwd=ROOT,check=True)
binary=ROOT/'build-native/host/native-ums_labs90'
result=subprocess.run([str(binary),str(a.core.resolve())],cwd=ROOT,capture_output=True,text=True)
print(result.stdout+result.stderr,end='')
if before!=hashes():raise RuntimeError('Native input files changed during validation; rerun')
report={'passed':result.returncode==0,'scope':'Exact APK-bundled original CC0 scenarios on production native host; no Android device',
        'sourceSha256':before,'binarySha256':hashlib.sha256(binary.read_bytes()).hexdigest(),
        'output':result.stdout+result.stderr,'returncode':result.returncode}
(ROOT/'validation/ums-feature-labs90.json').write_text(json.dumps(report,indent=2)+'\n')
result.check_returncode()
