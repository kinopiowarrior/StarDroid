#!/usr/bin/env python3
"""Independent source and evidence review for StarDroid 1.9.5.

Focused owners execute renderer, statistics and retail-mission tests. This gate
binds those results to the reviewed source, checks the complete production delta,
and preserves compatibility/history. APK construction/signing are separate gates.
"""
from pathlib import Path
import argparse
import hashlib
import json
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '89ae6812c635a7485254ef88f6d4410ca3768b27a8adbf371c4e8939adce5535'
PREFIX = 'StarDroid-1.9.4/'
GATES = ('normal195-fog.json', 'normal195-stats.json', 'normal195-mission.json', 'normal195-effects.json')
PRODUCTION_DIRS = ('app', 'native', 'patches', 'native-engine', 'vendor', 'third_party')
VERSION_FILES = ('app/build.gradle', 'app/src/main/AndroidManifest.xml')
PATCH = 'patches/native-fog-shadow184.patch'
# Exact implementation inspected independently; later edits require fresh review.
REVIEWED_CHANGED = {
    'app/build.gradle': 'a29a5b57de2137d995ec13ab988dd3efc7ce70de41c38d20a3c23050a8044d2e',
    'app/src/main/AndroidManifest.xml': '129c1b85c3bae920379e02ca6511e502bb8a8029bcf6ab0d9dbbfb58bb35c888',
    'app/src/main/assets/native/ui-languages.tsv': 'a2b8d57a4a355f7de4519afeb484e7bf0eab1e20bf3bc5b2365f8c8b91210fc0',
    'app/src/main/java/org/openbw/androidtest/CampaignProgress.java': '097a507dd109d6ae3845743129cf12e387675902ed3cb078b47bff681a54658c',
    'app/src/main/java/org/openbw/androidtest/MainActivity.java': '674424f66bd0a519f792e6fb15dda753f58d9f99182428c239a9a8acb5744363',
    'app/src/main/java/org/openbw/androidtest/NativeSurface.java': '7d0acb441ad173235b4a7ce1696e7bfb86eeaeb6bf1f606dfc5300d35cf8bcaa',
    'app/src/main/java/org/openbw/androidtest/PlayerStatistics195.java': 'e2a3ff49affed95e9bc68d92e85d3a186f2d52d1d54ee893ea4a4f009e4a7f8c',
    'app/src/main/java/org/openbw/androidtest/PlayerStatisticsText195.java': '11187e641b243ae16e0962ebbc23d30f0ebfd72cf66a18363e0980571d5423d4',
    'app/src/main/java/org/openbw/androidtest/ProfileBackup151.java': '97f0c6c66e75611103d45f0f0f707fdde88edf916098cda87b892dcf93fb592c',
    'native/classic_shadow184.h': '1b8764b247dfcf301602a658a0dae26792f879b6a7b6d2fda6111cdfb64f1cb7',
    'native/classic_ui169.h': '99a5e326676cc99c07390d9498ccc58e5d587540cc3aace87ebf7a9eb272aebe',
    'native/gpu_renderer.cpp': 'e098df37c08de35ffe5f7d621793f524642bb1bf6bc22a53ab8fb5568ac0ca1f',
    'native/remastered/gpu_scene.h': 'dddbe6aed594ce17ab147376aa4c79c47ffd0aeb73a07518d8518ff5ac454bf8',
    'native-engine/ui/ui.h': 'a643b439b05c87ebfc5e24cb77431b11c0a46f09e157196b331e2caa8f574798',
    'patches/native-fog-shadow184.patch': '480ebd74e3398422c18a7a3eb0ee66fcf946f3fb0de123c23bc9f04d5cdecb0e',
    'scripts/prepare_native.py': '0b63d2a203c2c1c1741462f53df657069c896fa76cec32db9679dd31772527d7',
}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def sha(path):
    return digest(Path(path).read_bytes())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    args = parser.parse_args()
    target = ROOT / 'validation/normal195-review.json'
    target.unlink(missing_ok=True)
    assert REVIEWED_CHANGED, 'Final production review is not complete'
    assert sha(args.baseline_source) == BASE_SHA, 'Wrong published source archive'
    with zipfile.ZipFile(args.baseline_source) as archive:
        original = {n.removeprefix(PREFIX): digest(archive.read(n))
                    for n in archive.namelist() if not n.endswith('/')}
        manifest = json.loads(archive.read(PREFIX + 'NATIVE-BUILD.json'))
        assert (manifest['version'], manifest['versionCode']) == ('1.9.4', 183)
        generated = {'native-engine/' + n: h for n, h in manifest['preparedEngineSources'].items()
                     if not n.endswith(('.orig', '.rej'))}
        original.update(generated)
        baseline_text = {n: archive.read(PREFIX + n).decode() for n in (*VERSION_FILES, 'scripts/prepare_native.py')}

    inputs = {str(Path(__file__).relative_to(ROOT)): sha(__file__)}
    reports, receipts = {}, {}
    for name in GATES:
        path = ROOT / 'validation' / name
        report = json.loads(path.read_text())
        assert report.get('passed') is True and report.get('sourceSha256'), name
        for flag in ('sourceUnchanged', 'sourceUnchangedDuringRun', 'sourceStableDuringRun',
                     'sourcesUnchangedDuringRun', 'inputsStableDuringRun'):
            if flag in report:
                assert report[flag] is True, ('Unstable focused evidence', name)
        for rel, value in report['sourceSha256'].items():
            assert not Path(rel).is_absolute() and '..' not in Path(rel).parts
            assert sha(ROOT / rel) == value, ('Stale focused evidence', name, rel)
            assert rel not in inputs or inputs[rel] == value, ('Conflicting input', rel)
            inputs[rel] = value
        reports[name] = report
        receipts['validation/' + name] = sha(path)

    production = {str(p.relative_to(ROOT)): sha(p) for folder in PRODUCTION_DIRS
                  for p in (ROOT / folder).rglob('*')
                  if p.is_file() and not p.name.endswith(('.orig', '.rej', '.pyc'))}
    production['scripts/prepare_native.py'] = sha(ROOT / 'scripts/prepare_native.py')
    prefixes = tuple(folder + '/' for folder in PRODUCTION_DIRS)
    expected = {n for n in original if n.startswith(prefixes)}
    assert not expected - set(production), ('Removed production source', sorted(expected - set(production)))
    changed = {n for n, h in production.items() if original.get(n) != h}
    assert changed == set(REVIEWED_CHANGED), ('Unexpected production delta', sorted(changed))
    assert all(production[n] == h for n,h in REVIEWED_CHANGED.items()), 'Reviewed implementation changed'
    assert changed - set(VERSION_FILES) <= set(inputs), ('Change lacks focused evidence', sorted(changed - set(inputs)))
    inputs.update(production)

    for name in VERSION_FILES:
        expected = baseline_text[name].replace('versionCode 183', 'versionCode 184') \
            .replace("versionName '1.9.4'", "versionName '1.9.5'") \
            .replace('android:versionCode="183"', 'android:versionCode="184"') \
            .replace('android:versionName="1.9.4"', 'android:versionName="1.9.5"')
        assert (ROOT / name).read_text() == expected, ('Non-version metadata edit', name)
    anchor = "    apply_source_patch(fresh, 'native-spore183.patch')"
    expected_recipe = baseline_text['scripts/prepare_native.py'].replace(
        anchor, anchor + "\n    apply_source_patch(fresh, 'native-fog-shadow184.patch')")
    assert baseline_text['scripts/prepare_native.py'].count(anchor) == 1
    assert (ROOT / 'scripts/prepare_native.py').read_text() == expected_recipe

    # Reverse only the appended patch and compare every canonical generated
    # source with the sealed release. This keeps all simulation/visibility code.
    with tempfile.TemporaryDirectory(prefix='normal195-review-') as directory:
        stage = Path(directory)
        for rel in generated:
            path = stage / rel.removeprefix('native-engine/')
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes((ROOT / rel).read_bytes())
        subprocess.run(['patch', '--batch', '--fuzz=0', '--no-backup-if-mismatch',
                        '-R', '-p1', '-i', str(ROOT / PATCH)], cwd=stage,
                       check=True, capture_output=True)
        assert all(sha(stage / n.removeprefix('native-engine/')) == h for n, h in generated.items())
        subprocess.run(['patch', '--batch', '--fuzz=0', '--no-backup-if-mismatch',
                        '-p1', '-i', str(ROOT / PATCH)], cwd=stage,
                       check=True, capture_output=True)
        assert all(sha(stage / n.removeprefix('native-engine/')) == sha(ROOT / n) for n in generated)

    history = {n: h for n, h in original.items() if n.startswith('validation/')}
    assert history and all(sha(ROOT / n) == h for n, h in history.items()), 'Historical evidence changed'
    assert 'static final int REQUIRED_REVISION = 2;' in (ROOT / 'app/src/main/java/org/openbw/androidtest/ImportGeneration160.java').read_text()
    assert 'constexpr uint32_t ENGINE=174;' in (ROOT / 'native/replay.h').read_text()
    assert 'uint64_t version=28;' in (ROOT / 'native/save_state.h').read_text()
    for name in ('NearbyProtocol', 'RoomProtocol'):
        assert 'BUILD = 174' in (ROOT / ('app/src/main/java/org/openbw/androidtest/' + name + '.java')).read_text()
    assert 'android:windowSoftInputMode="adjustNothing"' in (ROOT / 'app/src/main/AndroidManifest.xml').read_text()
    fog, stats, mission, effects = (reports[name] for name in GATES)
    assert fog['publishedSourceZipSha256'] == mission['baselineSourceSha256'] == effects['baselineSourceSha256'] == BASE_SHA
    assert fog['summary']['realGLES'] and fog['summary']['cases'] == 54
    assert len(fog['pixelComparisons']) == 54 and all(v['changedChannels'] == 0 for v in fog['pixelComparisons'])
    assert all(v['candidateReadbacks'] == 0 and v['baselineReadbacks'] == v['shadows'] * 2
               for v in fog['builds']['candidate195']['results'])
    assert mission['missionStateAndFogSnapshotsPreserved'] and mission['nonuniformDarknessPreservesOriginalFallback']
    assert (mission['baselineSyncRequestsPerFrame'],mission['candidateSyncRequestsPerFrame'],mission['candidateGpuShadowDrawsPerFrame']) == (12,0,12)
    assert mission['runs']['baseline']['serializedMissionSha256'] == mission['runs']['candidate']['serializedMissionSha256']
    assert (stats['testedBuild'],stats['versionName']) == (184,'1.9.5')
    assert stats['results']['PlayerStatistics195Test']['checks'] >= 78
    assert stats['results']['PlayerStatisticsLifecycle195Test']['checks'] >= 20
    assert stats['results']['ProfileBackup156Test']['malformedArchives'] == 35
    assert effects['realGLES'] and effects['fullClassicEngine'] and not effects['fullOwnedHdCapture']
    assert effects['unchanged194Captures'] >= 50
    assert all(sha(ROOT / n) == h for n, h in inputs.items()), 'Sources changed during review'
    report = dict(passed=True, version='1.9.5', build=184, baselineSourceSha256=BASE_SHA,
                  sourceSha256=inputs, sourcesUnchangedDuringRun=True, receipts=receipts,
                  changedProductionSourceFiles=sorted(changed),
                  historicalReceiptsPreserved=len(history),
                  preparedEngineSourceFilesVerified=len(generated),
                  appendedPatchReproducesCandidate=True,
                  compatibility=dict(nativeProtocol=174, saveSchema=28, importRevision=2),
                  observations=[
                      'Only shadow rasterization is accelerated; observation trust, visibility, fog snapshot serialization and simulation remain unchanged.',
                      'Exact Classic indices survive GPU shadows, aliases, mixed ownership and later reads; unsupported custom darkness tables retain CPU fallback.',
                      'GPU shadows use bounded immutable masks with epoch/trim/context lifecycle handling and no framebuffer readback.',
                      'Original Agent of the Swarm produces 12 accelerated shadow draws instead of 12 synchronous resolves per tested restored-view frame; saved state is identical to published 1.9.4.',
                      'Statistics use native combat fields 8 through 11 and gathered resources, never inferred production or resource-spending totals.',
                      'Completed games, results, modes, races and game time are tied to immutable profile owners and durable per-profile session identities.',
                      'Repeat results and saved checkpoints cannot count twice; replay/observer/identity-less legacy saves and resumed multiplayer are excluded.',
                      'A defeated multiplayer player is credited before the observer transition; later observer results cannot count again.',
                      'Actual completed campaign stages include existing progress, collapse alternate variants and do not count unlock overrides as victories.',
                      'Optional statistics backup data is validated, journaled with saves and bounded below the metadata limit; legacy imports preserve only matching immutable owners.',
                      'The only new statistics entry point is App Options, using a selectable normal Android text dialog with per-player choice.',
                      'Published source, earlier fixes, historical validation, import revision, protocol and save format are preserved.',
                      'Current synthetic shared-effect and compact-fog captures exactly match published 1.9.4; original-asset Classic engine pixels also pass.'
                  ], physicalAndroidTested=False,
                  limits=['Focused host/retail-data checks do not establish phone FPS or physical Android behavior.',
                          'Owned HD/Carbot packs were unavailable; no fresh full authored HD animation capture is claimed.',
                          'Native compilation, APK payload, signing and publication are separate gates.'])
    target.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({k: report[k] for k in ('passed', 'build', 'changedProductionSourceFiles',
                                           'historicalReceiptsPreserved')}))


if __name__ == '__main__':
    main()
