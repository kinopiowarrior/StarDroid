#!/usr/bin/env python3
"""Compare the production simulation with and without the crowd pathfinding optimization."""
import argparse
from pathlib import Path
import os
import shutil
import statistics
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
CASES = ((24, 160, 'battle'), (192, 220, 'battle'), (600, 220, 'battle'),
         (192, 300, 'march'), (192, 300, 'choke'), (600, 220, 'choke'))


def run(*args, **kwargs):
    return subprocess.run(args, check=True, **kwargs)


def compare(data, work, repeat):
    current = ROOT / 'native-engine'
    if not current.is_dir():
        run('python3', ROOT / 'scripts/prepare_native.py')
    original = work / 'baseline-engine'
    shutil.copytree(current, original)
    # The prepared UI headers refer to native/ using its sibling path.
    (work / 'native').symlink_to(ROOT / 'native', target_is_directory=True)
    run('patch', '--batch', '-R', '-p1', '-i', ROOT / 'patches/native-crowd-path210.patch', cwd=original)
    run('python3', ROOT / 'tests/create_gameplay113.py', '--output-dir', work)
    run('cc', '-O1', '-c', ROOT / 'vendor/libsmacker/smacker.c', '-o', work / 'smacker.o')
    compiler = os.environ.get('CXX', 'g++')
    for label, engine in (('baseline', original), ('optimized', current)):
        run(compiler, '-O1', '-g0', '-std=c++17', '-pthread', '-DOPENBW_ENABLE_UI',
            '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER', '-I', ROOT / 'native',
            '-I', engine, '-I', engine / 'ui', '-I', engine / 'web',
            ROOT / 'tests/native_crowd210.cpp', ROOT / 'native/generated/wasm_backend.cpp',
            work / 'smacker.o', '-o', work / label)
    for count, frames, scenario in CASES:
        expected = None
        times = {'baseline': [], 'optimized': []}
        for i in range(repeat):
            for label in (('baseline', 'optimized') if i % 2 == 0 else ('optimized', 'baseline')):
                trace = work / (label + '.trace')
                result = run(work / label, data, work / 'gameplay113-stopped.scx',
                             str(count), str(frames), scenario, trace, capture_output=True, text=True)
                measured = trace.read_bytes().splitlines()
                if len(measured) != frames:
                    raise RuntimeError(f'{label} stopped early at frame {len(measured)}')
                if expected is None:
                    expected = measured
                elif measured != expected:
                    frame = next(n for n in range(frames) if measured[n] != expected[n])
                    raise RuntimeError(f'{label} {scenario} {count} differs at battle frame {frame + 1}')
                parts = result.stdout.strip().splitlines()[-1].split()
                start = parts.index('sim_mean_p95_max') + 1
                times[label].append([float(x) for x in parts[start:start + 3]])
        for label, runs in times.items():
            mean, p95, worst = map(statistics.median, zip(*runs))
            print(f'{scenario}, {count} units, {frames} identical frames, {label}: '
                  f'mean {mean:.4f} ms, p95 {p95:.4f} ms, worst {worst:.4f} ms', flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path, help='directory containing the three original MPQs')
    parser.add_argument('--repeat', type=int, default=3)
    args = parser.parse_args()
    if args.repeat < 1:
        parser.error('--repeat must be at least 1')
    with tempfile.TemporaryDirectory(prefix='stardroid-crowd210-') as folder:
        compare(args.data.resolve(), Path(folder), args.repeat)
