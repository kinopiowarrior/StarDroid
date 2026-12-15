#!/usr/bin/env python3
"""Validate private HD2 tilesets, bounded caching and ordered terrain compositing."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCES = ['native/remastered/assets.h', 'native/remastered/runtime.h',
           'native/remastered/compositor.h', 'native/remastered/terrain.h',
           'native/remastered/terrain_foliage.h', 'native/remastered/lighting.h',
           'native/remastered/gpu_scene.h', 'native/remastered/memory_policy133.h', 'native/remastered/geometry.h',
           'native/remastered/catalog.h',
           'patches/native-hd2-terrain126.patch', 'tests/native_hd2_terrain.cpp',
           'tests/run_hd2_terrain.py']

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pack', required=True, type=Path, help='Imported generation with hd2/tileset directory')
    parser.add_argument('--cxx', default=os.environ.get('CXX', 'g++'))
    parser.add_argument('--captures', type=Path, help='Optional private directory for tileset PPM captures')
    parser.add_argument('--report', type=Path, default=ROOT/'validation/hd2-terrain126.json')
    args = parser.parse_args()
    if args.captures and args.captures.resolve().is_relative_to(ROOT):
        parser.error('Keep game artwork outside the source tree')
    sources = {n: sha(ROOT/n) for n in SOURCES}
    files = sorted(f for f in (args.pack/'hd2/tileset').glob('*') if f.is_file() and f.suffix != '.anim')
    files += [args.pack/'hd2'/name for name in (
        'effect/water_normal_1.dds.grp','effect/water_normal_2.dds.grp', 'effect/noise.dds',
        'parallax/star.dds.grp','parallax/star.spk')]
    files += sorted((args.pack/'tileset').glob('*.fol')) + [args.pack/'tileset/foliage.bin', args.pack/'hd2/tileset/foliage.anim']
    inputs = {str(p.relative_to(args.pack)): sha(p) for p in files}
    with tempfile.TemporaryDirectory(prefix='hd2-terrain-') as directory:
        work = Path(directory); exe = work/'terrain-test'
        subprocess.run([args.cxx,'-std=c++17','-O2','-Wall','-Wextra','-Werror',
                        ROOT/'tests/native_hd2_terrain.cpp','-o',exe],check=True)
        output = args.captures or work
        output.mkdir(parents=True,exist_ok=True)
        result = json.loads(subprocess.check_output([exe,args.pack.resolve(),output.resolve()],text=True,timeout=240))
    if sources != {n:sha(ROOT/n) for n in SOURCES} or inputs != {str(p.relative_to(args.pack)):sha(p) for p in files}:
        raise RuntimeError('Terrain test inputs changed during run')
    assert result['passed'] and result['tilesets']==8 and result['decodedFrames']>50000
    args.report.parent.mkdir(parents=True,exist_ok=True)
    args.report.write_text(json.dumps({'passed':True,'sourceSha256':sources,'inputSha256':inputs,
        'scope':'All eight real HD2 tilesets and creep edges decoded; selected output texels compared, '
                'LRU bounded through complete tileset traversal; fog, foreground retirement, clipping, '
                'missing and malformed files, water animation and masks, paused/rewound effect time, '
                'starfield scrolling and opaque terrain occlusion checked. Host compositor only; not device performance.',
        'result':result},indent=2)+'\n')
    print(json.dumps(result))

if __name__=='__main__':
    main()
