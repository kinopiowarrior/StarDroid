#!/usr/bin/env python3
"""Render eight original campaign tilesets with private classic and HD2 assets."""
import argparse
import json
import os
import shlex
from pathlib import Path
import subprocess
import tempfile
import time
from run_hd2_live import sha

ROOT=Path(__file__).resolve().parents[1]

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',required=True,type=Path,help='Five original MPQ files')
    p.add_argument('--pack',required=True,type=Path,help='Private imported HD2 generation')
    p.add_argument('--captures',required=True,type=Path,help='Private capture directory outside source')
    p.add_argument('--report',type=Path,default=ROOT/'validation/hd2-terrain-live126.json')
    args=p.parse_args()
    if args.captures.resolve().is_relative_to(ROOT):p.error('Keep game art outside the source tree')
    args.captures.mkdir(parents=True,exist_ok=True)
    native=ROOT/'native-engine'
    cxx=os.environ.get('CXX','g++')
    flags=['-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI',
           '-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
           *['-I'+str(native/x) for x in ('','ui','web')]]
    translation_units=[ROOT/'tests/native_hd2_terrain_live.cpp',ROOT/'native/generated/wasm_backend.cpp']
    # Bind the files the host compiler actually includes. Android-only CASC
    # and WebM translation units are covered by their own tests, not this run.
    dependencies=set()
    for command in ([cxx,*flags,'-MM','-MT','terrain-deps',*translation_units],
                    ['gcc','-MM','-MT','smacker-deps',ROOT/'vendor/libsmacker/smacker.c']):
        text=subprocess.check_output([str(x) for x in command],text=True,cwd=ROOT)
        for line in text.replace('\\\n',' ').splitlines():
            for name in shlex.split(line.partition(':')[2]):
                path=(ROOT/name).resolve()
                if path.is_relative_to(ROOT):dependencies.add(path)
    dependencies.update(ROOT/name for name in ('tests/run_hd2_terrain_live.py','tests/run_hd2_live.py',
                        'scripts/prepare_native.py','patches/native-hd2-terrain126.patch',
                        'patches/native-terrainambient127.patch','patches/native-hd2-lighting127.patch'))
    def binding():
        return {str(path.relative_to(ROOT)):sha(path) for path in sorted(dependencies)}
    bound=binding()
    data={f.name:sha(f) for f in args.data.glob('*.mpq')}
    assets={str(f.relative_to(args.pack)):sha(f) for f in args.pack.rglob('*') if f.is_file() and (
        f.suffix=='.anim' or any(part in f.parts for part in ('tileset','parallax','effect')))}
    steps=[]
    def run(label,command):
        started=time.monotonic()
        proc=subprocess.run([str(x) for x in command],capture_output=True,text=True,timeout=600)
        if proc.returncode:raise RuntimeError(label+' failed:\n'+proc.stdout[-3000:]+'\n'+proc.stderr[-3000:])
        lines=[s for s in proc.stdout.splitlines() if s.startswith('PASS ')]
        steps.append({'name':label,'seconds':round(time.monotonic()-started,2),'results':lines})
        for line in lines:print(line,flush=True)
    with tempfile.TemporaryDirectory(prefix='terrain-live-') as temp:
        work=Path(temp)
        run('compile smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',work/'smacker.o'])
        run('compile host renderer',[cxx,*flags,*translation_units,work/'smacker.o','-o',work/'terrain-live'])
        run('eight authored campaign tilesets',[work/'terrain-live',args.data.resolve(),args.pack.resolve(),args.captures.resolve()])
    if bound!=binding():raise RuntimeError('Native sources changed during live terrain tests')
    if data!={f.name:sha(f) for f in args.data.glob('*.mpq')}:raise RuntimeError('Classic data changed during tests')
    if any(sha(args.pack/name)!=digest for name,digest in assets.items()):raise RuntimeError('HD2 data changed during tests')
    args.report.parent.mkdir(parents=True,exist_ok=True)
    args.report.write_text(json.dumps({'passed':True,'sourceSha256':bound,'classicSha256':data,
        'assetSha256':assets,'steps':steps,'scope':'Actual host native renderer on all8 original mission tilesets, '
        'classic/HD output differences, no simulation mutation, unexplored fog equality. Physical-device performance untested.'},indent=2)+'\n')
    print(args.report)

if __name__=='__main__':main()
