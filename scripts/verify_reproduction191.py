#!/usr/bin/env python3
"""Reproduce the unchanged public 1.9 native source, without rebuilding its binaries."""
from pathlib import Path
import argparse, hashlib, json, subprocess, zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = 'dee7ef6e8fcc33f78f55000eabd077877a31e4df4aa47d4c3ee25b9bfa970c50'

def sha(path): return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--baseline-source', type=Path, required=True)
    a = p.parse_args()
    assert sha(a.baseline_source) == BASE_SHA
    with zipfile.ZipFile(a.baseline_source) as z:
        original = json.loads(z.read('StarDroid-1.9/NATIVE-BUILD.json'))
    paths = {q for folder in ('native', 'native-libs', 'vendor', 'third_party', 'patches')
             for q in (ROOT / folder).rglob('*') if q.is_file()}
    paths.update(ROOT / n for n in ('scripts/prepare_native.py', 'scripts/prepare_presentation.py',
        'scripts/prepare_feedback.py', 'scripts/verify_reproduction191.py', 'UPSTREAM.json', 'CAMPAIGN-BUILD.json'))
    before = {q.relative_to(ROOT).as_posix(): sha(q) for q in sorted(paths)}
    for name, expected in before.items():
        if name != 'scripts/verify_reproduction191.py':
            assert original['sources'][name] == expected, 'Native input differs from 1.9: ' + name
    result = subprocess.run(['python3', str(ROOT / 'scripts/prepare_native.py')], cwd=ROOT,
                            capture_output=True, text=True)
    work = ROOT / 'build-native/reproduction191'; work.mkdir(parents=True, exist_ok=True)
    (work / 'prepare.log').write_text(result.stdout + result.stderr)
    assert result.returncode == 0, result.stderr[-3000:]
    after = {q.relative_to(ROOT).as_posix(): sha(q) for q in sorted(paths)}
    assert before == after, 'Preparing changed source or native library bytes'
    prepared = {q.relative_to(ROOT / 'native-engine').as_posix(): sha(q)
                for q in (ROOT / 'native-engine').rglob('*') if q.is_file()}
    assert prepared == original['preparedEngineSources'], 'Native reconstruction differs from baseline'
    report = dict(passed=True, build=176, baselineSourceSha256=BASE_SHA, sourceSha256=before,
        sourceStableDuringRun=True, preparedEngineSources=prepared,
        nativeLibraries={n: h for n, h in before.items() if n.startswith('native-libs/')},
        scope='Pinned public 1.9 patch stack reproduced exactly; native libraries preserved byte for byte. No native recompilation or gameplay-equivalence claim.')
    (ROOT / 'validation/source-reproduction191.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'passed': True, 'preparedEngineFiles': len(prepared), 'sourceInputs': len(before)}))

if __name__ == '__main__': main()
