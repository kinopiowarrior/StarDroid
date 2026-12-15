#!/usr/bin/env python3
"""Bounded native GPU workload pixel/ownership proof; no timing claims."""
import argparse, hashlib, json, os, shlex, subprocess, tempfile
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
def sha(path):
    digest = hashlib.sha256()
    with path.open('rb') as source:
        for chunk in iter(lambda: source.read(4*1024*1024), b''):
            digest.update(chunk)
    return digest.hexdigest()
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--include', type=Path, required=True)
    parser.add_argument('--pack', type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT/'validation/gpu-workload133.json')
    args = parser.parse_args()
    flags = ['-std=c++17', '-O2', '-g0', '-pthread', '-DUSE_OZONE', '-I'+str(args.include.resolve())]
    sources = [ROOT/'tests/native_gpu_workload133.cpp', ROOT/'native/gpu_renderer.cpp']
    dependencies = {Path(__file__).resolve()}
    raw = subprocess.check_output(['g++', *flags, '-MM', '-MT', 'deps', *sources], text=True, cwd=ROOT)
    for line in raw.replace('\\\n', ' ').splitlines():
        for name in shlex.split(line.partition(':')[2]):
            path = (ROOT/name).resolve()
            if path.is_relative_to(ROOT): dependencies.add(path)
    def binding(): return {str(path.relative_to(ROOT)): sha(path) for path in sorted(dependencies)}
    before = binding()
    assets = [args.pack/'hd2/tileset/jungle.dds.vr4',
              *[args.pack/('main_%03d.anim'%value) for value in (0,13,36,63,122,145,228,325)]]
    def asset_binding(): return {str(path.relative_to(args.pack)): sha(path) for path in assets}
    inputs = asset_binding()
    with tempfile.TemporaryDirectory(prefix='gpu-workload133-') as temporary:
        executable = Path(temporary)/'workload'
        subprocess.run(['g++', *flags, *sources, '-l:libGL.so.1', '-l:libEGL.so.1', '-o', executable], check=True, cwd=ROOT)
        result = subprocess.run([executable, args.pack.resolve()], text=True, capture_output=True,
                                env=dict(os.environ, LIBGL_ALWAYS_SOFTWARE='1'), timeout=120)
        print(result.stdout, end='', flush=True)
        if result.returncode: raise RuntimeError(result.stderr[-5000:])
        summary = json.loads(next(line[7:] for line in result.stdout.splitlines() if line.startswith('RESULT ')))
        assert summary['passed'] and summary['workloads']==4 and summary['readbackPixels']==0
        workloads = [json.loads(line[9:]) for line in result.stdout.splitlines() if line.startswith('WORKLOAD ')]
        binary_hash = sha(executable)
    assert before==binding(), 'Source changed during workload validation'
    assert inputs==asset_binding(), 'Assets changed during workload validation'
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps({'passed':True, 'sourceSha256':before, 'assetSha256':inputs,
        'assetsVerifiedBeforeAndAfter':True, 'executableSha256':binary_hash, 'result':summary,
        'workloads':workloads, 'scope':'Production GLES on Mesa software with imported terrain and eight material-enabled sprite bodies, shadows and lights at normal and doubled viewport. CPU pixel oracle, bounded cache ownership and zero production readback. No timings, Android-device execution, hardware FPS, power or thermal claims.'}, indent=2)+'\n')
    print(args.report)
if __name__=='__main__': main()
