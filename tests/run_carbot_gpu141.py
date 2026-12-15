#!/usr/bin/env python3
"""Actual Cartooned artwork through production GLES and the full native engine."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import shlex
import shutil
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    value = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(4 << 20), b''):
            value.update(block)
    return value.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('pack', 'data', 'work', 'ndk'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/carbot-gpu141.json')
    args = parser.parse_args()
    work = args.work.resolve()
    assert not work.is_relative_to(ROOT)
    work.mkdir(parents=True, exist_ok=True)
    include = work / 'include'
    for name in ('EGL', 'GLES2', 'GLES3', 'KHR'):
        shutil.copytree(args.ndk / 'toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include' / name,
                        include / name, dirs_exist_ok=True)
    cxx = os.environ.get('CXX', 'g++')
    common = ['-std=c++17', '-g0', '-pthread', '-rdynamic', '-DUSE_OZONE', '-I' + str(include)]
    engine_flags = ['-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER']
    engine_flags += ['-I' + str(ROOT / 'native-engine' / path) for path in ('', 'ui', 'web')]
    suites = [('raster', ['tests/native_carbot_gpu141.cpp', 'native/gpu_renderer.cpp'],
               common + ['-O2'], [args.pack.resolve()]),
              ('engine', ['tests/native_gpu_engine132.cpp', 'native/generated/wasm_backend.cpp',
                          'native/gpu_renderer.cpp'], common + engine_flags + ['-O0'],
               [args.data.resolve(), args.pack.resolve(), ROOT / 'app/src/main/assets/native/weave.scx'])]
    dependencies = {Path(__file__).resolve(), ROOT / 'vendor/libsmacker/smacker.c'}
    for _, units, flags, _ in suites:
        raw = subprocess.check_output([cxx, *flags, '-MM', '-MT', 'deps',
                                       *[str(ROOT / unit) for unit in units]], text=True, cwd=ROOT)
        for line in raw.replace('\\\n', ' ').splitlines():
            dependencies.update((ROOT / path).resolve() for path in shlex.split(line.partition(':')[2]))

    def binding():
        local, external = {}, {}
        for path in sorted(dependencies):
            if path.is_relative_to(ROOT):
                local[str(path.relative_to(ROOT))] = sha(path)
            else:
                external[str(path)] = sha(path)
        return {'sourceSha256': local, 'externalHeaderSha256': external}

    assets = {'graphics/' + str(p.relative_to(args.pack)): p
              for p in sorted(args.pack.rglob('*')) if p.is_file()}
    assets.update({'classic/' + p.name: p for p in sorted(args.data.glob('*.mpq'))})
    assets['map'] = ROOT / 'app/src/main/assets/native/weave.scx'
    before = binding()
    asset_hashes = {name: sha(path) for name, path in assets.items()}
    smacker = work / 'smacker.o'
    subprocess.run(['gcc', '-O2', '-c', ROOT / 'vendor/libsmacker/smacker.c', '-o', smacker], check=True)
    runs = []
    for name, units, flags, arguments in suites:
        executable = work / ('carbot-' + name + '141')
        started = time.monotonic()
        with (work / (name + '-compile.log')).open('w') as log:
            compiled = subprocess.run([cxx, *flags, *[str(ROOT / unit) for unit in units],
                                       *([str(smacker)] if name == 'engine' else []),
                                       '-l:libGL.so.1', '-l:libEGL.so.1', '-o', executable],
                                      cwd=ROOT, stdout=log, stderr=subprocess.STDOUT)
        assert compiled.returncode == 0, 'Compilation failed: ' + str(work / (name + '-compile.log'))
        compile_seconds = time.monotonic() - started
        started = time.monotonic()
        result = subprocess.run([executable, *arguments], cwd=ROOT, capture_output=True, text=True,
                                timeout=1200, env=dict(os.environ, LIBGL_ALWAYS_SOFTWARE='1'))
        log = work / (name + '-run.log')
        log.write_text(result.stdout + result.stderr)
        for line in result.stdout.splitlines():
            if line.startswith(('CASE ', 'PIXELS ', 'RESULT ')):
                print(line, flush=True)
        assert result.returncode == 0, name + ' failed: ' + (result.stdout + result.stderr)[-4000:]
        data = json.loads(next(line[7:] for line in result.stdout.splitlines() if line.startswith('RESULT ')))
        assert data['passed'] and data['realGLES'] and not data['hardwarePerformanceEvidence']
        runs.append({'suite': name, 'result': data, 'compileSeconds': compile_seconds,
                     'runSeconds': time.monotonic() - started, 'executableSha256': sha(executable),
                     'runLogSha256': sha(log),
                     'cases': [line for line in result.stdout.splitlines()
                               if line.startswith(('CASE ', 'PIXELS ', 'PASS '))]})
    assert before == binding(), 'Sources changed during validation'
    assert asset_hashes == {name: sha(path) for name, path in assets.items()}, 'Assets changed during validation'
    report = {'passed': True, 'testedBuild': 141, **before, 'assetSha256': asset_hashes,
              'sourcesUnchangedDuringRun': True, 'assetsUnchangedDuringRun': True, 'runs': runs,
              'physicalAndroidTested': False,
              'scope': 'Real software Mesa GLES with production native shaders and caller-owned '
                       'Cartooned assets. Raster checks compare twelve sprite images and eight '
                       'terrain sets against CPU output and verify all 35 absent Cartooned shadows '
                       'leave both outputs untouched. Full-engine checks cover all races, local '
                       'Classic/Cartooned transitions, cloak selection, fog, forced Classic EUD '
                       'presentation, widescreen and zoom, plus identical commands and 96 simulation '
                       'ticks. Native engine O0 is correctness evidence only; physical-device '
                       'performance, Android lifecycle and two-phone networking are not tested.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(args.report)


if __name__ == '__main__':
    main()
