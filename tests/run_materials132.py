#!/usr/bin/env python3
"""Run the retained material decoder/lighting checks without another engine build."""
import argparse
import hashlib
import json
import os
import shlex
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pack', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/remastered-materials132.json')
    args = parser.parse_args()
    output = args.output.resolve()
    if output.is_relative_to(ROOT):
        parser.error('Keep private build output outside the source tree')
    output.mkdir(parents=True, exist_ok=True)
    compiler = os.environ.get('CXX', 'g++')
    unit = ROOT / 'tests/native_hd2_lighting127.cpp'
    deps = subprocess.check_output([compiler, '-std=c++17', '-MM', '-MT', 'deps', unit], text=True)
    sources = {Path(name).resolve() for name in shlex.split(deps.replace('\\\n', ' ').partition(':')[2])}
    sources.add(Path(__file__).resolve())
    before = {path.relative_to(ROOT).as_posix(): sha(path) for path in sorted(sources)}
    runs = []
    for label, flags in [('optimized', ['-O2']),
                         ('asan-ubsan', ['-O1', '-g', '-fsanitize=address,undefined', '-fno-omit-frame-pointer'])]:
        binary = output / label
        subprocess.run([compiler, '-std=c++17', '-pthread', *flags, unit, '-o', binary], check=True)
        environment = dict(os.environ)
        if label == 'asan-ubsan':
            environment['ASAN_OPTIONS'] = 'detect_leaks=0:halt_on_error=1'
            environment['UBSAN_OPTIONS'] = 'halt_on_error=1'
        text = subprocess.check_output([binary, args.pack.resolve()], text=True, env=environment, timeout=120)
        result = json.loads(next(line[7:] for line in text.splitlines() if line.startswith('RESULT ')))
        if not result['passed'] or result['checks'] < 668:
            raise RuntimeError('Material regression failed: ' + text)
        runs.append({'mode': label, 'binarySha256': sha(binary), **result})
        print(json.dumps(runs[-1]), flush=True)
    if before != {name: sha(ROOT / name) for name in before}:
        raise RuntimeError('Material source changed during checks')
    report = {'passed': True, 'sourceSha256': before, 'runs': runs,
              'scope': 'Retained real imported material-channel, alpha, light-animation bounds and material-cache checks; optimized and ASan/UBSan native host runs. Whole-engine visibility, toggles and simulation parity are tested separately by GPU integration checks.',
              'limitations': ['Leak detection is disabled under the hosted runner. This is not an Android execution or performance test. Game assets are supplied separately and excluded from source.']}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(args.report)


if __name__ == '__main__':
    main()
