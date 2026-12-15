#!/usr/bin/env python3
"""Bind independently reviewed 1.9.9 import changes to executed regression evidence.

This gate preserves the sealed 1.9.8 renderer, engine, save/import contracts and
historical evidence. APK compilation, signing and publication are separate gates.
"""
from pathlib import Path
import argparse
import hashlib
import json
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = 'bab1f53d81bf853112347484bf16f62a684d9b0876c3526d21e3d3913bb50232'
PREFIX = 'StarDroid-1.9.8/'
GATES = ('casc-baseline199.json', 'casc-import199.json', 'folder-import199.json', 'retained-import199.json', 'archive-regression199.json')
PRODUCTION_DIRS = ('app', 'native', 'patches', 'native-engine', 'vendor', 'third_party')
VERSION_FILES = ('app/build.gradle', 'app/src/main/AndroidManifest.xml')
# Filled only after independent inspection of the final implementations.
REVIEWED_CHANGED = {
    "app/build.gradle": "e91bc96c8ceea3a12e64baa6e08b090869581087b03965497bdb3d49ee469bfe",
    "app/src/main/AndroidManifest.xml": "8a578bbae1c12baf56f4490bf68adbb90cf8fbeab8654862a4c138e6e26a9473",
    "app/src/main/java/org/openbw/androidtest/MainActivity.java": "2d092a86365786a41f97a041de74661ecdd9bc449e913c77364bb7487b718122",
    "app/src/main/java/org/openbw/androidtest/ArchiveImports.java": "25612479c20fa9d752c01789f497eba604b5967126ad924e532d750d70a77632",
    "app/src/main/java/org/openbw/androidtest/RemasteredDocuments.java": "eb945406425e2f81dfa7b1e997f78711ccae1a4f5db57444ba60c7d633153a80",
    "app/src/main/java/org/openbw/androidtest/GameFolderDocuments199.java": "ba5082cac59dc3a9df7104e0dd3b345b6e1eff218416c3412c04095f0f009eae",
    "app/src/main/assets/native/ui-languages.tsv": "4bbc040348560be71909d53b89f2a8214f1459f1d5b95079b2af3e26b8751b04",
    "native/remastered/casc_import.cpp": "10e4324adf200b03957489a6da94953806f79a1c810544b1e17e52e74635f4ff"
}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def sha(path):
    return digest(Path(path).read_bytes())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    args = parser.parse_args()
    target = ROOT / 'validation/normal199-review.json'
    target.unlink(missing_ok=True)
    assert REVIEWED_CHANGED, 'Final production review is not complete'
    assert sha(args.baseline_source) == BASE_SHA, 'Wrong published 1.9.8 source archive'
    with zipfile.ZipFile(args.baseline_source) as archive:
        original = {name.removeprefix(PREFIX): digest(archive.read(name))
                    for name in archive.namelist() if not name.endswith('/')}
        manifest = json.loads(archive.read(PREFIX + 'NATIVE-BUILD.json'))
        assert (manifest['version'], manifest['versionCode']) == ('1.9.8', 189)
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
        expected_text = version_text[name].replace('versionCode 189', 'versionCode 190') \
            .replace("versionName '1.9.8'", "versionName '1.9.9'") \
            .replace('android:versionCode="189"', 'android:versionCode="190"') \
            .replace('android:versionName="1.9.8"', 'android:versionName="1.9.9"')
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
    baseline_probe = reports['casc-baseline199.json']
    assert baseline_probe['baselineSourceZipSha256'] == '54623d26f0bbada50eb4e02e6cf7ba0e7429da69c1fceec7bb20e6f9f0134586'
    assert baseline_probe['baselineImporterSha256'] == original['native/remastered/casc_import.cpp']
    assert baseline_probe['exitCode'] == 3 and 'callbacks=3 ordered=1 error=' in baseline_probe['output']
    native = reports['casc-import199.json']
    assert native['baselineSourceZipSha256'] in (BASE_SHA, baseline_probe['baselineSourceZipSha256'])
    assert native['baselineImporterSha256'] == original['native/remastered/casc_import.cpp']
    assert native['focusedResults']['scenarios'] == 55 and native['retainedResults']['scenarios'] == 21
    assert all(item['passed'] for item in native['checks'])
    folder = reports['folder-import199.json']
    assert folder['cases'] >= 31 and folder['checks'] >= 149 and folder['retainedSaf']['passed']
    retained = reports['retained-import199.json']
    assert (retained['version'], retained['build'], retained['requiredExtractionRevision']) == ('1.9.9', 190, 2)
    assert len(retained['results']) == 6 and retained['results'][0]['preservedInstalls'] == 15
    assert retained['results'][0]['cases'] == 22 and retained['results'][0]['passed']
    assert all(value.get('passed') for value in retained['results'])
    assert len(retained['importContractContinuity']) == 3
    assert all(sha(ROOT / name) == value for name, value in inputs.items()), 'Sources changed during review'
    report = dict(
        passed=True, version='1.9.9', build=190, baselineSourceSha256=BASE_SHA,
        sourceSha256=inputs, sourcesUnchangedDuringRun=True, receipts=receipts,
        changedProductionSourceFiles=sorted(changed), historicalReceiptsPreserved=len(history),
        preparedEngineSourceFilesVerified=len(generated),
        compatibility=dict(nativeProtocol=174, saveSchema=28, importRevision=2),
        observations=[
            'CASC validates only the final Classic precedence winner. Equal-rank content conflicts remain fatal; strictly higher-ranked content resets unused fallback conflicts.',
            'Content-key/encoding-key identity checks, graphics-path conflicts, size/path limits and strict CASC read validation are preserved.',
            'The folder picker now discovers a complete Data plus .build.info installation inside bounded wrapper directories, or stages Classic files through the existing atomic game-data transaction.',
            'One complete CASC root takes precedence over unrelated loose files. Multiple complete roots fail rather than mixing installations.',
            'Case collisions, duplicate output targets, traversal, cycles, cancellation, changed lengths and oversize streams do not commit partial game data.',
            'Existing 1.9 and later import receipts remain accepted without reimport or data rewriting; invalid/incomplete imports remain blocked.',
            'All prepared gameplay/renderer source, prior fixes, save/network contracts and historical validation remain identical to published 1.9.8.'
        ], physicalAndroidTested=False,
        limits=[
            'The reporters did not supply their installations. The recovered official installation already passes namespace selection with the unchanged 1.9.3/1.9.8 importer; 1.9.9 completes the full copy.',
            'Android document providers and worker lifecycle are exercised with host adapters, not a physical phone.',
            'The defensive Classic precedence regression uses synthetic API aliases that current CascLib normalizes/deduplicates. It does not prove the reported RAR failure is fixed.',
            'APK construction, signing and publication are separate release gates.'
        ])
    target.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({key: report[key] for key in ('passed', 'version', 'build', 'changedProductionSourceFiles', 'historicalReceiptsPreserved')}))


if __name__ == '__main__':
    main()
