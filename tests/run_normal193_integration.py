#!/usr/bin/env python3
"""Bind the widescreen-only group option to signed StarDroid1.9.3/code182."""
from pathlib import Path
import argparse
import hashlib
import json
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '1bc54c75ec60172d5f9f93600d0cbdad930a46dbfa54209de54056442ec94c50'
CERT = '40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e'
GATES = ('normal193-ui.json', 'normal193-native.json',
         'normal193-android-package.json', 'normal193-signed-package.json')
ALLOWED = {'app/build.gradle', 'app/src/main/AndroidManifest.xml',
           'app/src/main/java/org/openbw/androidtest/NativeSurface.java'}


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--baseline-source', type=Path, required=True)
    p.add_argument('--apk', type=Path, required=True)
    a = p.parse_args()
    assert sha(a.baseline_source) == BASE_SHA
    with zipfile.ZipFile(a.baseline_source) as archive:
        original = {n.removeprefix('StarDroid-1.9.2/'): hashlib.sha256(archive.read(n)).hexdigest()
                    for n in archive.namelist() if not n.endswith('/')}
        native_baseline = json.loads(archive.read('StarDroid-1.9.2/validation/webfix180-android-build.json'))
    inputs = {str(Path(__file__).relative_to(ROOT)): sha(__file__)}
    reports, receipts = {}, {}
    for name in GATES:
        path = ROOT/'validation'/name
        report = json.loads(path.read_text())
        assert report.get('passed') is True and report.get('sourceSha256'), name
        for file, digest in report['sourceSha256'].items():
            assert sha(ROOT/file) == digest, ('Stale validation', name, file)
            assert file not in inputs or inputs[file] == digest, ('Conflicting source', file)
            inputs[file] = digest
        reports[name] = report
        receipts['validation/'+name] = sha(path)
    signed = reports['normal193-signed-package.json']
    assert (signed['version'], signed['versionCode']) == ('1.9.3', 182)
    assert signed['certificateSha256'] == CERT and sha(a.apk) == signed['apkSha256']
    assert signed['payloadUnchanged'] and signed['alignment16KiB']
    assert reports['normal193-native.json']['reusedNative'] is True

    production = {}
    for folder in ('app', 'native', 'native-libs', 'patches'):
        for path in (ROOT/folder).rglob('*'):
            if path.is_file():
                production[str(path.relative_to(ROOT))] = sha(path)
    production['scripts/prepare_native.py'] = sha(ROOT/'scripts/prepare_native.py')
    changed = {n for n, h in production.items() if original.get(n) != h}
    assert changed == ALLOWED, ('Unexpected production scope', sorted(changed))
    assert all(n in inputs for n in changed), ('Untested change', sorted(changed-set(inputs)))
    missing = {n for n in original if n.startswith(('app/', 'native/', 'native-libs/', 'patches/'))}-set(production)
    assert not missing, ('Missing production files', sorted(missing))
    inputs.update(production)
    generated = {n: h for n, h in native_baseline['sourceSha256'].items()
                 if n.startswith('native-engine/')}
    assert generated and all(sha(ROOT/n) == h for n, h in generated.items())
    inputs.update(generated)
    historical = {n: h for n, h in original.items() if n.startswith('validation/')}
    assert historical and all(sha(ROOT/n) == h for n, h in historical.items()), 'Changed historical evidence'
    with zipfile.ZipFile(a.apk) as apk:
        libraries = [n for n in apk.namelist() if n.startswith('lib/') and n.endswith('.so')]
        assert len(libraries) == 6
        for name in libraries:
            assert hashlib.sha256(apk.read(name)).hexdigest() == original['native-libs/'+name.removeprefix('lib/')], name
    manifest = (ROOT/'app/src/main/AndroidManifest.xml').read_text()
    assert 'android:versionCode="182"' in manifest and 'android:versionName="1.9.3"' in manifest
    assert 'android:windowSoftInputMode="adjustNothing"' in manifest
    assert all(sha(ROOT/n) == h for n, h in inputs.items())
    report = {'passed': True, 'version': '1.9.3', 'build': 182,
              'baselineSourceSha256': BASE_SHA, 'sourceSha256': inputs,
              'sourcesUnchangedDuringRun': True, 'receipts': receipts,
              'changedProductionFiles': sorted(changed), 'nativeLibrariesExactlyPreserved': len(libraries),
              'generatedEngineInputsExactlyPreserved': len(generated),
              'historicalReceiptsPreserved': len(historical), 'apkSha256': sha(a.apk),
              'physicalAndroidTested': False,
              'scope': 'Widescreen-only option visibility and effective HUD state, persistence and callback '
                       'checks, exact two-line production diff, Java/resources/DEX packaging and signing; '
                       'prior margin alignment, native rendering, imports and other behavior retained.',
              'limits': ['Host option checks do not constitute a physical Android device test.']}
    (ROOT/'validation/normal193-integration.json').write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps({'passed': True, 'build': 182, 'gates': len(receipts),
                      'changedProductionFiles': sorted(changed), 'nativeLibrariesExactlyPreserved': len(libraries)}))


if __name__ == '__main__':
    main()
