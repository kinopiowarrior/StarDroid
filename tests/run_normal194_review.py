#!/usr/bin/env python3
"""Bind independent 1.9.4 command review to published 1.9.3 and focused tests.

This gate checks source scope and reproducibility. The focused host fixtures
execute command logic; neither constitutes a physical phone or retail-MPQ run.
Android compilation, package payload and signature are separate release gates.
"""
from pathlib import Path
import argparse
import hashlib
import json
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '54623d26f0bbada50eb4e02e6cf7ba0e7429da69c1fceec7bb20e6f9f0134586'
PREFIX = 'StarDroid-1.9.3/'
GATES = ('normal194-larva.json', 'normal194-spore.json')
PATCHES = ('patches/native-larva183.patch', 'patches/native-spore183.patch')
VERSION_FILES = ('app/build.gradle', 'app/src/main/AndroidManifest.xml')
SOURCE_FOLDERS = ('app', 'native', 'patches', 'native-engine')
ALLOWED = set(PATCHES) | set(VERSION_FILES) | {
    'native-engine/web/sandbox.h', 'scripts/prepare_native.py'}


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    args = parser.parse_args()
    assert sha(args.baseline_source) == BASE_SHA, 'Wrong published source baseline'
    with zipfile.ZipFile(args.baseline_source) as archive:
        original = {n.removeprefix(PREFIX): digest(archive.read(n))
                    for n in archive.namelist() if not n.endswith('/')}
        baseline_metadata = {name: archive.read(PREFIX+name).decode()
                             for name in (*VERSION_FILES, 'scripts/prepare_native.py')}
        native_baseline = json.loads(archive.read(PREFIX+'validation/webfix180-android-build.json'))
        assert native_baseline['passed'] is True
        derived = {n: h for n, h in native_baseline['sourceSha256'].items()
                   if n.startswith('native-engine/') and not n.endswith(('.orig', '.rej'))}
        assert derived and 'native-engine/web/sandbox.h' in derived
        original.update(derived)

    inputs = {str(Path(__file__).relative_to(ROOT)): sha(__file__)}
    receipts, reports = {}, {}
    for name in GATES:
        path = ROOT/'validation'/name
        report = json.loads(path.read_text())
        assert report.get('passed') is True and report.get('sourceSha256'), name
        assert report.get('sourcesUnchangedDuringRun', report.get('sourceUnchangedDuringRun',
                         report.get('sourceStableDuringRun'))) is True, name
        if name == 'normal194-spore.json':
            assert report.get('baselineSourceSha256') == BASE_SHA, name
        else:
            assert report.get('baselineSandboxSha256') == derived['native-engine/web/sandbox.h'], name
        for file, value in report['sourceSha256'].items():
            assert sha(ROOT/file) == value, ('Stale focused receipt', name, file)
            assert file not in inputs or inputs[file] == value
            inputs[file] = value
        receipts['validation/'+name] = sha(path)
        reports[name] = report
    spore = reports['normal194-spore.json']
    assert spore['baselineRegression']['exitCode'] != 0
    assert "got 'Zerg Evolution Chamber, Zerg Creep Colony'" in spore['baselineRegression']['output']
    assert {r['variant'] for r in spore['results']} == {'baseline', 'candidate'}
    assert all(r['exitCode'] == 0 for r in spore['results'])
    larva = reports['normal194-larva.json']
    assert larva['baselineExpectedFailure'] is True
    assert larva['baselineFailure'] == 'Select Larva missing while parent researches/upgrades'
    assert larva['summary']['passed'] is True and larva['summary']['cases'] == 28
    assert larva['summary']['checks'] >= 799
    larva_steps = {step['name']: step for step in larva['steps']}
    assert set(larva_steps) == {'compile-candidate', 'run-candidate', 'compile-baseline', 'run-baseline'}
    assert all(larva_steps[name]['exitCode'] == 0 for name in ('compile-candidate', 'run-candidate', 'compile-baseline'))
    assert larva_steps['run-baseline']['exitCode'] == 1
    assert 'FAIL '+larva['baselineFailure'] in larva_steps['run-baseline']['output']

    # Inspect the complete source inventory, not just files named by each test.
    # GNU patch's historical backup files are not compiled source inputs.
    production = {}
    for folder in SOURCE_FOLDERS:
        for path in (ROOT/folder).rglob('*'):
            if path.is_file() and not path.name.endswith(('.orig', '.rej', '.pyc')):
                production[str(path.relative_to(ROOT))] = sha(path)
    production['scripts/prepare_native.py'] = sha(ROOT/'scripts/prepare_native.py')
    expected_names = {n for n in original if any(n.startswith(f+'/') for f in SOURCE_FOLDERS)}
    assert not expected_names-set(production), ('Removed production source', sorted(expected_names-set(production)))
    changed = {n for n, h in production.items() if original.get(n) != h}
    assert changed == ALLOWED, ('Unexpected production source scope', sorted(changed))
    protected = {n: h for n, h in production.items() if n not in changed}
    inputs.update(production)
    for name in VERSION_FILES:
        current = (ROOT/name).read_text()
        expected = baseline_metadata[name].replace('versionCode 182', 'versionCode 183') \
            .replace("versionName '1.9.3'", "versionName '1.9.4'") \
            .replace('android:versionCode="182"', 'android:versionCode="183"') \
            .replace('android:versionName="1.9.3"', 'android:versionName="1.9.4"')
        assert current == expected, ('Non-version change in metadata', name)
    old_recipe = baseline_metadata['scripts/prepare_native.py']
    anchor = "    apply_source_patch(fresh, 'native-webfix180.patch')"
    assert old_recipe.count(anchor) == 1
    expected_recipe = old_recipe.replace(anchor, anchor+''.join(
        "\n    apply_source_patch(fresh, '"+Path(name).name+"')" for name in PATCHES))
    assert (ROOT/'scripts/prepare_native.py').read_text() == expected_recipe, 'Preparation recipe changed beyond appended patches'

    # Reconstruct the exact published header by reversing just the new patches,
    # compare its sealed180 source hash, then reapply to prove the candidate.
    with tempfile.TemporaryDirectory(prefix='stardroid-review183-') as directory:
        stage = Path(directory)
        (stage/'web').mkdir()
        header = stage/'web/sandbox.h'
        header.write_bytes((ROOT/'native-engine/web/sandbox.h').read_bytes())
        for name in reversed(PATCHES):
            subprocess.run(['patch', '--batch', '--fuzz=0', '--no-backup-if-mismatch',
                            '-R', '-p1', '-i', str(ROOT/name)], cwd=stage,
                           check=True, capture_output=True)
        assert sha(header) == derived['native-engine/web/sandbox.h'], 'Patches do not restore the published header'
        baseline_header = header.read_text()
        for name in PATCHES:
            subprocess.run(['patch', '--batch', '--fuzz=0', '--no-backup-if-mismatch',
                            '-p1', '-i', str(ROOT/name)], cwd=stage,
                           check=True, capture_output=True)
        assert sha(header) == sha(ROOT/'native-engine/web/sandbox.h'), 'Candidate is not reproducible'

    # Independent review: the exact two deltas leave selection dispatch, costs,
    # prerequisite evaluation, actual morph commands and research state untouched.
    old_busy = '''        // Research and upgrades occupy the building's command card. Keep the
        // progress panel and its cancel chip, plus the normal Escape/Cancel slot.
        if (ut_building(u) && (unit_is_researching(u) || unit_is_upgrading(u))) {'''
    new_busy = '''        // Research and upgrades occupy the building's command card, but a
        // Hatchery-family building can still select its independent larvae.
        // Selection must not issue an order or cancel the research in progress.
        if (ut_building(u) && (unit_is_researching(u) || unit_is_upgrading(u))) {
            if (unit_is_hatchery(u) && u_completed(u) && u_grounded_building(u))
                card.push_back({pick_key("Select"), "Select Larva", C_SELECT, U::Zerg_Larva});'''
    old_comment = '    // producer is implicit; consumed morph units are explicit. Addon parents (e.g.'
    new_comment = '    // producer (including a building being morphed) is implicit; consumed mobile\n    // morph units are explicit. Addon parents (e.g.'
    old_condition = '        if(c.act==C_MORPH || c.act==C_MORPHBLDG) {'
    assert all(baseline_header.count(s) == 1 for s in (old_busy, old_comment, old_condition))
    expected_header = baseline_header.replace(old_busy, new_busy).replace(old_comment, new_comment) \
        .replace(old_condition, '        if(c.act==C_MORPH) {')
    assert (ROOT/'native-engine/web/sandbox.h').read_text() == expected_header, 'Unexpected header logic change'

    historical = {n: h for n, h in original.items() if n.startswith('validation/')}
    assert historical and all(sha(ROOT/n) == h for n, h in historical.items()), 'Modified historical receipt'
    assert 'static final int REQUIRED_REVISION = 2;' in (ROOT/'app/src/main/java/org/openbw/androidtest/ImportGeneration160.java').read_text()
    assert 'constexpr uint32_t ENGINE=174;' in (ROOT/'native/replay.h').read_text()
    assert 'uint64_t version=28;' in (ROOT/'native/save_state.h').read_text()
    assert 'BUILD = 174' in (ROOT/'app/src/main/java/org/openbw/androidtest/NearbyProtocol.java').read_text()
    assert 'BUILD = 174' in (ROOT/'app/src/main/java/org/openbw/androidtest/RoomProtocol.java').read_text()
    assert 'android:windowSoftInputMode="adjustNothing"' in (ROOT/'app/src/main/AndroidManifest.xml').read_text()
    assert all(sha(ROOT/n) == h for n, h in inputs.items()), 'Source changed during review'

    report = {
        'passed': True, 'version': '1.9.4', 'build': 183,
        'baselineSourceSha256': BASE_SHA, 'sourceSha256': inputs,
        'sourcesUnchangedDuringRun': True, 'receipts': receipts,
        'changedProductionSourceFiles': sorted(changed),
        'unchangedProductionSourceFiles': len(protected),
        'preparedEngineSourceFilesVerified': len(derived),
        'preparedEngineChangedFiles': ['native-engine/web/sandbox.h'],
        'patchesReproduceCandidateFromPublishedHeader': True,
        'historicalReceiptsPreserved': len(historical),
        'compatibility': {'nativeProtocol': 174, 'saveSchema': 28, 'importRevision': 2},
        'observations': [
            'The actual Hatchery-family predicate covers Hatchery, Lair and Hive; busy cards add the existing local Select Larva action only for completed grounded buildings.',
            'Research and upgrade Cancel actions remain available. Select Larva uses the unchanged selection dispatcher, not a simulation order or cancel packet.',
            'The ordinary command card still enforces owned selections and observer restrictions. Existing parent linkage, hidden/dead larva filtering and local/global selection preferences are retained.',
            'An empty larva result retains the existing helper behavior of clearing selection; no research state is touched.',
            'Building-morph requirement text omits its implicit producer. Spore still lists Evolution Chamber and Sunken still lists Spawning Pool; mobile morph source requirements remain explicit.',
            'Costs, production enablement, prerequisite evaluation and morph dispatch are byte-identical to the published header outside the two reviewed changes.',
            'Prior margin alignment, widescreen gating, keyboard overlay, import migration and render-effect production files are byte-identical to published1.9.3.'
        ],
        'scope': 'Independent review of two command UI fixes, source preservation, exact patch reproduction and source-bound focused host regressions.',
        'physicalAndroidTested': False, 'retailMpqGameplayTested': False,
        'limits': [
            'Focused host fixtures use controlled unit/data adapters; they do not establish physical-device or full retail-gameplay behavior.',
            'Native Android compilation, package payload and signing are checked by separate release gates; this receipt does not attest to a binary or publication.'
        ],
    }
    (ROOT/'validation/normal194-review.json').write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps({'passed': True, 'build': 183, 'focusedGates': len(receipts),
                      'changedProductionSourceFiles': sorted(changed),
                      'historicalReceiptsPreserved': len(historical)}))


if __name__ == '__main__':
    main()
