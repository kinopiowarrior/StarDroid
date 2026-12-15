#!/usr/bin/env python3
"""Run the unchanged stars158 regression against the integrated build159 sources."""
from pathlib import Path
import argparse, hashlib, json, subprocess, sys

ROOT = Path(__file__).resolve().parents[1]

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('data', 'modern-spk', 'indexed-spk'):
        parser.add_argument('--' + name, type=Path, required=True)
    for name in ('java-home', 'include', 'json-jar'):
        parser.add_argument('--' + name, type=Path)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/stars-retained159.json')
    args = parser.parse_args()
    output = ROOT / 'build-native/stars-retained159'
    output.mkdir(parents=True, exist_ok=True)
    underlying = output / 'suite158.json'
    wrapper = Path(__file__).resolve()
    metadata = ROOT / 'app/build.gradle'
    bound = {str(p.relative_to(ROOT)): sha(p) for p in (wrapper, metadata)}
    assert 'versionCode 159;' in metadata.read_text(), 'Wrong candidate version'
    command = [sys.executable, str(ROOT / 'tests/run_stars158.py'), '--report', str(underlying)]
    for name in ('data', 'modern-spk', 'indexed-spk', 'java-home', 'include', 'json-jar'):
        value = getattr(args, name.replace('-', '_'))
        if value is not None:
            command += ['--' + name, str(value.resolve())]
    # The historical runner binds all compiler dependencies, asset inputs and
    # captures, and rejects any source change during its actual full-engine run.
    # Keep its historical report untouched; this wrapper records the new build.
    subprocess.run(['flock', '/tmp/stardroid-compile159.lock', *command], cwd=ROOT, check=True)
    report = json.loads(underlying.read_text())
    assert report['passed'] and report['testedBuild'] == 158
    assert all(sha(ROOT / p) == digest for p, digest in bound.items()), 'Wrapper/build changed during verification'
    assert all(sha(ROOT / p) == digest for p, digest in report['sourceSha256'].items()), 'Candidate sources changed after verification'
    report['retainedSuiteBuild'] = report['testedBuild']
    report['testedBuild'] = 159
    report['build'] = 159
    report['sourceSha256'].update(bound)
    report['scope'] = 'Retained stars158 regression compiled against integrated build159. ' + report['scope']
    report['limits'].append('This deterministic host full-engine regression keeps synchronous sprite loading. Background loading is independently tested by validation/async159.json; this suite does not measure asynchronous frame arrival.')
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(args.report, flush=True)

if __name__ == '__main__':
    main()
