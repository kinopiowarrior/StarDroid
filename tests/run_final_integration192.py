#!/usr/bin/env python3
"""Bind final build179 release checks to one assembled normal1.9.2 source tree."""
from pathlib import Path
import argparse
import hashlib
import json
import re
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = 'e4f4cd4a966a76ef75de4be4fa8de3537ba35f896a82e6b16f6a282eb2cbfc51'
GATES = ('final-app192.json', 'final-import192.json', 'final-effects192.json',
         'final-retained192.json', 'final-review192.json', 'final-native192.json',
         'final-android-build192.json', 'final-android-package192.json',
         'final-signed-package192.json')


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--baseline-source', type=Path, required=True)
    p.add_argument('--apk', type=Path, required=True)
    a = p.parse_args()
    assert sha(a.baseline_source) == BASE_SHA
    with zipfile.ZipFile(a.baseline_source) as archive:
        original = {name.removeprefix('StarDroid-1.9.2/'): hashlib.sha256(archive.read(name)).hexdigest()
                    for name in archive.namelist() if not name.endswith('/')}
    inputs = {str(Path(__file__).relative_to(ROOT)): sha(__file__)}
    receipts = {}
    reports = {}
    for name in GATES:
        path = ROOT/'validation'/name
        report = json.loads(path.read_text())
        assert report.get('passed') is True, name
        assert report.get('sourceSha256'), ('Unbound validation', name)
        for file, digest in report['sourceSha256'].items():
            assert sha(ROOT/file) == digest, ('Stale validation', name, file)
            if file in inputs:
                assert inputs[file] == digest, ('Different tested source', file)
            inputs[file] = digest
        receipts['validation/'+name] = sha(path)
        reports[name] = report
    signed = reports['final-signed-package192.json']
    assert (signed['version'], signed['versionCode']) == ('1.9.2', 179)
    assert sha(a.apk) == signed['apkSha256']
    assert signed['certificateSha256'] == '40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e'
    assert signed['payloadUnchanged'] and signed['alignment16KiB']
    assert reports['final-native192.json']['rebuiltNative'] is True
    assert reports['final-import192.json']['requiredExtractionRevision'] == 2

    # Preserve the exact previously tested network, gameplay schema and import contract.
    same = ['native/replay.h', 'native/save_state.h']
    same += ['app/src/main/java/org/openbw/androidtest/'+name+'.java' for name in
             ('RoomProtocol', 'NearbyProtocol', 'RoomMatch', 'RoomSnapshot',
              'NativeNearby', 'LocalTransport', 'CoreImport175', 'ImportGeneration160',
              'NativeTextInput192', 'GameLanguage', 'GameLocales149',
              'CampaignTitles192', 'ControlSettings', 'RemasteredArt', 'SideControls192')]
    for file in same:
        assert sha(ROOT/file) == original[file], ('Unexpected unrelated change', file)
        inputs[file] = sha(ROOT/file)
    surface = (ROOT/'app/src/main/java/org/openbw/androidtest/NativeSurface.java').read_text()
    for removed in ('openCampaignAccess192', 'drawCampaignAccess192', 'confirmCampaignAccess192'):
        assert removed not in surface
    assert 'setCampaignUnlockAll152' in surface
    manifest = (ROOT/'app/src/main/AndroidManifest.xml').read_text()
    assert 'android:versionCode="179"' in manifest and 'android:versionName="1.9.2"' in manifest
    assert 'android:windowSoftInputMode="adjustNothing"' in manifest

    production = {}
    for folder in ('app', 'native', 'native-libs', 'patches'):
        for path in (ROOT/folder).rglob('*'):
            if path.is_file():
                production[str(path.relative_to(ROOT))] = sha(path)
    production['scripts/prepare_native.py'] = sha(ROOT/'scripts/prepare_native.py')
    changed = sorted(name for name, digest in production.items() if original.get(name) != digest)
    assert all(name in inputs for name in changed), ('Untested production input', [n for n in changed if n not in inputs])
    inputs.update(production)
    assert all(sha(ROOT/path) == digest for path, digest in inputs.items())
    report = {'passed': True, 'version': '1.9.2', 'build': 179,
              'baselineSourceSha256': BASE_SHA, 'sourceSha256': inputs,
              'sourcesUnchangedDuringRun': True, 'receipts': receipts,
              'changedProductionFiles': changed, 'unchangedContracts': same,
              'apkSha256': sha(a.apk), 'physicalAndroidTested': False,
              'scope': 'Current-source validation consistency, retained1.9 import contract, '
                       'unchanged network/gameplay schemas and prior1.9.2 input/localization fixes, '
                       'App Options-only campaign unlock, rebuilt signed APK and matched source inputs.',
              'limits': ['This combines executed focused tests and native build/signing receipts; it is not a physical-device run.',
                         'Desktop EGL/Mesa output does not prove every Android GPU driver.',
                         'No new online transport or game-data format is introduced.']}
    (ROOT/'validation/final-integration192.json').write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps({'passed': True, 'build': 179, 'gates': len(receipts),
                      'changedProductionFiles': changed}))


if __name__ == '__main__':
    main()
