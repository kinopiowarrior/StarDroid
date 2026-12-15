#!/usr/bin/env python3
"""Validate release 1.8.15 inputs and create the distributable source archive."""
from pathlib import Path
import argparse, datetime, hashlib, json, zipfile

ROOT = Path(__file__).resolve().parents[1]
def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('base-source', 'apk', 'output'):
        parser.add_argument('--' + name, type=Path, required=True)
    args = parser.parse_args()
    with zipfile.ZipFile(args.base_source) as archive:
        prefix = archive.namelist()[0].split('/', 1)[0] + '/'
        old = {n[len(prefix):] for n in archive.namelist() if not n.endswith('/')}
        baseline_prepared = json.loads(archive.read(prefix + 'NATIVE-BUILD.json'))['preparedEngineSources']
        old_app = {n for n in old if n.startswith('app/')}
        new_app = {str(p.relative_to(ROOT)) for p in (ROOT / 'app').rglob('*') if p.is_file()}
        assert new_app == old_app, 'Unexpected app inventory change'
        changed_app = sorted(n for n in old_app if hashlib.sha256(archive.read(prefix + n)).hexdigest() != sha(ROOT / n))
        expected = {'app/build.gradle'} | {'app/src/main/java/org/openbw/androidtest/' + name + '.java'
            for name in ('NativeHud',)}
        assert set(changed_app) == expected, 'Unexpected app changes: ' + repr(changed_app)
        # Only libopenbw needs the placement and starfield updates. Preserve all
        # unrelated native sources, assets, codecs and archive implementation.
        for name in old:
            if name.startswith(('native/', 'vendor/', 'third_party/')) or (name.startswith('native-libs/') and not name.endswith('/libopenbw.so')):
                assert hashlib.sha256(archive.read(prefix + name)).hexdigest() == sha(ROOT / name), 'Unrelated native input changed: ' + name
        assert {str(p.relative_to(ROOT)) for p in (ROOT / 'native').rglob('*') if p.is_file()} - old == {'native/classic_stars157.h'}, 'Unexpected new native sources'
        for name in old:
            if name.startswith('patches/'):
                assert hashlib.sha256(archive.read(prefix + name)).hexdigest() == sha(ROOT / name), 'Historical patch changed: ' + name
        assert {str(p.relative_to(ROOT)) for p in (ROOT / 'patches').rglob('*') if p.is_file()} - old == {'patches/native-placement157.patch', 'patches/native-stars157.patch'}

    native = json.loads((ROOT / 'validation/android-build157.json').read_text())
    reconstruction = json.loads((ROOT / 'validation/source-reproduction157.json').read_text())
    assert native['passed'] and reconstruction['passed']
    prepared = reconstruction['preparedEngineSources']
    assert set(prepared) == set(baseline_prepared), 'Unexpected prepared engine inventory change'
    assert {n for n in prepared if prepared[n] != baseline_prepared[n]} == {'web/sandbox.h', 'ui/ui.h'}, 'Unexpected prepared engine changes'
    for name, digest in native['sourceSha256'].items():
        assert sha(ROOT / name) == digest, 'Stale native build: ' + name
    for name, digest in native['libraries'].items():
        assert sha(ROOT / name) == digest, 'Changed native binary: ' + name
    for name, digest in reconstruction['preparedEngineSources'].items():
        assert sha(ROOT / 'native-engine' / name) == digest, 'Stale prepared tree: ' + name
    for name, digest in reconstruction['preparationInputSha256'].items():
        assert sha(ROOT / name) == digest, 'Stale reproduction input: ' + name

    reports = {}
    required = {'android-build157.json', 'source-reproduction157.json', 'signed-package157.json',
                'hud-details157.json', 'stars157.json', 'stars-gpu157.json', 'zoom-diagnosis157.json', 'placement157.json',
                'placement-lifecycle157.json', 'placement-gpu157.json'}
    present = {p.name for p in (ROOT / 'validation').glob('*157.json')}
    assert required <= present, 'Missing reports: ' + repr(required - present)
    for path in sorted((ROOT / 'validation').glob('*157.json')):
        report = json.loads(path.read_text())
        assert report.get('passed') is True, 'Failed report: ' + path.name
        for key in ('sourceSha256', 'sources', 'sha256', 'preparationInputSha256'):
            values = report.get(key)
            if isinstance(values, dict):
                for name, digest in values.items():
                    if isinstance(digest, str) and len(digest) == 64 and (ROOT / name).is_file():
                        assert sha(ROOT / name) == digest, 'Stale report ' + path.name + ': ' + name
        reports[str(path.relative_to(ROOT))] = sha(path)
    package = json.loads((ROOT / 'build-native/offline-apk/package-report.json').read_text())
    signed = json.loads((ROOT / 'validation/signed-package157.json').read_text())
    assert package['versionName'] == '1.8.15' and package['versionCode'] == 157
    assert signed['apkSha256'] == sha(args.apk)
    for name, digest in package['javaSources'].items():
        assert sha(ROOT / name) == digest, 'Stale Java build: ' + name
    with zipfile.ZipFile(args.apk) as archive:
        for entry in package['entries']:
            assert hashlib.sha256(archive.read(entry['name'])).hexdigest() == entry['sha256']

    source = set(old)
    for folder in ('app', 'native', 'patches', 'scripts', 'tests', 'validation', 'docs', 'native-libs'):
        source.update(str(p.relative_to(ROOT)) for p in (ROOT / folder).rglob('*') if p.is_file())
    source.update(('BUILD-1.8.15.txt', 'VALIDATION.md'))
    source.discard('NATIVE-BUILD.json')
    source = {n for n in source if (ROOT / n).is_file() and '__pycache__' not in Path(n).parts
              and not n.endswith(('.pyc', '.orig', '.rej'))}
    for name in source:
        path = Path(name)
        assert not any(part in ('.tools', 'build-native', 'dist', 'signing', 'signing-private') for part in path.parts)
        assert path.suffix.lower() not in ('.p12', '.jks', '.keystore')
    manifest = {
        'projectName': 'StarDroid', 'version': '1.8.15', 'versionCode': 157,
        'status': 'Signed Android build', 'buildDate': datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'ndk': 'r27d', 'api': 26, 'targetApi': 35, 'nativeEngineRebuilt': True,
        'nativeEngineVersion': 'StarDroid-1.8.15', 'nativeSimulationVersion': 151,
        'nearbyProtocolBuild': 151, 'multiplayerProtocolBuild': 151, 'saveSchema': 22,
        'baseSourceSha256': sha(args.base_source), 'applicationChangesFrom1814': changed_app,
        'nativeChanges': 'Placement fill rendering and Classic starfield only; simulation validator and protocols unchanged.',
        'apk': signed, 'nativeLibraries': native['libraries'], 'validation': reports,
        'nativeReconstructionReceipt': 'validation/source-reproduction157.json',
        'androidBuildReceipt': 'validation/android-build157.json',
        'preparedEngineSources': reconstruction['preparedEngineSources'],
        'sources': {n: sha(ROOT / n) for n in sorted(source)},
        'limitations': ['No physical Android or live wireless multiplayer test',
                        'No full retail campaign playthrough', 'Offline packaging; Android lint not run']}
    (ROOT / 'NATIVE-BUILD.json').write_text(json.dumps(manifest, indent=2) + '\n')
    source.add('NATIVE-BUILD.json')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.output, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
        for name in sorted(source):
            archive.write(ROOT / name, 'StarDroid-1.8.15/' + name)
    with zipfile.ZipFile(args.output) as archive:
        assert archive.testzip() is None and len(archive.namelist()) == len(source)
    (args.output.parent / 'SHA256SUMS.txt').write_text('\n'.join(
        sha(p) + '  ' + p.name for p in (args.apk, args.output)) + '\n')
    print(json.dumps({'passed': True, 'sourceFiles': len(source), 'reports': len(reports),
                      'apkSha256': sha(args.apk), 'sourceSha256': sha(args.output)}))

if __name__ == '__main__':
    main()
