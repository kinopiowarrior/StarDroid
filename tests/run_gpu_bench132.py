#!/usr/bin/env python3
"""Bounded actual-asset submission timings; software Mesa is not phone FPS."""
import argparse, hashlib, json, os, shlex, shutil, subprocess, time
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
def sha(path):
    digest = hashlib.sha256()
    with path.open('rb') as source:
        for chunk in iter(lambda: source.read(4 * 1024 * 1024), b''):
            digest.update(chunk)
    return digest.hexdigest()
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('work', 'report', 'ndk', 'pack'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--label', required=True)
    args = parser.parse_args()
    work = args.work.resolve(); work.mkdir(parents=True, exist_ok=True)
    include = work / 'include'; include.mkdir(exist_ok=True)
    for name in ('EGL', 'GLES2', 'GLES3', 'KHR'):
        shutil.copytree(args.ndk / 'toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include' / name, include / name, dirs_exist_ok=True)
    flags = ['-std=c++17', '-O2', '-g0', '-pthread', '-DUSE_OZONE', '-I' + str(include)]
    units = [ROOT / 'tests/native_gpu_bench132.cpp', ROOT / 'native/gpu_renderer.cpp']
    compiler = os.environ.get('CXX', 'g++')
    deps = subprocess.check_output([compiler, *flags, '-MM', '-MT', 'gpu-deps', *units], text=True, cwd=ROOT)
    paths = {Path(__file__).resolve()}
    for line in deps.replace('\\\n', ' ').splitlines():
        for value in shlex.split(line.partition(':')[2]):
            path = (ROOT / value).resolve()
            if path.is_relative_to(ROOT): paths.add(path)
    def binding(): return {str(path.relative_to(ROOT)): sha(path) for path in sorted(paths)}
    before = binding()
    assets = [args.pack / 'hd2/tileset/jungle.dds.vr4', *[args.pack / ('main_%03d.anim' % value) for value in (0, 13, 36, 63, 122, 145, 228, 325)]]
    asset_binding = {str(path.relative_to(args.pack)): sha(path) for path in assets}
    binary = work / ('bench-' + args.label + '.bin')
    command = [compiler, *flags, *units, '-l:libGL.so.1', '-l:libEGL.so.1', '-o', binary]
    compile_result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
    (work / ('bench-' + args.label + '.compile.log')).write_text(compile_result.stdout + compile_result.stderr)
    if compile_result.returncode: raise RuntimeError(compile_result.stderr[-6000:])
    started = time.monotonic()
    run = subprocess.run([binary, args.pack.resolve()], cwd=ROOT, capture_output=True, text=True,
                         env=dict(os.environ, LIBGL_ALWAYS_SOFTWARE='1'), timeout=1200)
    log = work / ('bench-' + args.label + '.log'); log.write_text(run.stdout + run.stderr)
    print(run.stdout, end='', flush=True)
    if run.returncode: raise RuntimeError(run.stderr[-5000:])
    records = [json.loads(line[6:]) for line in run.stdout.splitlines() if line.startswith('BENCH ')]
    assert len(records) == 4 and all(record['readbackPixels'] == 0 for record in records)
    assert before == binding(), 'Source changed during benchmark; rerun final revision'
    result = {'passed': True, 'label': args.label, 'sourceSha256': before, 'assetSha256': asset_binding, 'binarySha256': sha(binary),
              'logSha256': sha(log), 'command': [str(value) for value in command],
              'elapsedSeconds': time.monotonic() - started, 'measurements': records,
              'scope': 'Mesa software GLES, fixed imported terrain and material-enabled units with shadows. '
                       'Three warmups and nine samples; submit can block on software rasterization. '
                       'No physical GPU throughput, Android lifecycle, phone FPS, power or thermal claim.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(result, indent=2) + '\n')
    print(args.report)
if __name__ == '__main__': main()
