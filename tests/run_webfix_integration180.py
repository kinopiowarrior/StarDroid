#!/usr/bin/env python3
"""Bind the Disruption Web hotfix to its rebuilt APK and published179 baseline."""
from pathlib import Path
import argparse
import hashlib
import json
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '7791e360a29c18e412daef21a07d2256065c252b7bcb957ac1a74fc5a27c8f5f'
CERT = '40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e'
GATES = ('webfix180-effects.json', 'webfix180-review.json',
         'webfix180-native.json', 'webfix180-android-build.json',
         'webfix180-android-package.json', 'webfix180-signed-package.json')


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

    inputs = {str(Path(__file__).relative_to(ROOT)): sha(__file__)}
    receipts, reports = {}, {}
    for name in GATES:
        path = ROOT/'validation'/name
        report = json.loads(path.read_text())
        assert report.get('passed') is True, name
        assert report.get('sourceSha256'), ('Unbound validation', name)
        for file, digest in report['sourceSha256'].items():
            assert sha(ROOT/file) == digest, ('Stale validation', name, file)
            assert file not in inputs or inputs[file] == digest, ('Conflicting input', file)
            inputs[file] = digest
        receipts['validation/'+name] = sha(path)
        reports[name] = report

    signed = reports['webfix180-signed-package.json']
    assert (signed['version'], signed['versionCode']) == ('1.9.2', 180)
    assert signed['certificateSha256'] == CERT and sha(a.apk) == signed['apkSha256']
    assert signed['payloadUnchanged'] and signed['alignment16KiB']
    assert reports['webfix180-native.json']['rebuiltNative'] is True

    # Retain all Java behavior, imports, networking, save format and earlier fixes.
    unchanged = {}
    for file, digest in original.items():
        if file.startswith('app/src/main/java/') or file.startswith('app/src/main/res/') \
                or file in ('native/replay.h', 'native/save_state.h', 'native/runtime.cpp'):
            assert sha(ROOT/file) == digest, ('Unexpected unrelated change', file)
            unchanged[file] = digest
    inputs.update(unchanged)
    historical = {n: h for n, h in original.items() if n.startswith('validation/')}
    assert historical and all(sha(ROOT/n) == h for n, h in historical.items()), 'Changed historical evidence'

    manifest = (ROOT/'app/src/main/AndroidManifest.xml').read_text()
    assert 'android:versionCode="180"' in manifest and 'android:versionName="1.9.2"' in manifest
    assert 'android:windowSoftInputMode="adjustNothing"' in manifest
    production = {}
    for folder in ('app', 'native', 'native-libs', 'patches'):
        for path in (ROOT/folder).rglob('*'):
            if path.is_file():
                production[str(path.relative_to(ROOT))] = sha(path)
    production['scripts/prepare_native.py'] = sha(ROOT/'scripts/prepare_native.py')
    changed = sorted(n for n, h in production.items() if original.get(n) != h)
    assert all(n in inputs for n in changed), ('Untested production input', [n for n in changed if n not in inputs])
    inputs.update(production)
    assert all(sha(ROOT/n) == h for n, h in inputs.items())
    report = {'passed': True, 'version': '1.9.2', 'build': 180,
              'baselineSourceSha256': BASE_SHA, 'sourceSha256': inputs,
              'sourcesUnchangedDuringRun': True, 'receipts': receipts,
              'changedProductionFiles': changed, 'unchangedBehaviorFiles': len(unchanged),
              'historicalReceiptsPreserved': len(historical),
              'apkSha256': sha(a.apk), 'physicalAndroidTested': False,
              'scope': 'Focused Web enhanced-lighting regression, independent visual/source review, '
                       'fresh native binaries and signed package; unchanged Java/import/network '
                       'behavior and preserved published179 evidence.',
              'limits': ['No physical Android GPU test is claimed.',
                         'Historical179 effect parity alone did not establish correct lit Web appearance; '
                         'the new focused regression and visual review supersede that narrow claim.']}
    (ROOT/'validation/webfix180-integration.json').write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps({'passed': True, 'build': 180, 'gates': len(receipts),
                      'changedProductionFiles': changed, 'unchangedBehaviorFiles': len(unchanged)}))


if __name__ == '__main__':
    main()
