#!/usr/bin/env python3
"""Bind the reviewed fog fix and player statistics to the signed 1.9.5 APK."""
from pathlib import Path, PurePosixPath
import argparse
import hashlib
import json
import shutil
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
PREFIX = 'StarDroid-1.9.4/'
BASE_SHA = '89ae6812c635a7485254ef88f6d4410ca3768b27a8adbf371c4e8939adce5535'
CERT = '40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e'
GATES = ('normal195-fog.json', 'normal195-stats.json', 'normal195-mission.json', 'normal195-effects.json',
         'normal195-review.json', 'normal195-android-build.json', 'normal195-native.json',
         'normal195-android-package.json', 'normal195-signed-package.json')
PATCH = 'native-fog-shadow184.patch'
JAVA = 'app/src/main/java/org/openbw/androidtest/'
METADATA = ('app/build.gradle', 'app/src/main/AndroidManifest.xml')
REQUIRED_SOURCE_CHANGES = set(METADATA) | {
    'app/src/main/assets/native/ui-languages.tsv',
    'native/classic_shadow184.h', 'native/classic_ui169.h',
    'native/gpu_renderer.cpp', 'native/remastered/gpu_scene.h',
    'scripts/prepare_native.py', 'patches/' + PATCH,
} | {JAVA + name + '.java' for name in (
    'CampaignProgress', 'MainActivity', 'NativeSurface', 'ProfileBackup151',
    'PlayerStatistics195', 'PlayerStatisticsText195')}
