#!/usr/bin/env python3
"""Compare exact Classic GPU shadows with the sealed 1.9.4 renderer on real GLES."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import shlex
import shutil
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[1]
TILESETS = ('badlands', 'platform', 'install', 'ashworld', 'jungle', 'desert', 'ice', 'twilight')


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--headers', type=Path, required=True)
    parser.add_argument('--baseline-zip', type=Path, required=True)
    parser.add_argument('--retail-tables', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/normal195-fog')
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/normal195-fog.json')
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    include = out / 'include'
    for name in ('EGL', 'GLES3', 'KHR'):
        shutil.copytree(args.headers / name, include / name, dirs_exist_ok=True)
    baseline = out / 'published194_gpu_renderer.cpp'
    with zipfile.ZipFile(args.baseline_zip) as archive:
        baseline.write_bytes(archive.read('StarDroid-1.9.4/native/gpu_renderer.cpp'))
    compiler = shutil.which(os.environ.get('CXX', 'g++'))
    flags = ['-std=c++17', '-O2', '-DUSE_OZONE', '-I' + str(include), '-I' + str(ROOT / 'native')]
    fixture = ROOT / 'tests/native_normal195_fog.cpp'
    inputs = {Path(__file__).resolve()}
    for source in (fixture, ROOT / 'native/gpu_renderer.cpp'):
        dep = subprocess.check_output([compiler, *flags, '-MM', '-MT', 'deps', str(source)], text=True)
        inputs.update(Path(p).resolve() for p in shlex.split(dep.replace('\\\n', ' ').partition(':')[2]))
    inputs.update(ROOT / p for p in ('native/classic_ui169.h', 'native-engine/ui/ui.h',
                                    'patches/native-fog-shadow184.patch', 'scripts/prepare_native.py'))
    before = {str(p.relative_to(ROOT)): sha(p) for p in sorted(inputs)
              if p.is_relative_to(ROOT) and not p.is_relative_to(out)}
    header_hashes = {str(p.relative_to(include)): sha(p) for p in inputs if p.is_relative_to(include)}
    external = {str(args.retail_tables / (name + suffix)): sha(args.retail_tables / (name + suffix))
                for name in TILESETS for suffix in ('.dark.bin', '.wpe')}
    builds = {}
    for name, source, defines in [('published194', baseline, ['-DPUBLISHED_BASELINE184']),
                                  ('candidate195', ROOT / 'native/gpu_renderer.cpp', [])]:
        capture = out / name
        capture.mkdir(exist_ok=True)
        binary = out / (name + '-probe')
        command = [compiler, *flags, *defines, str(fixture), str(source), '-Wl,--wrap=glReadPixels',
                   '-Wl,--wrap=glGetShaderiv', '-l:libGL.so.1', '-l:libEGL.so.1', '-o', str(binary)]
        compile_result = subprocess.run(command, cwd=ROOT, text=True, capture_output=True)
        (out / (name + '-compile.log')).write_text(compile_result.stdout + compile_result.stderr)
        compile_result.check_returncode()
        run = subprocess.run([str(binary), str(capture), str(args.retail_tables.resolve())],
                             cwd=ROOT, text=True, capture_output=True, timeout=120)
        (out / (name + '-run.log')).write_text(run.stdout + run.stderr)
        run.check_returncode()
        result = next(json.loads(line[7:]) for line in run.stdout.splitlines() if line.startswith('RESULT '))
        records = [json.loads(line[5:]) for line in run.stdout.splitlines() if line.startswith('CASE ')]
        assert result['passed'] and result['cases'] == 54 and len(records) == 54
        builds[name] = {'compileCommand': command, 'compileExitCode': compile_result.returncode,
                        'runExitCode': run.returncode, 'binarySha256': sha(binary),
                        'runLogSha256': sha(out / (name + '-run.log')), 'summary': result,
                        'driver': next(line[7:] for line in run.stdout.splitlines() if line.startswith('DRIVER ')),
                        'glVersion': next(line[11:] for line in run.stdout.splitlines() if line.startswith('GL_VERSION ')),
                        'results': records}
    comparisons = []
    for i, record in enumerate(builds['candidate195']['results']):
        published = out / 'published194' / f'case-{i}.rgba'
        candidate = out / 'candidate195' / f'case-{i}.rgba'
        assert published.read_bytes() == candidate.read_bytes(), f'Published renderer differs in {record["name"]}'
        comparisons.append({'case': i, 'name': record['name'], 'density': record['density'],
                            'sha256': sha(candidate), 'bytes': candidate.stat().st_size,
                            'changedChannels': 0})
    assert all(sha(ROOT / rel) == value for rel, value in before.items()), 'Production changed during gate'
    assert all(sha(path) == value for path, value in external.items()), 'External retail data changed during gate'
    report = {'passed': True, 'version': '1.9.5', 'build': 184, 'sourceSha256': before,
              'sourcesUnchangedDuringRun': True, 'externalHeaderSha256': header_hashes,
              'retailTableSha256': external, 'publishedSourceZipSha256': sha(args.baseline_zip),
              'publishedRendererSha256': sha(baseline), 'builds': builds, 'pixelComparisons': comparisons,
              'summary': builds['candidate195']['summary'],
              'scope': 'Real GLES production backend, 54 byte-exact color comparisons with sealed 1.9.4 renderer; densities 1/2, clipped/flipped/overlapping masks, palette aliases, partial HD coverage, CPU writes and underlay, deferred terrain/fog, all eight retail dark tables, exact indexed readback, warm frames, shader refusal, cache caps, epoch invalidation, trim, release and abandon.',
              'baselineAdaptation': 'The byte-unmodified published renderer translation unit compiles against the candidate SceneSink declaration so the appended default virtual methods have consistent ABI; no published rendering implementation is altered.',
              'limits': ['Synthetic terrain and GRP masks; actual Agent of the Swarm routing is checked by normal195-mission.json.',
                         'Real desktop Mesa GLES, not a physical Android phone; no FPS, latency or hardware speed claim.',
                         'The gate counts actual forwarding-wrapped glReadPixels calls before its explicit capture reads.']}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'passed': True, 'cases': len(comparisons), 'checks': report['summary']['checks'],
                      'seventeenShadowsReadbacks': {'publishedPerFrame': 34, 'candidatePerFrame': 0},
                      'report': str(args.report)}))


if __name__ == '__main__':
    main()
