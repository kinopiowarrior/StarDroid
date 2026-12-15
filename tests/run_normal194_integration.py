#!/usr/bin/env python3
"""Bind the two Zerg command fixes to the signed StarDroid 1.9.4 package."""
from pathlib import Path
import argparse
import hashlib
import json
import shutil
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '54623d26f0bbada50eb4e02e6cf7ba0e7429da69c1fceec7bb20e6f9f0134586'
CERT = '40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e'
GATES = ('normal194-larva.json', 'normal194-spore.json', 'normal194-review.json',
         'normal194-android-build.json', 'normal194-native.json',
         'normal194-android-package.json', 'normal194-signed-package.json')
PATCHES = ('native-larva183.patch', 'native-spore183.patch')
METADATA = ('app/build.gradle', 'app/src/main/AndroidManifest.xml')
REQUIRED_CHANGED = set(METADATA) | {'scripts/prepare_native.py'} | {
    'patches/' + name for name in PATCHES} | {
    'native-libs/' + abi + '/libopenbw.so' for abi in ('arm64-v8a', 'x86_64')}
PRODUCTION_DIRS = ('app', 'native', 'native-libs', 'patches', 'vendor', 'third_party')


def digest(data):
    return hashlib.sha256(data).hexdigest()


def sha(path):
    return digest(Path(path).read_bytes())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    parser.add_argument('--apk', type=Path, required=True)
    args = parser.parse_args()
    report_path = ROOT / 'validation/normal194-integration.json'
    report_path.unlink(missing_ok=True)
    assert sha(args.baseline_source) == BASE_SHA, 'Wrong published baseline'
    with zipfile.ZipFile(args.baseline_source) as archive:
        original = {n.removeprefix('StarDroid-1.9.3/'): digest(archive.read(n))
                    for n in archive.namelist() if not n.endswith('/')}
        old_native = json.loads(archive.read('StarDroid-1.9.3/validation/normal193-native.json'))
        # All app code and resources remain unchanged; metadata changes only the release number.
        for rel in METADATA:
            prior = archive.read('StarDroid-1.9.3/' + rel).decode()
            expected = prior.replace('1.9.3', '1.9.4')
            expected = expected.replace('versionCode 182', 'versionCode 183')
            expected = expected.replace('versionCode="182"', 'versionCode="183"')
            assert (ROOT / rel).read_text() == expected, ('Unexpected metadata edit', rel)
        prepare = (ROOT / 'scripts/prepare_native.py').read_text()
        for name in PATCHES:
            line = "    apply_source_patch(fresh, '" + name + "')\n"
            assert prepare.count(line) == 1
            prepare = prepare.replace(line, '')
        assert prepare == archive.read('StarDroid-1.9.3/scripts/prepare_native.py').decode()

    inputs = {str(Path(__file__).relative_to(ROOT)): sha(__file__)}
    reports, receipts = {}, {}
    for name in GATES:
        path = ROOT / 'validation' / name
        report = json.loads(path.read_text())
        assert report.get('passed') is True and report.get('sourceSha256'), name
        for rel, value in report['sourceSha256'].items():
            assert sha(ROOT / rel) == value, ('Stale evidence', name, rel)
            assert rel not in inputs or inputs[rel] == value, ('Conflicting source', rel)
            inputs[rel] = value
        reports[name] = report
        receipts['validation/' + name] = sha(path)

    signed = reports['normal194-signed-package.json']
    assert (signed['version'], signed['versionCode']) == ('1.9.4', 183)
    assert signed['certificateSha256'] == CERT and sha(args.apk) == signed['apkSha256']
    assert signed['payloadUnchanged'] and signed['alignment16KiB'] and signed['v2'] and signed['v3']
    build, native = reports['normal194-android-build.json'], reports['normal194-native.json']
    package = reports['normal194-android-package.json']
    assert build['build'] == 183 and build['sourceStableDuringBuild']
    assert {r['abi'] for r in build['abis']} == {'arm64-v8a', 'x86_64'}
    assert native['rebuiltNative'] is True and native['reusedNative'] is False
    assert native['nativeLibraries'] == build['libraries'] == package['nativeLibraries']
    assert native['nativeBuildReceiptSha256'] == receipts['validation/normal194-android-build.json']
    assert package['nativeReceiptSha256'] == receipts['validation/normal194-native.json']
    assert signed['packageReceiptSha256'] == receipts['validation/normal194-android-package.json']

    production = {str(p.relative_to(ROOT)): sha(p) for folder in PRODUCTION_DIRS
                  for p in (ROOT / folder).rglob('*') if p.is_file()}
    production['scripts/prepare_native.py'] = sha(ROOT / 'scripts/prepare_native.py')
    changed = {n for n, value in production.items() if original.get(n) != value}
    permitted = REQUIRED_CHANGED | set(build['libraries'])
    assert REQUIRED_CHANGED <= changed <= permitted, ('Unexpected production scope', sorted(changed))
    assert all(n in inputs for n in changed), ('Unverified production change', sorted(changed - set(inputs)))
    prefixes = tuple(folder + '/' for folder in PRODUCTION_DIRS)
    missing = {n for n in original if n.startswith(prefixes)} - set(production)
    assert not missing, ('Removed production file', sorted(missing))
    inputs.update(production)

    # Only sandbox.h may differ in the canonical generated engine. GNU patch backup
    # files are not compiler inputs and can change as the ordered stack is extended.
    old_engine = {n: h for n, h in old_native['preparedEngineSources'].items()
                  if not n.endswith(('.orig', '.rej'))}
    current_engine = {str(p.relative_to(ROOT / 'native-engine')): sha(p)
                      for p in (ROOT / 'native-engine').rglob('*')
                      if p.is_file() and not p.name.endswith(('.orig', '.rej'))}
    assert set(current_engine) == set(old_engine), 'Generated engine inventory changed'
    engine_delta = {n for n, h in current_engine.items() if old_engine[n] != h}
    assert engine_delta == {'web/sandbox.h'}, ('Unexpected generated change', sorted(engine_delta))
    with tempfile.TemporaryDirectory(prefix='normal194-reverse-') as temporary:
        tree = Path(temporary)
        (tree / 'web').mkdir()
        shutil.copy2(ROOT / 'native-engine/web/sandbox.h', tree / 'web/sandbox.h')
        for name in reversed(PATCHES):
            subprocess.run(['patch', '--batch', '--fuzz=0', '-R', '-p1', '-i', str(ROOT / 'patches' / name)],
                           cwd=tree, check=True, capture_output=True)
        assert sha(tree / 'web/sandbox.h') == old_engine['web/sandbox.h'], 'Patch contains unrelated edits'
    inputs.update({'native-engine/' + n: h for n, h in current_engine.items()})

    historical = {n: h for n, h in original.items() if n.startswith('validation/')}
    assert historical and all(sha(ROOT / n) == h for n, h in historical.items()), 'Historical evidence modified'
    with zipfile.ZipFile(args.apk) as apk:
        libraries = {n: digest(apk.read(n)) for n in apk.namelist() if n.startswith('lib/') and n.endswith('.so')}
        assert len(libraries) == 6
        assert libraries == {'lib/' + n.removeprefix('native-libs/'): h for n, h in build['libraries'].items()}
    manifest = (ROOT / 'app/src/main/AndroidManifest.xml').read_text()
    assert 'android:windowSoftInputMode="adjustNothing"' in manifest
    assert all(sha(ROOT / n) == h for n, h in inputs.items()), 'Inputs changed during integration'
    report = {'passed': True, 'version': '1.9.4', 'build': 183,
              'baselineSourceSha256': BASE_SHA, 'sourceSha256': inputs,
              'sourcesUnchangedDuringRun': True, 'receipts': receipts,
              'changedProductionFiles': sorted(changed), 'generatedEngineChanges': sorted(engine_delta),
              'generatedEngineFilesCompared': len(current_engine), 'patchesReverseToPublishedBaseline': True,
              'historicalReceiptsPreserved': len(historical), 'nativeLibrariesVerified': len(libraries),
              'rebuiltNative': True, 'apkSha256': sha(args.apk), 'physicalAndroidTested': False,
              'scope': 'Focused native command regressions, production source review, exact production delta, '
                       'both Android ABI rebuilds, Java/resources/DEX packaging and same-certificate signing.',
              'limits': ['Controlled host fixtures do not constitute physical Android or retail-game testing.']}
    report_path.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({k: report[k] for k in ('passed', 'version', 'build', 'changedProductionFiles',
                                           'generatedEngineChanges', 'nativeLibrariesVerified')}))


if __name__ == '__main__':
    main()
