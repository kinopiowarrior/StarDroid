#!/usr/bin/env python3
"""Check production GLES presentation at both adaptive battlefield densities."""
from pathlib import Path
import hashlib, json, os, shutil, subprocess, time

ROOT = Path(__file__).resolve().parents[1]

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    work = ROOT / 'build-native/composition162'
    work.mkdir(parents=True, exist_ok=True)
    sources = [ROOT / name for name in (
        'tests/run_composition162.py', 'tests/native_composition162.cpp',
        'tests/native_gpu_composition132.cpp', 'tests/gpu132_egl.h',
        'native/gpu_composition132.h')]
    bindings = lambda: {str(path.relative_to(ROOT)): sha(path) for path in sources}
    before = bindings()
    include = work / 'include'
    ndk = ROOT / '.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include'
    for name in ('EGL', 'GLES2', 'GLES3', 'KHR'):
        shutil.copytree(ndk / name, include / name, dirs_exist_ok=True)
    executable = work / 'composition162'
    command = ['g++', '-std=c++17', '-O2', '-g0', '-DUSE_OZONE', '-I' + str(include),
               str(ROOT / 'tests/native_composition162.cpp'),
               '-l:libGL.so.1', '-l:libEGL.so.1', '-o', str(executable)]
    with (work / 'compile.log').open('w') as log:
        subprocess.run(command, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT, check=True)
    started = time.monotonic()
    result = subprocess.run([executable], cwd=ROOT, capture_output=True, text=True,
                            env=dict(os.environ, LIBGL_ALWAYS_SOFTWARE='1'), timeout=180)
    log = work / 'run.log'
    log.write_text(result.stdout + result.stderr)
    if result.returncode:
        raise RuntimeError(log.read_text()[-5000:])
    record = json.loads(next(line[7:] for line in result.stdout.splitlines() if line.startswith('RESULT ')))
    assert record['passed'] and record['cases'] == 40
    assert record['opaqueOverlayExactBetweenDensities']
    assert before == bindings(), 'Sources changed during composition validation'
    report = {
        'passed': True, 'build': 162, 'sourceSha256': before, 'result': record,
        'compilerCommand': command, 'binarySha256': sha(executable), 'logSha256': sha(log),
        'seconds': time.monotonic() - started,
        'scope': 'Production GPU composition shaders at 1x and 2x battlefield density, cropped and full texture targets, nearest and bilinear world sampling, actual external EGLImage overlay and ordinary RGBA overlay, vertical flip, letterboxing and widescreen. Every output pixel is compared with an independent sampler/blend oracle; high-frequency opaque HUD pixels must be byte-identical across world densities.',
        'limitations': ['Host Mesa software GLES; no phone performance claim.',
                        'Android SurfaceTexture and BufferQueue lifecycle are not exercised.',
                        'Nearest samples exactly on texel boundaries permit either adjacent complete pixel, matching GLES interpolation precision; other output channels allow a maximum two-level rounding difference.']
    }
    (ROOT / 'validation/composition162.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(record))

if __name__ == '__main__':
    main()
