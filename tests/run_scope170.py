#!/usr/bin/env python3
"""Verify the import-only update leaves battle rules, rendering and compatibility unchanged."""
from pathlib import Path
import argparse, hashlib, json, re, zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '4b3f74b0b1963ada8c7ba3b25000f6b2863c63103f133d6d41684091b199b0e8'
PREFIX = 'StarDroid-1.8.27/'
# Imported archive decoding is the only changed native production subsystem.
NATIVE_EXCEPTION = 'native/archive/rar_extract.cpp'
PROTECTED = ('native/', 'patches/', 'web/', 'vendor/', 'third_party/')


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    args = parser.parse_args()
    assert sha(args.baseline_source) == BASE_SHA
    with zipfile.ZipFile(args.baseline_source) as archive:
        old = {n.removeprefix(PREFIX): hashlib.sha256(archive.read(n)).hexdigest()
               for n in archive.namelist() if not n.endswith('/')}
        manifest = json.loads(archive.read(PREFIX + 'NATIVE-BUILD.json'))
    protected = {n: h for n, h in old.items() if n.startswith(PROTECTED) and n != NATIVE_EXCEPTION}
    current = {str(p.relative_to(ROOT)) for directory in PROTECTED
               for p in (ROOT / directory).rglob('*') if p.is_file() and '__pycache__' not in p.parts}
    assert current == set(protected) | {NATIVE_EXCEPTION}, 'Unexpected native/gameplay/rendering source addition or removal'
    assert all(sha(ROOT / n) == h for n, h in protected.items()), 'Protected simulation/rendering source changed'
    prepared = {str(p.relative_to(ROOT / 'native-engine')): sha(p)
                for p in (ROOT / 'native-engine').rglob('*') if p.is_file()}
    assert prepared == manifest['preparedEngineSources'], 'Prepared engine differs from build169'
    protocols = ('app/src/main/java/org/openbw/androidtest/RoomProtocol.java',
                 'app/src/main/java/org/openbw/androidtest/NearbyProtocol.java')
    assert all(sha(ROOT / n) == old[n] for n in protocols), 'Multiplayer protocol changed'
    assert re.search(r'\bversionCode 170; versionName \'1\.8\.28\'', (ROOT / 'app/build.gradle').read_text())
    bound = {**protected, **{n: old[n] for n in protocols},
             **{'native-engine/' + n: h for n, h in prepared.items()},
             'app/build.gradle': sha(ROOT / 'app/build.gradle'),
             'tests/run_scope170.py': sha(ROOT / 'tests/run_scope170.py')}
    report = {'passed': True, 'build': 170, 'baselineSourceSha256': BASE_SHA,
              'sourceSha256': bound, 'protectedFiles': len(protected),
              'preparedEngineFiles': len(prepared), 'nativeSimulationVersion': 169,
              'multiplayerProtocolBuild': 169, 'saveSchema': 27,
              'scope': 'Exact-byte comparison of all baseline native/rendering/gameplay source except archive extraction, prepared engine, and network protocol files. No new battle rules or replay/snapshot capability.'}
    (ROOT / 'validation/scope170.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({k: report[k] for k in ('passed', 'protectedFiles', 'preparedEngineFiles', 'nativeSimulationVersion')}))


if __name__ == '__main__':
    main()
