#!/usr/bin/env python3
"""Bind independently reviewed 1.9.11 map admission changes to current test evidence."""
from pathlib import Path
import argparse
import hashlib
import json
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = 'fa60a6a33658853007d5b521df7632e2945fc853c8806697f77d2d38eac49b3a'
PREFIX = 'StarDroid-1.9.10/'
GATES = ('map-archive1911.json', 'network-map1911.json', 'map-original1911.json')
PRODUCTION_DIRS = ('app', 'native', 'native-libs', 'patches', 'native-engine', 'vendor', 'third_party')
VERSION_FILES = ('app/build.gradle', 'app/src/main/AndroidManifest.xml')
# Filled after independent inspection of the final implementation and evidence.
REVIEWED_CHANGED = {
    "app/build.gradle": "86ab0ba0f52a6b1253e5c00cb5af906136dab2e4a04e57bd78544b16a8ee868f",
    "app/src/main/AndroidManifest.xml": "fbb8145e65fe19594bf5bf8998bfa2dce1435fd97b18abd32078cd19a1f72169",
    "app/src/main/java/org/openbw/androidtest/NativeMapArchive.java": "95017524ac2ac80276a4db91ce10240d839901315055aea56afa19fd44c8bd63"
}
REVIEWED_DOCUMENTS = {
    "README.md": "30bb821730c2f3121811362b014c7ee7ae972fd9b430cd324e212083434cb782",
    "VALIDATION.md": "1ab18ae8104c60a53f4de6399a66b2b87bb59b1ecf118fe35a79b0536ddd30f1",
    "docs/PLAYER-GUIDE.md": "7a62562eb1db28b8df9e29c3736d48cb75370a41d7ab49ec8da783d220d09e63",
    "docs/CHANGES-1.9.11.md": "2284c7520b2cce898d78b1a47555036c961eec9fa1b0852b8fc07914c0f8a2a7",
    "BUILD-1.9.11.txt": "138b05bd798ab252d30421c1f0dec899c5a452e2f5171308135ee76a5a0e2071"
}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def sha(path):
    return digest(Path(path).read_bytes())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    args = parser.parse_args()
    target = ROOT / 'validation/normal1911-review.json'
    target.unlink(missing_ok=True)
    assert REVIEWED_CHANGED and REVIEWED_DOCUMENTS, 'Final independent review is incomplete'
    assert sha(args.baseline_source) == BASE_SHA, 'Wrong published 1.9.10 source archive'
    with zipfile.ZipFile(args.baseline_source) as archive:
        original = {name.removeprefix(PREFIX): digest(archive.read(name))
                    for name in archive.namelist() if not name.endswith('/')}
        manifest = json.loads(archive.read(PREFIX + 'NATIVE-BUILD.json'))
        assert (manifest['version'], manifest['versionCode']) == ('1.9.10', 191)
        generated = {'native-engine/' + name: value for name, value in manifest['preparedEngineSources'].items()
                     if not name.endswith(('.orig', '.rej'))}
        original.update(generated)
        metadata = {name: archive.read(PREFIX + name).decode() for name in VERSION_FILES}

    inputs = {str(Path(__file__).relative_to(ROOT)): sha(__file__)}
    reports, receipts = {}, {}
    for name in GATES:
        path = ROOT / 'validation' / name
        report = json.loads(path.read_text())
        assert report.get('passed') is True and report.get('sourceSha256'), name
        for flag in ('sourceUnchanged', 'sourceUnchangedDuringRun', 'sourceStableDuringRun',
                     'sourcesUnchangedDuringRun', 'inputsStableDuringRun', 'inputsUnchangedDuringExecution'):
            if flag in report:
                assert report[flag] is True, ('Unstable evidence', name)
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
    expected = {name for name in original if name.startswith(tuple(folder + '/' for folder in PRODUCTION_DIRS))}
    assert not expected - set(production), ('Removed production source', sorted(expected - set(production)))
    changed = {name for name, value in production.items() if original.get(name) != value}
    assert changed == set(REVIEWED_CHANGED), ('Unexpected production delta', sorted(changed))
    assert all(production[name] == value for name, value in REVIEWED_CHANGED.items()), 'Reviewed source changed'
    assert changed - set(VERSION_FILES) <= set(inputs), ('Missing focused evidence', sorted(changed - set(inputs)))
    inputs.update(production)
    for name in VERSION_FILES:
        expected_text = metadata[name].replace('versionCode 191', 'versionCode 192') \
            .replace("versionName '1.9.10'", "versionName '1.9.11'") \
            .replace('android:versionCode="191"', 'android:versionCode="192"') \
            .replace('android:versionName="1.9.10"', 'android:versionName="1.9.11"')
        assert (ROOT / name).read_text() == expected_text, ('Unexpected metadata edit', name)
    assert all(sha(ROOT / name) == value for name, value in generated.items()), 'Prepared engine source changed'
    assert sha(ROOT / 'scripts/prepare_native.py') == original['scripts/prepare_native.py']
    history = {name: value for name, value in original.items() if name.startswith('validation/')}
    assert history and all(sha(ROOT / name) == value for name, value in history.items()), 'Historical evidence changed'
    for name, value in REVIEWED_DOCUMENTS.items():
        assert sha(ROOT / name) == value, ('Reviewed documentation changed', name)
        inputs[name] = value

    java = ROOT / 'app/src/main/java/org/openbw/androidtest'
    assert 'static final int REQUIRED_REVISION = 2;' in (java / 'ImportGeneration160.java').read_text()
    assert 'constexpr uint32_t ENGINE=174;' in (ROOT / 'native/replay.h').read_text()
    assert 'uint64_t version=28;' in (ROOT / 'native/save_state.h').read_text()
    for name in ('NearbyProtocol', 'RoomProtocol'):
        assert 'BUILD = 174' in (java / (name + '.java')).read_text()
    assert 'android:windowSoftInputMode="adjustNothing"' in (ROOT / VERSION_FILES[1]).read_text()
    envelope = reports['map-archive1911.json']
    assert envelope['results']['baseline']['passed'] and envelope['results']['candidate']['passed']
    assert envelope['results']['baseline']['cases'] == envelope['results']['candidate']['cases'] == 66
    assert envelope['results']['candidate']['checks'] == 218 and envelope['nativeScenarioChecks'] == 76
    assert len(envelope['cases']) == 66 and all(row['passed'] for row in envelope['steps'])
    for name, value in envelope['baselineSourceSha256'].items():
        assert original['app/src/main/java/org/openbw/androidtest/' + name] == value, ('Wrong baseline Java', name)
    cases = {row['name']: row for row in envelope['cases']}
    for name in ('ordinary-header-missing-exists', 'zero-packed-sector', 'nonpower-count-highbits-index',
                 'sector-encrypted-fix-wrapped', 'ignored-packed-True', 'localized-reserved-platformbyte',
                 'opaque-trailer', 'exact-whole-limit', 'empty-sector-True-True',
                 'hash-english-over-neutral', 'hash-last-neutral', 'hash-first-localized', 'hash-deleted-chain'):
        assert cases[name]['valid'] and cases[name]['whole'], ('Missing protected-layout coverage', name)
    for name in ('whole-over-limit', 'bad-hash-offset', 'bad-block-count', 'bad-scenario-index',
                 'bad-sector-checksum-outside-True', 'bad-raw-field-2-67108865'):
        assert not cases[name]['valid'], ('Missing boundary rejection', name)
    assert cases['ordinary-sparse']['valid'] and not cases['ordinary-sparse']['whole']
    real = reports['map-original1911.json']
    assert real['baselineSourceSha256'] == BASE_SHA and real['callerInputsUnchanged']
    assert real['nativeSourceFilesVerifiedUnchanged'] == 10
    assert real['java']['baseline']['passed'] and real['java']['candidate']['passed']
    assert len(real['java']['baseline']['maps']) == len(real['java']['candidate']['maps']) == 3
    assert all(row['inspect'] == row['nearby'] == 'Mission archive has invalid bounds'
               and row['priorCachePreserved'] and row['pendingRemoved']
               for row in real['java']['baseline']['maps'])
    assert all(row['inspect'] == row['nearby'] == 'accepted'
               and row['byteExactCache'] and row['pendingRemoved']
               for row in real['java']['candidate']['maps'])
    assert len(real['nativeExtract']) == 3
    assert all(row['nativeReadPassed'] and row['originalAndCachedScenarioEqual']
               for row in real['nativeExtract'])
    assert sum(row['containsScreenshotTitleFamily'] for row in real['nativeExtract']) == 2
    network = reports['network-map1911.json']
    assert network['callerInputsUnchangedDuringRun'] and len(network['maps']) == 4
    assert all(row['passed'] and row['exitCode'] == 0 for row in network['steps'])
    routes = next(row['result'] for row in network['steps'] if row['name'] == 'NetworkMap1911Test')
    assert routes['passed'] and routes['rooms'] == 8 and routes['maps'] == 4
    assert network['compatibility'] == dict(nativeProtocol=174, wireMapLimit=33554432, saveContainerVersions=[1, 2])
    assert network['physicalAndroidTested'] is False and network['physicalWirelessTested'] is False
    assert all(sha(ROOT / name) == value for name, value in inputs.items()), 'Source changed during review'

    report = dict(passed=True, version='1.9.11', build=192, baselineSourceSha256=BASE_SHA,
                  sourceSha256=inputs, sourcesUnchangedDuringRun=True, receipts=receipts,
                  changedProductionSourceFiles=sorted(changed), historicalReceiptsPreserved=len(history),
                  preparedEngineSourceFilesVerified=len(generated),
                  compatibility=dict(nativeProtocol=174, saveSchema=28, importRevision=2),
                  physicalAndroidTested=False,
                  observations=[
                      'The original Poker Defense 7.1.4, 7.1.7 and 7SOLO maps reproduce the reported bounds rejection in published 1.9.10 while their scenarios decode successfully in the native reader.',
                      'Poker Defense 7.1.4 and 7.1.7 contain the same NovaY2 title family visible in the screenshot. The exact reporter archive was not supplied.',
                      'The corrected Java map admission uses physically bounded classic MPQ metadata and preserves opaque protected maps as complete original bytes instead of reconstructing ranges from protector decoys.',
                      'Bounded scenario metadata validation matches native hash selection, wrapped relative offsets, cipher-key rules and sector-table bounds without adding another decompression implementation.',
                      'Original and cached native scenario outputs match, and the actual room/transfer/cache paths preserve original archive bytes for all supplied maps.',
                      'Invalid physical tables preserve the prior active map. Ordinary encrypted caches and the existing large sparse save format remain covered by retained regressions.',
                      'No native parser, renderer, simulation, wire protocol, save schema or import receipt revision changes are included. Historical evidence remains unchanged.'
                  ], limits=[
                      'No physical Android or two-radio multiplayer test was performed; room delivery uses ordered in-memory packets and a deterministic game-engine adapter.',
                      'Scenario extraction and map admission checks are not a complete Poker Defense playthrough.',
                      'Opaque protected archives that cannot fit the existing full-byte save bound are rejected rather than sparsely reconstructed from untrusted packed-size metadata.',
                      'APK construction, signing and publication are separate release gates.'
                  ])
    target.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({key: report[key] for key in ('passed', 'version', 'build', 'changedProductionSourceFiles', 'historicalReceiptsPreserved')}))


if __name__ == '__main__':
    main()
