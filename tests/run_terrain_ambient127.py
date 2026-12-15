#!/usr/bin/env python3
"""Validate installation-backed terrain effects without distributing game assets."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--pack',required=True,type=Path)
    p.add_argument('--captures',required=True,type=Path)
    p.add_argument('--report',type=Path,default=ROOT/'validation/terrain-ambient127.json')
    args=p.parse_args()
    if args.captures.resolve().is_relative_to(ROOT):p.error('Keep game art outside the source tree')
    args.captures.mkdir(parents=True,exist_ok=True)
    compiler=os.environ.get('CXX','g++');unit=ROOT/'tests/native_terrain_ambient127.cpp'
    deps=subprocess.check_output([compiler,'-std=c++17','-MM','-MT','deps',str(unit)],text=True)
    files={Path(s).resolve() for s in shlex.split(deps.replace('\\\n',' ').partition(':')[2])}
    files.update((Path(__file__),ROOT/'patches/native-terrainambient127.patch'))
    def binding():return {str(f.relative_to(ROOT)):sha(f) for f in sorted(files)}
    before=binding()
    assets=sorted(f for f in args.pack.rglob('*') if f.is_file() and any(part in ('tileset','effect','parallax') for part in f.relative_to(args.pack).parts))
    asset_hashes={str(f.relative_to(args.pack)):sha(f) for f in assets}
    runs=[]
    with tempfile.TemporaryDirectory(prefix='terrain127-') as temp:
        for mode,flags in [('optimized',['-O2']),('asan-ubsan',['-O1','-g','-fno-omit-frame-pointer','-fsanitize=address,undefined'])]:
            executable=Path(temp)/mode
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',*flags,str(unit),'-o',str(executable)],check=True)
            env=dict(os.environ)
            # The hosted runner uses ptrace; LeakSanitizer cannot enumerate its threads.
            # Address/undefined checks remain active and halt on the first error.
            if mode=='asan-ubsan':env['ASAN_OPTIONS']='detect_leaks=0:halt_on_error=1';env['UBSAN_OPTIONS']='halt_on_error=1'
            output=subprocess.check_output([executable,args.pack.resolve(),args.captures.resolve()],text=True,timeout=180,env=env)
            result=json.loads(output.splitlines()[-1]);assert result['passed'];runs.append({'mode':mode,'leakDetection':False if mode=='asan-ubsan' else None,**result})
            print(output,end='',flush=True)
    if before!=binding() or asset_hashes!={str(f.relative_to(args.pack)):sha(f) for f in assets}:raise RuntimeError('Terrain inputs changed during validation')
    args.report.parent.mkdir(parents=True,exist_ok=True)
    args.report.write_text(json.dumps({'passed':True,'sourceSha256':before,'assetSha256':asset_hashes,'runs':runs,
        'scope':'All eight authored foliage sets, fixed world placement, bounded work and atlas residency, pause/rewind, creep exclusion, malformed imports, water interpolation and Ashworld masked heat, static Desert tar. Host rendering; physical-device performance is not measured.'},indent=2)+'\n')
    print(args.report)
if __name__=='__main__':main()
