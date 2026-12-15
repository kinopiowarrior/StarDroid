#!/usr/bin/env python3
"""Exercise production GLES resource ownership with real driver fault probes."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
WRAPPED = ('glGenTextures', 'glDeleteTextures', 'glTexImage2D', 'glCreateShader', 'glDeleteShader', 'glShaderSource')

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--include', type=Path, help='Optional EGL/GLES/KHR header directory')
    parser.add_argument('--report', type=Path, default=ROOT/'validation/gpu-resources132.json')
    args = parser.parse_args()
    flags = ['-std=c++17', '-O2', '-DUSE_OZONE']
    if args.include:
        flags += ['-I'+str(args.include.resolve())]
    compiler = os.environ.get('CXX', 'g++')
    sources = [ROOT/'tests/native_gpu_resources132.cpp', ROOT/'native/gpu_renderer.cpp']
    inputs = {Path(__file__).resolve()}
    for source in sources:
        output = subprocess.check_output([compiler, *flags, '-MM', '-MT', 'deps', source], text=True)
        inputs.update(Path(p).resolve() for p in shlex.split(output.replace('\\\n', ' ').partition(':')[2]))
    def binding():
        project = {}
        external = {}
        for path in sorted(inputs):
            digest = hashlib.sha256(path.read_bytes()).hexdigest()
            if path.is_relative_to(ROOT):
                project[str(path.relative_to(ROOT))] = digest
            else:
                external[str(path)] = digest
        return {'sourceSha256': project, 'externalHeaderSha256': external}
    before = binding()
    with tempfile.TemporaryDirectory(prefix='gpu-resources132-') as directory:
        executable = Path(directory)/'resources'
        subprocess.run([compiler, *flags, *sources, '-Wl,'+','.join('--wrap='+name for name in WRAPPED),
                        '-l:libGL.so.1', '-l:libEGL.so.1', '-o', executable], check=True)
        output = subprocess.check_output([executable], text=True, timeout=120)
        result = json.loads(next(line[7:] for line in output.splitlines() if line.startswith('RESULT ')))
        assert result['passed'] and result['checks'] >= 8233 and result['liveTextureObjectsAfterRelease'] == 0
    if before != binding():
        raise RuntimeError('GPU resource inputs changed during validation')
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps({'passed': True, **before, 'result': result,
        'externalHeaderScope': 'External EGL/GLES/KHR toolchain headers used by this host validation run. Their absolute build locations and hashes are recorded separately; these headers are not project source and are not included in the source archive.',
        'scope': 'Production renderer on a real surfaceless EGL/GLES driver. Linker probes count texture/shader object ownership and inject a fragment compiler error and cache-node allocation failure. Also checks dynamic texture reuse, 4096-pose cache bound/oldest eviction, exact uncovered palette indices during ROI synchronization, tiny native RGBA rectangles, and complete teardown. No phone GPU speed or physical Android lifecycle claim.'}, indent=2)+'\n')
    print(output, end='')
    print(args.report)

if __name__ == '__main__':
    main()
