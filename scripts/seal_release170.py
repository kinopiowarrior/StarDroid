#!/usr/bin/env python3
"""Package release170 only after current source-bound checks and APK verification."""
from pathlib import Path
import argparse, datetime, hashlib, json, zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '4b3f74b0b1963ada8c7ba3b25000f6b2863c63103f133d6d41684091b199b0e8'
REQUIRED = {'android-build170.json', 'android-package170.json', 'signed-package170.json',
            'source-reproduction170.json', 'scope170.json', 'cliff170.json',
    'import-storage170.json', 'native-rar-regression170.json', 'archive-imports170.json', 'import-review170.json'}

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def load(name):
    return json.loads((ROOT / name).read_text())

def verify_source_bindings(value):
    if isinstance(value, dict):
        for key, child in value.items():
            if key == 'sourceSha256' and isinstance(child, dict):
                for name, digest in child.items():
                    target = Path(name)
                    target = target if target.is_absolute() else ROOT / target
                    assert target.is_file() and sha(target) == digest, 'Stale report input: ' + str(target)
            else:
                verify_source_bindings(child)
    elif isinstance(value, list):
        for child in value:
            verify_source_bindings(child)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    parser.add_argument('--apk', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--required-report', action='append', default=[])
    args = parser.parse_args()
    assert sha(args.baseline_source) == BASE_SHA
    with zipfile.ZipFile(args.baseline_source) as archive:
        old = {n.removeprefix('StarDroid-1.8.27/'): hashlib.sha256(archive.read(n)).hexdigest()
               for n in archive.namelist() if not n.endswith('/')}
    assert all((ROOT / n).is_file() for n in old), 'Baseline source file removed'
    # Historical checks remain evidence for their original build, never rewritten as new passes.
    history = {n for n in old if n.startswith(('tests/', 'validation/', 'patches/'))}
    assert all(sha(ROOT / n) == old[n] for n in history), 'Historical evidence or patch changed'
    found = {p.name for p in (ROOT / 'validation').glob('*170.json')}
    required = REQUIRED | set(args.required_report)
    assert required <= found, 'Missing current reports: ' + repr(required - found)
    reports = {}
    for name in sorted(required):
        report = load('validation/' + name)
        assert report.get('passed', report.get('validationPassed')) is True, 'Failed report: ' + name
        verify_source_bindings(report)
        reports['validation/' + name] = sha(ROOT / 'validation' / name)
    native = load('validation/android-build170.json')
    package = load('validation/android-package170.json')
    signed = load('validation/signed-package170.json')
    repro = load('validation/source-reproduction170.json')
    assert native['sourceStableDuringBuild'] and repro['sourcesUnchangedDuringReproduction']
    assert package['inputsStableDuringPackaging'] and signed['payloadUnchanged']
    assert signed['certificateSha256'] == '40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e'
    assert signed['apkSha256'] == sha(args.apk) and signed['apkBytes'] == args.apk.stat().st_size
    for name, digest in native['libraries'].items():
        assert sha(ROOT / name) == digest, 'Stale native library'
    for name, digest in repro['preparedEngineSources'].items():
        assert sha(ROOT / 'native-engine' / name) == digest, 'Stale generated engine'
    for name, digest in repro['preparationInputSha256'].items():
        assert sha(ROOT / name) == digest, 'Stale engine recipe'
    with zipfile.ZipFile(args.apk) as archive:
        assert archive.testzip() is None and len(archive.namelist()) == len(set(archive.namelist()))
        assert set(archive.namelist()) == set(package['unsignedPayload'])
        for name, record in package['unsignedPayload'].items():
            content = archive.read(name)
            assert len(content) == record['bytes'] and hashlib.sha256(content).hexdigest() == record['sha256']
        for name, digest in native['libraries'].items():
            assert hashlib.sha256(archive.read('lib/' + name.removeprefix('native-libs/'))).hexdigest() == digest
    source = set(old)
    for directory in ('app', 'native', 'patches', 'scripts', 'tests', 'validation', 'docs'):
        source.update(str(p.relative_to(ROOT)) for p in (ROOT / directory).rglob('*')
                      if p.is_file() and '__pycache__' not in p.parts and p.suffix != '.pyc')
    source.update({'BUILD-1.8.28.txt', 'VALIDATION.md'})
    source.discard('NATIVE-BUILD.json')
    source.discard('validation/independent-review170.json')
    for name in source:
        path = ROOT / name
        assert path.is_file() and not path.is_symlink() and path.resolve().is_relative_to(ROOT.resolve())
        assert not any(p.startswith('private') or p in ('.tools', 'build-native', 'signing', 'dist') for p in Path(name).parts[:-1]), 'Private/build directory in source: ' + name
        assert path.suffix.lower() not in ('.p12', '.pfx', '.pkcs12', '.jks', '.keystore', '.key', '.apk')
        if path.suffix.lower() in ('.mpq', '.scm', '.scx', '.dds', '.rep', '.sav', '.obwsave'):
            assert name in old and sha(path) == old[name], 'New user/private data in source: ' + name
    changes = sorted(n for n in source if n not in old or sha(ROOT / n) != old[n])
    manifest = {'projectName': 'StarDroid', 'version': '1.8.28', 'versionCode': 170,
                'buildDate': datetime.datetime.now(datetime.timezone.utc).isoformat(),
                'baseSourceSha256': BASE_SHA, 'nativeSimulationVersion': 169,
                'nearbyProtocolBuild': 169, 'multiplayerProtocolBuild': 169,
                'saveSchema': 27, 'readableSaveSchemas': {'minimum': 1, 'maximum': 27},
                'apk': signed, 'nativeLibraries': native['libraries'], 'validation': reports,
                'preparedEngineSources': repro['preparedEngineSources'], 'changedFiles': changes,
                'sources': {n: sha(ROOT / n) for n in sorted(source)},
                'limitations': ['No physical Android GPU, battery, touch or two-phone radio test.',
                                'The exact reported RAR archive was not supplied; see VALIDATION.md for bounded import and cliff-combat checks.']}
    (ROOT / 'NATIVE-BUILD.json').write_text(json.dumps(manifest, indent=2) + '\n')
    source.add('NATIVE-BUILD.json')
    hashes = {**manifest['sources'], 'NATIVE-BUILD.json': sha(ROOT / 'NATIVE-BUILD.json')}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.output, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
        for name in sorted(source):
            archive.write(ROOT / name, 'StarDroid-1.8.28/' + name)
    with zipfile.ZipFile(args.output) as archive:
        assert archive.testzip() is None and len(archive.namelist()) == len(hashes)
        for name, digest in hashes.items():
            assert hashlib.sha256(archive.read('StarDroid-1.8.28/' + name)).hexdigest() == digest
    print(json.dumps({'passed': True, 'files': len(hashes), 'changedFiles': changes,
                      'sourceZipSha256': sha(args.output), 'apkSha256': sha(args.apk)}))

if __name__ == '__main__':
    main()
