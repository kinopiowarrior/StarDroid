#!/usr/bin/env python3
"""Independent full-engine Classic GPU parity and unchanged shared HD composition checks."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    h = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(4 * 1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('work', 'report', 'ndk', 'data'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--map', type=Path, default=ROOT / 'app/src/main/assets/native/weave.scx')
    args = parser.parse_args()
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=True)
    include = work / 'include'
    include.mkdir(exist_ok=True)
    for directory in ('EGL', 'GLES2', 'GLES3', 'KHR'):
        source = args.ndk / 'toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include' / directory
        shutil.copytree(source, include / directory, dirs_exist_ok=True)
    base = ['-std=c++17', '-g0', '-pthread', '-DUSE_OZONE', '-I' + str(include)]
    engine = ['-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER']
    engine += ['-I' + str(ROOT / 'native-engine' / part) for part in ('', 'ui', 'web')]
    renderer = ROOT / 'native/gpu_renderer.cpp'
    suites = [
        ('engine', base + engine + ['-O0'],
         [ROOT / 'tests/native_classic_gpu_review169.cpp', ROOT / 'native/generated/wasm_backend.cpp', renderer],
         [str(args.data.resolve()), str(args.map.resolve())]),
        ('hd-elision', base + ['-O2'], [ROOT / 'tests/native_gpu_elision132.cpp', renderer], []),
        ('composition', base + ['-O2'], [ROOT / 'tests/native_gpu_composition132.cpp'], []),
    ]
    cxx = os.environ.get('CXX', 'g++')
    dependencies = {Path(__file__).resolve(), ROOT / 'vendor/libsmacker/smacker.c'}
    for _, flags, units, _ in suites:
        output = subprocess.check_output([cxx, *flags, '-MM', '-MT', 'review-deps', *units], text=True, cwd=ROOT)
        for line in output.replace('\\\n', ' ').splitlines():
            for token in shlex.split(line.partition(':')[2]):
                path = (ROOT / token).resolve()
                if path.is_relative_to(ROOT):
                    dependencies.add(path)

    def binding():
        return {str(path.relative_to(ROOT)): sha(path) for path in sorted(dependencies)}

    def assets():
        inputs = {'map': sha(args.map)}
        for name in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq'):
            inputs[name] = sha(args.data / name)
        return inputs

    before = binding()
    inputs = assets()
    smacker = work / 'smacker.o'
    subprocess.run(['gcc', '-O2', '-c', ROOT / 'vendor/libsmacker/smacker.c', '-o', smacker], check=True)
    results = []
    env = dict(os.environ, LIBGL_ALWAYS_SOFTWARE='1')
    for name, flags, units, parameters in suites:
        exe = work / (name + '.bin')
        command = [cxx, *flags, *units, *([smacker] if name == 'engine' else []),
                   '-l:libGL.so.1', '-l:libEGL.so.1', '-o', exe]
        started = time.monotonic()
        compiled = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
        (work / (name + '.compile.log')).write_text(compiled.stdout + compiled.stderr)
        if compiled.returncode:
            raise RuntimeError(name + ': compile failed\n' + compiled.stderr[-8000:])
        compile_seconds = time.monotonic() - started
        started = time.monotonic()
        result = subprocess.run([exe, *parameters], cwd=ROOT, env=env, capture_output=True, text=True, timeout=1200)
        log = work / (name + '.log')
        log.write_text(result.stdout + result.stderr)
        for line in result.stdout.splitlines():
            if line.startswith(('CASE ', 'RESULT ')):
                print(line, flush=True)
        if result.returncode:
            raise RuntimeError(name + ': run failed\n' + (result.stdout + result.stderr)[-8000:])
        summary = json.loads(next(line[7:] for line in result.stdout.splitlines() if line.startswith('RESULT ')))
        assert summary['passed'], name + ': reported failure'
        results.append({'suite': name, 'compileSeconds': compile_seconds, 'runSeconds': time.monotonic() - started,
                        'command': [str(arg) for arg in command], 'executableSha256': sha(exe),
                        'logSha256': sha(log), 'result': summary})
    assert before == binding(), 'Sources changed during validation; rerun final revision'
    assert inputs == assets(), 'Assets changed during validation'
    report = {'passed': True, 'sourceSha256': before, 'assetSha256': inputs,
              'assetsVerifiedBeforeAndAfter': True, 'runs': results,
              'scope': 'Actual prepared engine and production GLES3 renderer on Mesa software EGL. Exact Classic RGBA comparisons against original CPU rendering, including original SPK and tileset assets in synthetic platform geometry. State, network hash and outgoing commands unchanged by rendering. Existing HD elision and shared composition fixtures also run. No physical phone GPU timings or Android surface lifecycle are claimed.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(args.report)


if __name__ == '__main__':
    main()
