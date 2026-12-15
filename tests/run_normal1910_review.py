#!/usr/bin/env python3
"""Bind independently reviewed 1.9.10 source-import changes to executed regression evidence.

This gate preserves the sealed 1.9.9 renderer, engine, save/import contracts and
historical evidence. APK compilation, signing and publication are separate gates.
"""
from pathlib import Path
import argparse
import hashlib
import json
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = 'de9ebffb27b9e230cf0056e74ac01d76bda7ad1e52040c8148c25f4fa0669463'
PREFIX = 'StarDroid-1.9.9/'
GATES = ('patch-diagnosis1910.json', 'source-import1910.json', 'retained-import1910.json')
PRODUCTION_DIRS = ('app', 'native', 'patches', 'native-engine', 'vendor', 'third_party')
VERSION_FILES = ('app/build.gradle', 'app/src/main/AndroidManifest.xml')
# Filled only after independent inspection of the final implementations.
REVIEWED_CHANGED = {
    "app/build.gradle": "93fba467e5e5e92143f704eb12e13dad52b2e9dec9f1cdd4b5a3f9bcfca51e28",
    "app/src/main/AndroidManifest.xml": "4333369385cc145ffb18e6d3aaabbbc6094e419c5cc82c3a2f79409ce7a3ad99",
    "app/src/main/assets/native/ui-languages.tsv": "18c4cb9ee0dfc1c8c799e8da8f31690f695d8148e48a023397e363a3badf644d",
    "app/src/main/java/org/openbw/androidtest/GameArchiveImport145.java": "d979626f8cf607ef108d87c2fd5a1b81459796c004735dfcbfd396b8df7be72f",
    "app/src/main/java/org/openbw/androidtest/GameContentImport.java": "510564486bae378ef3d79a4a9ca6f90e485b73678795e8525d018a1817c8f7d8",
    "app/src/main/java/org/openbw/androidtest/GameDataPatch118.java": "f6b7635fe330b03c601c69ce8b451cfded58d0e2b8e1b2bce0f4bd4214252aab",
    "app/src/main/java/org/openbw/androidtest/GameFolderDocuments199.java": "bd73d82cb3c5b5811d96c0ea4ca05883572b835704dd73819a4def20fcd57efc",
    "app/src/main/java/org/openbw/androidtest/GameImportSource1910.java": "7466a3d617edd2862f966df63e4ba82de56312f49fda60836afa976adf7be805",
    "app/src/main/java/org/openbw/androidtest/MainActivity.java": "47558550a0a1094bf3152f0b53c4e19f548034d26e513e741acdd199630d9d19"
}
REVIEWED_DOCUMENTS = {
    "README.md": "042eb1806eb58fac00643eb7ab249a81557d66d2a5c2a6fd7e9358525c1fe90f",
    "VALIDATION.md": "d3df56292f9379880d11c0f468adf548500a7b78078be290575ac2f5dcb0104e",
    "docs/PLAYER-GUIDE.md": "d2ec28625ef118882e58536bcec5c0280c17eeee3a3ffe3d2aaac4e0e410051c",
    "docs/CHANGES-1.9.10.md": "284ad10c7d947deaf328a07e189c1f5d2b44f87fe1b66f7e8e60f8c943c395a0",
    "BUILD-1.9.10.txt": "cf9155f7ff79dbbe3f7777004690ca1141d5b797207ff31464ef0c47bd75bc37"
}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def sha(path):
    return digest(Path(path).read_bytes())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    args = parser.parse_args()
    target = ROOT / 'validation/normal1910-review.json'
    target.unlink(missing_ok=True)
    assert REVIEWED_CHANGED, 'Final production review is not complete'
    assert sha(args.baseline_source) == BASE_SHA, 'Wrong published 1.9.9 source archive'
    with zipfile.ZipFile(args.baseline_source) as archive:
        original = {name.removeprefix(PREFIX): digest(archive.read(name))
                    for name in archive.namelist() if not name.endswith('/')}
        manifest = json.loads(archive.read(PREFIX + 'NATIVE-BUILD.json'))
        assert (manifest['version'], manifest['versionCode']) == ('1.9.9', 190)
        generated = {'native-engine/' + name: value for name, value in manifest['preparedEngineSources'].items()
                     if not name.endswith(('.orig', '.rej'))}
        original.update(generated)
        version_text = {name: archive.read(PREFIX + name).decode() for name in VERSION_FILES}

    inputs = {str(Path(__file__).relative_to(ROOT)): sha(__file__)}
    reports, receipts = {}, {}
    for name in GATES:
        path = ROOT / 'validation' / name
        report = json.loads(path.read_text())
        assert report.get('passed') is True and report.get('sourceSha256'), name
        for flag in ('sourceUnchanged', 'sourceUnchangedDuringRun', 'sourceStableDuringRun',
                     'sourcesUnchangedDuringRun', 'inputsStableDuringRun', 'inputsUnchangedDuringExecution'):
            if flag in report:
                assert report[flag] is True, ('Unstable focused evidence', name)
        for relative, value in report['sourceSha256'].items():
            assert not Path(relative).is_absolute() and '..' not in Path(relative).parts
            assert sha(ROOT / relative) == value, ('Stale focused evidence', name, relative)
            assert relative not in inputs or inputs[relative] == value, ('Conflicting input', relative)
            inputs[relative] = value
        reports[name] = report
        receipts['validation/' + name] = sha(path)

    production = {str(path.relative_to(ROOT)): sha(path) for folder in PRODUCTION_DIRS
                  for path in (ROOT / folder).rglob('*')
                  if path.is_file() and not path.name.endswith(('.orig', '.rej', '.pyc'))}
    production['scripts/prepare_native.py'] = sha(ROOT / 'scripts/prepare_native.py')
    prefixes = tuple(folder + '/' for folder in PRODUCTION_DIRS)
    expected = {name for name in original if name.startswith(prefixes)}
    assert not expected - set(production), ('Removed production source', sorted(expected - set(production)))
    changed = {name for name, value in production.items() if original.get(name) != value}
    assert changed == set(REVIEWED_CHANGED), ('Unexpected production delta', sorted(changed))
    assert all(production[name] == value for name, value in REVIEWED_CHANGED.items()), 'Reviewed implementation changed'
    assert changed - set(VERSION_FILES) <= set(inputs), ('Change lacks focused evidence', sorted(changed - set(inputs)))
    inputs.update(production)
    for name in VERSION_FILES:
        expected_text = version_text[name].replace('versionCode 190', 'versionCode 191') \
            .replace("versionName '1.9.9'", "versionName '1.9.10'") \
            .replace('android:versionCode="190"', 'android:versionCode="191"') \
            .replace('android:versionName="1.9.9"', 'android:versionName="1.9.10"')
        assert (ROOT / name).read_text() == expected_text, ('Non-version metadata edit', name)
    assert all(sha(ROOT / name) == value for name, value in generated.items()), 'Prepared gameplay/renderer source changed'
    assert sha(ROOT / 'scripts/prepare_native.py') == original['scripts/prepare_native.py'], 'Engine preparation changed'
    history = {name: value for name, value in original.items() if name.startswith('validation/')}
    assert history and all(sha(ROOT / name) == value for name, value in history.items()), 'Historical evidence changed'

    java = ROOT / 'app/src/main/java/org/openbw/androidtest'
    assert 'static final int REQUIRED_REVISION = 2;' in (java / 'ImportGeneration160.java').read_text()
    assert 'constexpr uint32_t ENGINE=174;' in (ROOT / 'native/replay.h').read_text()
    assert 'uint64_t version=28;' in (ROOT / 'native/save_state.h').read_text()
    for name in ('NearbyProtocol', 'RoomProtocol'):
        assert 'BUILD = 174' in (java / (name + '.java')).read_text()
    assert 'android:windowSoftInputMode="adjustNothing"' in (ROOT / VERSION_FILES[1]).read_text()
    diagnosis = reports['patch-diagnosis1910.json']
    assert diagnosis['diagnosticJniIsolatedFromGameError'] and diagnosis['nativeProductionChanges'] is False
    assert diagnosis['callerInputsUnchangedDuringRun'] and diagnosis['summary']['checks'] >= 12
    assert diagnosis['generatedCore']['passed'] and diagnosis['generatedCore']['coreFiles'] == 2881
    assert diagnosis['generatedCore']['archiveBytes'] == 208678764
    assert all(row['members'] > 0 for row in diagnosis['decodedStreams'].values())
    assert all(item['passed'] for item in diagnosis['checks'])
    assert diagnosis['nativeSourceBaseline']['publishedSourceSha256'] == BASE_SHA
    assert diagnosis['nativeSourceBaseline']['unchanged'] and diagnosis['nativeSourceBaseline']['filesCompared'] == 98
    source_import = reports['source-import1910.json']
    assert source_import['publishedSourceZipSha256'] == BASE_SHA
    assert source_import['cases'] >= 31 and source_import['checks'] >= 186
    for item in ('art-only patch with no version probe members', 'sound-only patch', 'same-size non-fixture archive', 'extracted published source folder'):
        assert 'PASS '+item in source_import['output'],('Missing import coverage',item)
    retained = reports['retained-import1910.json']
    assert (retained['version'], retained['build'], retained['requiredExtractionRevision']) == ('1.9.10', 191, 2)
    assert len(retained['results']) == 6 and retained['results'][0]['preservedInstalls'] == 15
    assert retained['results'][0]['cases'] == 22 and retained['results'][0]['passed']
    assert all(value.get('passed') for value in retained['results'])
    assert len(retained['importContractContinuity']) == 3
    assert retained['privateFixtureUpgrades']['sourceFilesUntouched'] is True
    assert len(retained['privateFixtureUpgrades']['replacedEntries']) >= 12
    for name,value in REVIEWED_DOCUMENTS.items():
        assert sha(ROOT/name)==value,('Reviewed documentation changed',name)
        inputs[name]=value
    assert all(sha(ROOT / name) == value for name, value in inputs.items()), 'Sources changed during review'
    report = dict(
        passed=True, version='1.9.10', build=191, baselineSourceSha256=BASE_SHA,
        sourceSha256=inputs, sourcesUnchangedDuringRun=True, receipts=receipts,
        changedProductionSourceFiles=sorted(changed), historicalReceiptsPreserved=len(history),
        preparedEngineSourceFilesVerified=len(generated),
        compatibility=dict(nativeProtocol=174, saveSchema=28, importRevision=2),
        observations=[
            'The quoted Invalid or unsupported patch text is an optional read-only version diagnostic, not an import result or fatal game error.',
            'Current native decoding and the Java diagnostic pass with the supplied original patch and the complete Classic core produced from the official CASC installation. No native format or renderer edit is warranted.',
            'The published developer source ZIP contains three synthetic test MPQs. Selecting them as core game files passed the old importer and reproduces the quoted diagnostic rejection; the new importer rejects those exact authored bytes before commit.',
            'Developer source detection requires paired app/build.gradle and app/src/main/AndroidManifest.xml under one project prefix with StarDroid package content. Archive names alone do not reject legitimate game data.',
            'The optional patch diagnostic identifies already imported copies of the exact source test fixtures as developer test data after confirming a stable file hash; no existing import is cleared or forcibly migrated.',
            'The import admission policy does not require diagnostic fingerprint members or an official patch hash, preserving otherwise accepted modified art/sound-only archives.',
            'Cancellation, failure and source rejection preserve existing imported files and player data; prior import receipts remain valid without migration.',
            'All prepared gameplay/renderer source, save/network contracts, native parser implementations and historical validation remain identical to published 1.9.9.'
        ], physicalAndroidTested=False,
        limits=[
            'The reporter did not provide the selected file. Reproducing the same status with the bundled synthetic patch does not prove that they imported it.',
            'The exact source-fixture hash guard does not attempt general corruption detection or support new patch formats.',
            'A full developer source ZIP nested inside another archive still reaches the existing 4,096-entry bound; it is rejected safely with the size/count error. A bounded nested source project receives the new source explanation.',
            'Android document providers and worker lifecycle are exercised through host adapters, not a physical phone.',
            'APK construction, signing and publication are separate release gates.'
        ])

    target.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({key: report[key] for key in ('passed', 'version', 'build', 'changedProductionSourceFiles', 'historicalReceiptsPreserved')}))


if __name__ == '__main__':
    main()
