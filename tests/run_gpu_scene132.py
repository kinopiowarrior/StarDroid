#!/usr/bin/env python3
"""Check GPU scene ordering and CPU fallback without a driver or game assets."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--report', type=Path, default=ROOT/'validation/gpu-scene132.json')
    args = parser.parse_args()
    compiler = os.environ.get('CXX', 'g++')
    source = ROOT/'tests/native_gpu_scene132.cpp'
    dependencies = subprocess.check_output([compiler, '-std=c++17', '-MM', '-MT', 'deps', source], text=True)
    inputs = {Path(p).resolve() for p in shlex.split(dependencies.replace('\\\n', ' ').partition(':')[2])}
    inputs.add(Path(__file__).resolve())
    def binding():
        return {str(p.relative_to(ROOT)): hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(inputs)}
    before = binding()
    runs = []
    with tempfile.TemporaryDirectory(prefix='gpu-scene132-') as directory:
        for name, flags in [('optimized', ['-O2', '-Wall', '-Wextra', '-Werror']),
                            ('asan-ubsan', ['-O1', '-g', '-fsanitize=address,undefined', '-fno-omit-frame-pointer'])]:
            executable = Path(directory)/name
            subprocess.run([compiler, '-std=c++17', *flags, source, '-o', executable], check=True)
            env = {**os.environ, 'ASAN_OPTIONS': 'detect_leaks=0:halt_on_error=1', 'UBSAN_OPTIONS': 'halt_on_error=1'}
            output = subprocess.check_output([executable], env=env, text=True, timeout=120)
            result = json.loads(next(line[7:] for line in output.splitlines() if line.startswith('RESULT ')))
            assert result['passed'] and result['checks'] >= 23
            runs.append({'mode': name, **result})
            print(name, result, flush=True)
    if binding() != before:
        raise RuntimeError('GPU scene inputs changed during validation')
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps({'passed': True, 'sourceSha256': before, 'runs': runs,
        'scope': 'Immediate scene contract, Classic/EUD exact indexed ownership, raw pose and light passthrough without CPU HD rasterization, HUD bounds, ordered writes, owned cloak versus enemy refraction, bounded fallback synchronization, CPU fallback and renderer lifetime. Synthetic scene sink only; actual GPU pixels and speed require separate GL/device validation.'}, indent=2)+'\n')
    print(args.report)

if __name__ == '__main__':
    main()