PRODUCTION_DIRS = ('app', 'native', 'native-libs', 'patches', 'vendor', 'third_party')
TRANSLATIONS = {
    'Player statistics', 'Completed games', 'Wins', 'Losses', 'Draws', 'Win rate',
    'Campaign games', 'Custom games', 'Local multiplayer games', 'By race',
    'Game time', 'Completed-game time', 'Average game length', 'Longest game',
    'Combat', 'Units killed', 'Units lost', 'Buildings destroyed', 'Buildings lost',
    'Resources gathered', 'Minerals gathered', 'Gas gathered', 'Campaign stages completed',
    'No completed games recorded yet.',
    'Match statistics are recorded for games started in 1.9.5 or later.',
    'Replays, observers, old saved games and resumed multiplayer games are not counted.',
    'Existing campaign progress is included.', 'Choose player',
    'Player IDs, statistics, campaign progress and all saved games. Keep the exported ZIP outside the app to restore it after reinstalling.',
    'Player IDs, statistics, campaign progress and saved games imported.',
    'This replaces all current Player IDs, statistics, campaign progress and saved games. Export them first if you want to keep them.'}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def sha(path):
    return digest(Path(path).read_bytes())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    parser.add_argument('--apk', type=Path, required=True)
    args = parser.parse_args()
    target = ROOT / 'validation/normal195-integration.json'
    target.unlink(missing_ok=True)
    assert sha(args.baseline_source) == BASE_SHA, 'Wrong published source baseline'
    with zipfile.ZipFile(args.baseline_source) as archive:
        assert archive.testzip() is None
        original = {n.removeprefix(PREFIX): digest(archive.read(n))
                    for n in archive.namelist() if not n.endswith('/')}
        old_native = json.loads(archive.read(PREFIX + 'NATIVE-BUILD.json'))
        for rel in METADATA:
            expected = archive.read(PREFIX + rel).decode().replace('1.9.4', '1.9.5')
            expected = expected.replace('versionCode 183', 'versionCode 184')
            expected = expected.replace('versionCode="183"', 'versionCode="184"')
            assert (ROOT / rel).read_text() == expected, ('Unexpected metadata edit', rel)
        recipe = archive.read(PREFIX + 'scripts/prepare_native.py').decode()
        anchor = "    apply_source_patch(fresh, 'native-spore183.patch')"
        assert recipe.count(anchor) == 1
        expected_recipe = recipe.replace(anchor, anchor + "\n    apply_source_patch(fresh, '" + PATCH + "')")
        assert (ROOT / 'scripts/prepare_native.py').read_text() == expected_recipe
        rel = 'app/src/main/assets/native/ui-languages.tsv'
        prior = archive.read(PREFIX + rel)
        current = (ROOT / rel).read_bytes()
        assert current.startswith(prior), 'Existing translations changed'
        rows = [line.split('\t') for line in current[len(prior):].decode().splitlines() if line.strip()]
        assert len(rows) == len(TRANSLATIONS) and all(len(row) == 9 and all(row) for row in rows)
        assert {row[0] for row in rows} == TRANSLATIONS, 'Unexpected statistics translations'
        old_keys = {line.split('\t')[0] for line in prior.decode().splitlines() if line.strip()}
        assert not old_keys & TRANSLATIONS, 'Duplicate translation key'

    inputs = {str(Path(__file__).relative_to(ROOT)): sha(__file__)}
    reports, receipts = {}, {}
    for name in GATES:
        path = ROOT / 'validation' / name
        report = json.loads(path.read_text())
        assert report.get('passed') is True and report.get('sourceSha256'), name
        for flag in ('sourceUnchanged', 'sourceUnchangedDuringRun', 'sourceStableDuringRun',
                     'sourcesUnchangedDuringRun', 'inputsStableDuringRun',
                     'inputsStableDuringPackaging', 'sourceStableDuringBuild'):
            if flag in report:
                assert report[flag] is True, ('Unstable gate', name, flag)
        for rel, value in report['sourceSha256'].items():
            part = PurePosixPath(rel)
            assert not part.is_absolute() and '..' not in part.parts
            assert sha(ROOT / rel) == value, ('Stale evidence', name, rel)
            assert rel not in inputs or inputs[rel] == value, ('Conflicting source', rel)
            inputs[rel] = value
        reports[name] = report
        receipts['validation/' + name] = sha(path)
    signed = reports['normal195-signed-package.json']
    assert (signed['version'], signed['versionCode'], signed['applicationId']) == ('1.9.5', 184, 'org.openbw.androidtest')
    assert signed['certificateSha256'] == CERT and sha(args.apk) == signed['apkSha256']
    assert signed['payloadUnchanged'] and signed['alignment16KiB'] and signed['elfLoadSegmentAlignment16KiB']
    assert signed['v2'] and signed['v3'] and args.apk.stat().st_size == signed['apkBytes']
    build, native = reports['normal195-android-build.json'], reports['normal195-native.json']
    package, review = reports['normal195-android-package.json'], reports['normal195-review.json']
    assert build['build'] == 184 and build['sourceStableDuringBuild']
    assert {row['abi'] for row in build['abis']} == {'arm64-v8a', 'x86_64'}
    assert native['rebuiltNative'] is True and native['reusedNative'] is False
    assert native['nativeLibraries'] == build['libraries'] == package['nativeLibraries']
    assert native['nativeBuildReceiptSha256'] == receipts['validation/normal195-android-build.json']
    assert package['nativeReceiptSha256'] == receipts['validation/normal195-native.json']
    assert signed['packageReceiptSha256'] == receipts['validation/normal195-android-package.json']
    assert review['compatibility'] == dict(nativeProtocol=174, saveSchema=28, importRevision=2)
    for name in ('normal195-fog.json', 'normal195-stats.json', 'normal195-mission.json', 'normal195-effects.json'):
        assert review['receipts']['validation/' + name] == receipts['validation/' + name]

    production = {str(p.relative_to(ROOT)): sha(p) for folder in PRODUCTION_DIRS
                  for p in (ROOT / folder).rglob('*') if p.is_file()}
    production['scripts/prepare_native.py'] = sha(ROOT / 'scripts/prepare_native.py')
    changed = {n for n, value in production.items() if original.get(n) != value}
    source_delta = {n for n in changed if not n.startswith('native-libs/')}
    assert source_delta == REQUIRED_SOURCE_CHANGES, ('Unexpected production source delta', sorted(source_delta))
    assert changed <= REQUIRED_SOURCE_CHANGES | set(build['libraries'])
    required_libs = {'native-libs/' + abi + '/libopenbw.so' for abi in ('arm64-v8a', 'x86_64')}
    assert required_libs <= changed, 'Native renderer was not rebuilt'
    assert all(n in inputs for n in changed), ('Unverified change', sorted(changed - set(inputs)))
    assert set(review['changedProductionSourceFiles']) == REQUIRED_SOURCE_CHANGES | {'native-engine/ui/ui.h'}
    prefixes = tuple(folder + '/' for folder in PRODUCTION_DIRS)
    assert not {n for n in original if n.startswith(prefixes)} - set(production), 'Removed production file'
    inputs.update(production)
    protected = ['native/replay.h', 'native/save_state.h', 'native/generated/wasm_main.cpp']
    protected += [JAVA + n + '.java' for n in ('NativeBridge', 'ImportGeneration160', 'NearbyProtocol',
                   'RoomProtocol', 'RoomMatch', 'RoomSnapshot', 'NativeNearby', 'LocalTransport')]
    for rel in protected:
        assert sha(ROOT / rel) == original[rel], ('Compatibility source changed', rel)

    old_engine = {n: h for n, h in old_native['preparedEngineSources'].items()
                  if not n.endswith(('.orig', '.rej'))}
    current_engine = {str(p.relative_to(ROOT / 'native-engine')): sha(p)
                      for p in (ROOT / 'native-engine').rglob('*')
                      if p.is_file() and not p.name.endswith(('.orig', '.rej'))}
    assert set(current_engine) == set(old_engine), 'Generated engine inventory changed'
    engine_delta = {n for n, h in current_engine.items() if old_engine[n] != h}
    assert engine_delta == {'ui/ui.h'}, ('Unexpected generated engine edit', sorted(engine_delta))
    with tempfile.TemporaryDirectory(prefix='normal195-integrate-') as directory:
        stage = Path(directory)
        (stage / 'ui').mkdir()
        shutil.copy2(ROOT / 'native-engine/ui/ui.h', stage / 'ui/ui.h')
        command = ['patch', '--batch', '--fuzz=0', '--no-backup-if-mismatch', '-p1', '-i', str(ROOT / 'patches' / PATCH)]
        subprocess.run(command + ['-R'], cwd=stage, check=True, capture_output=True)
        assert sha(stage / 'ui/ui.h') == old_engine['ui/ui.h']
        subprocess.run(command, cwd=stage, check=True, capture_output=True)
        assert sha(stage / 'ui/ui.h') == current_engine['ui/ui.h']
    inputs.update({'native-engine/' + n: h for n, h in current_engine.items()})

    historical = {n: h for n, h in original.items() if n.startswith('validation/')}
    assert historical and all(sha(ROOT / n) == h for n, h in historical.items()), 'Historical evidence changed'
    with zipfile.ZipFile(args.apk) as archive:
        assert archive.testzip() is None and len(archive.namelist()) == len(set(archive.namelist()))
        libraries = {n: digest(archive.read(n)) for n in archive.namelist() if n.startswith('lib/') and n.endswith('.so')}
        assert len(libraries) == 6
        assert libraries == {'lib/' + n.removeprefix('native-libs/'): h for n, h in build['libraries'].items()}
        assert archive.read('assets/native/ui-languages.tsv') == (ROOT / 'app/src/main/assets/native/ui-languages.tsv').read_bytes()
    assert 'android:windowSoftInputMode="adjustNothing"' in (ROOT / 'app/src/main/AndroidManifest.xml').read_text()
    assert all(sha(ROOT / n) == h for n, h in inputs.items()), 'Inputs changed during integration'
    report = dict(passed=True, version='1.9.5', build=184, baselineSourceSha256=BASE_SHA,
                  sourceSha256=inputs, sourcesUnchangedDuringRun=True, receipts=receipts,
                  changedProductionFiles=sorted(changed), generatedEngineChanges=sorted(engine_delta),
                  generatedEngineFilesCompared=len(current_engine), patchesReverseToPublishedBaseline=True,
                  historicalReceiptsPreserved=len(historical), nativeLibrariesVerified=len(libraries),
                  translationKeysAdded=len(rows), rebuiltNative=True, apkSha256=sha(args.apk),
                  physicalAndroidTested=False,
                  scope='Exact production review, real GLES pixels/readbacks, original mission/save fixture, '
                        'statistics and backup regressions, fresh Android ABI builds, Java/resources/DEX packaging and original-certificate signing.',
                  limits=['No physical phone FPS, hardware GPU or Android dialog interaction is claimed.'])
    target.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({k: report[k] for k in ('passed', 'version', 'build', 'changedProductionFiles',
                                           'generatedEngineChanges', 'nativeLibrariesVerified')}))


if __name__ == '__main__':
    main()
