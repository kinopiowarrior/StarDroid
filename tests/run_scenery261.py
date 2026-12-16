#!/usr/bin/env python3
"""Test the CPU and GLES terrain renderers with local game files."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import os
import re
import subprocess
import tempfile
from pathlib import Path
import struct
from create_ums_fixtures89 import chunk, defaults, mpq, strings, unit

ROOT = Path(__file__).resolve().parents[1]
SETS = ('badlands', 'platform', 'install', 'ashworld', 'jungle', 'desert', 'ice', 'twilight')
N = 128


def placements(data):
    assert len(data) % 52 == 0
    rows = [struct.unpack_from('<10H', data, i) for i in range(0, len(data), 52)]
    result = []
    for group in range(1024, len(rows)):
        rec = rows[group]
        if not (rec[1] & 0x1000) or (group > 1024 and rec[6] == rows[group-1][6]):
            continue
        sprite, width, height = rec[2], rec[7], rec[8]
        assert 0 < width <= 12 and 0 < height <= 12
        assert all(rows[group+k][6] == rec[6] for k in range(height))
        result.append((group, sprite, width, height))
    return result


def write_map(folder, era, cv5):
    name = SETS[era]
    records = placements(cv5)
    # Tile 58 is void on Space Platform and Installation.
    floor = {1: 16, 2: 64}.get(era, 58)
    terrain = bytearray(struct.pack('<H', floor) * N * N)
    objects, info = bytearray(), []
    for i, (group, sprite, width, height) in enumerate(records):
        left = 8 + (i % 8)*16 - width//2
        top = 7 + (i // 8)*15 - height//2
        for y in range(height):
            for x in range(width):
                struct.pack_into('<H', terrain, 2*((top+y)*N+left+x), 16*(group+y)+x)
        info.append((group, sprite, (2*left+width)*16, (2*top+height)*16))
    # A standalone copy on each horizontal map boundary, well away from the grid.
    g, sprite, _, _ = next((r for r in records if r[0] == 1137 and era == 6), records[0])
    for y in (16, N*32-16):
        info.append((g, sprite, 16*32, y))
    for _, sprite, x, y in info:
        objects.extend(struct.pack('<HHHBBH', sprite, x, y, 11, 0, 0x1000))
    sections = {
        'VER ': struct.pack('<H', 205), 'TYPE': b'RAWB', 'DIM ': struct.pack('<HH', N, N),
        'ERA ': struct.pack('<H', era), 'OWNR': bytes([6,5]+[0]*9+[7]),
        'SIDE': bytes([1]*11+[7]), 'STR ': strings([name, 'Scenery regression']),
        'SPRP': struct.pack('<HH',1,2), 'FORC': bytes(20), 'VCOD': bytes(1040),
        'MTXM': terrain, 'THG2': objects, 'MASK': bytes(N*N), 'COLR': bytes(range(8)),
        'MRGN': bytes(5100), 'TRIG': b'', 'UPRP': bytes(1280), **defaults(),
        'UNIT': unit(7,0,128,3904,1),
    }
    (folder/(name+'.scx')).write_bytes(mpq(b''.join(chunk(k,v) for k,v in sections.items())))
    (folder/(name+'.txt')).write_text(''.join('%d %d %d %d\n' % r for r in info))
    print(name, len(records))


def prepare(core, work):
    extractor = work/'tables'
    subprocess.run([os.environ.get('CXX','g++'), '-O2', '-std=c++17', '-I'+str(ROOT/'native-engine'),
                    ROOT/'tests/extract_interface46.cpp', '-o', extractor], check=True)
    archives = [core/name for name in ('patch_rt.mpq','BrooDat.mpq','StarDat.mpq')]
    for name in [f'tileset/{n}.cv5' for n in SETS] + ['arr/sprites.dat']:
        target = work/Path(name).name
        for archive in archives:
            result = subprocess.run([extractor, archive, name.replace('/',chr(92)), target])
            if result.returncode == 0:
                break
            if result.returncode != 1:
                result.check_returncode()
        else:
            raise FileNotFoundError(name)
    for i, name in enumerate(SETS):
        write_map(work, i, (work/(name+'.cv5')).read_bytes())


def compile_test(work, include=None, heat=False, switches=False):
    engine = ROOT/'native-engine'
    headers = ROOT/'.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include'
    if include is None and headers.is_dir():
        include = work/'include'
        include.mkdir()
        for name in ('EGL','GLES2','GLES3','KHR'):
            (include/name).symlink_to(headers/name, target_is_directory=True)
    subprocess.run(['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',work/'smacker.o'],check=True)
    cmd = [os.environ.get('CXX','g++'),'-std=c++17','-g0','-pthread','-DOPENBW_ENABLE_UI',
           '-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-DUSE_OZONE']
    for path in (include,engine,engine/'ui',engine/'web',ROOT/'tests'):
        if path is not None:
            cmd.append('-I'+str(path))
    objects = [work/'smacker.o']
    for source in ('native/generated/wasm_backend.cpp','native/gpu_renderer.cpp'):
        obj = work/(Path(source).stem+'.o')
        subprocess.run(cmd+['-O0','-c',ROOT/source,'-o',obj],check=True)
        objects.append(obj)
    exe = work/'scenery'
    subprocess.run(cmd+['-O1',ROOT/'tests/native_scenery261.cpp',*objects,
                        '-l:libGL.so.1','-l:libEGL.so.1','-o',exe],check=True)
    if heat:
        subprocess.run(cmd+['-O2',ROOT/'tests/native_heat261.cpp',work/'gpu_renderer.o',
                            '-l:libGL.so.1','-l:libEGL.so.1','-o',work/'test_heat'],check=True)
    if switches:
        subprocess.run(cmd+['-O0',ROOT/'tests/native_scenery_switch261.cpp',*objects,
                            '-l:libGL.so.1','-l:libEGL.so.1','-o',work/'switch'],check=True)
    return exe


def run_all(exe, core, work, packs, jobs):
    env = dict(os.environ, LIBGL_ALWAYS_SOFTWARE='1', LP_NUM_THREADS='1')
    env.pop('SCENERY_QUICK',None)

    def run_one(task):
        name, style = task
        cmd = [exe, core, work/name, packs[style]]
        result = subprocess.run(cmd, env=env, capture_output=True, text=True)
        print(f'BEGIN {name} {style}\n{result.stdout}{result.stderr}END {name} {style}', flush=True)
        result.check_returncode()
        match = re.search(r'TILES (\d+) frames=\d+ digest=(\d+)',result.stdout)
        if not match or 'errors=0' not in result.stdout:
            raise RuntimeError('Incomplete terrain test')
        return name, int(match[1]), match[2]

    with ThreadPoolExecutor(jobs) as pool:
        rows = list(pool.map(run_one, ((n, s) for n in SETS for s in packs)))
    for name in SETS:
        if len({digest for n,_,digest in rows if n == name}) != 3:
            raise RuntimeError('Duplicate graphics styles on '+name)
    if sum(t for _,t,_ in rows) != 3*27255:
        raise RuntimeError('Unexpected stock terrain coverage')
    print('PASS 8 tilesets, 3 graphics styles, 2 rendering paths')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('core',type=Path,help='Classic PC 1.16.1 core MPQs')
    parser.add_argument('remastered',type=Path,help='StarDroid HD2 render directory')
    parser.add_argument('carbot',type=Path,help='StarDroid Carbot render directory')
    parser.add_argument('--include',type=Path,help='EGL and GLES header root')
    parser.add_argument('--pc',type=Path,help='Optional 1.16.1 executable for the mask comparison')
    parser.add_argument('--switches',action='store_true',help='Exercise live graphics changes')
    parser.add_argument('--heat',action='store_true',help='Check all Ashworld heat tiles across 30 frames')
    parser.add_argument('--jobs',type=int,default=1)
    args = parser.parse_args()
    packs = {'classic':'-', 'remastered':args.remastered.resolve(), 'carbot':args.carbot.resolve()}
    if packs['remastered'] == packs['carbot']:
        parser.error('Use two distinct render directories')
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        core = args.core.resolve()
        prepare(core, work)
        if args.pc:
            import sys
            subprocess.run([sys.executable,ROOT/'tests/compare_scenery261.py',
                            args.pc,work/'sprites.dat',work],check=True)
        exe = compile_test(work,args.include,args.heat,args.switches)
        run_all(exe,core,work,packs,args.jobs)
        if args.switches:
            env = dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1',LP_NUM_THREADS='1')
            for name in SETS:
                subprocess.run([work/'switch',core,work/name,packs['remastered'],packs['carbot']],
                               env=env,check=True)
        if args.heat:
            env = dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1',LP_NUM_THREADS='1')
            for style in ('remastered','carbot'):
                subprocess.run([work/'test_heat',work/'ashworld.cv5',packs[style]],env=env,check=True)


if __name__ == '__main__':
    main()
