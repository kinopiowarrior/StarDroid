#!/usr/bin/env python3
"""Bind independent margin-layout review to current controls and sealed180 source."""
from pathlib import Path
import argparse
import hashlib
import json
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '6a0f261378cd3579a7d52be9d2b38b0b0732a8ef4af07c0279624b9071ca0852'
JAVA_CHANGED = {
    'app/src/main/java/org/openbw/androidtest/NativeSurface.java',
    'app/src/main/java/org/openbw/androidtest/SideControls192.java',
}


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    parser.add_argument('--visual-review', type=Path, required=True)
    args = parser.parse_args()
    assert sha(args.baseline_source) == BASE_SHA
    with zipfile.ZipFile(args.baseline_source) as archive:
        original = {n.removeprefix('StarDroid-1.9.2/'): hashlib.sha256(archive.read(n)).hexdigest()
                    for n in archive.namelist() if not n.endswith('/')}
        # The prepared engine is reproduced by the shipped archives/patches,
        # rather than included as a duplicate tree in the source ZIP.
        native_baseline = json.loads(archive.read('StarDroid-1.9.2/validation/webfix180-android-build.json'))
        assert native_baseline['passed'] is True
        derived_engine = {n: h for n, h in native_baseline['sourceSha256'].items()
                          if n.startswith('native-engine/')}
        assert derived_engine
        original.update(derived_engine)
    inputs = {str(Path(__file__).relative_to(ROOT)): sha(__file__)}
    report_path = ROOT/'validation/margin181-controls.json'
    controls = json.loads(report_path.read_text())
    assert controls.get('passed') is True and controls.get('sourceSha256')
    assert controls.get('sourceUnchangedDuringRun') is True
    assert controls['results']['passed'] is True and controls['results']['layoutCases'] > 0
    negative = controls['baselineNegativeControl']
    assert negative['failedAsExpected'] is True and negative['exitCode'] != 0
    assert all(original[n] == h for n, h in negative['sourceSha256'].items()), 'Wrong negative baseline'
    for file, digest in controls['sourceSha256'].items():
        assert sha(ROOT/file) == digest, ('Stale controls gate', file)
        inputs[file] = digest

    # Every shipped native implementation/library, import, keyboard, networking,
    # save and unrelated Java behavior remains exactly the published180 bytes.
    protected = {}
    changed_java = set()
    for folder in ('native', 'native-engine', 'native-libs', 'patches',
                   'app/src/main/java', 'app/src/main/res'):
        expected = {n for n in original if n.startswith(folder+'/')}
        present = {str(p.relative_to(ROOT)) for p in (ROOT/folder).rglob('*') if p.is_file()}
        assert present == expected, ('Unexpected production inventory', folder,
                                      sorted(present-expected), sorted(expected-present))
    for file, digest in original.items():
        if file.startswith(('native/', 'native-engine/', 'native-libs/', 'patches/',
                            'app/src/main/java/', 'app/src/main/res/')) \
                or file == 'scripts/prepare_native.py':
            current = sha(ROOT/file)
            if file in JAVA_CHANGED:
                assert current != digest, ('Missing expected layout change', file)
                changed_java.add(file)
            else:
                assert current == digest, ('Unrelated production change', file)
                protected[file] = current
            inputs[file] = current
    assert changed_java == JAVA_CHANGED
    historical = {n: h for n, h in original.items() if n.startswith('validation/')}
    assert historical and all(sha(ROOT/n) == h for n, h in historical.items()), 'Modified historical receipt'

    visual = json.loads(args.visual_review.read_text())
    assert visual.get('passed') is True and visual.get('observations')
    assert visual.get('externalEvidenceSha256') and visual.get('sourceSha256')
    for file, digest in visual['externalEvidenceSha256'].items():
        assert sha(file) == digest, ('Changed viewed image', file)
    for file, digest in visual['sourceSha256'].items():
        assert sha(ROOT/file) == digest, ('Different source visually reviewed', file)
        inputs[file] = digest
    assert all(sha(ROOT/n) == h for n, h in inputs.items())
    result = {
        'passed': True, 'version': '1.9.2', 'build': 181,
        'baselineSourceSha256': BASE_SHA,
        'sourceSha256': inputs, 'sourcesUnchangedDuringRun': True,
        'receipts': {'validation/margin181-controls.json': sha(report_path)},
        'changedJavaFiles': sorted(changed_java),
        'unchangedProductionFiles': len(protected),
        'preparedEngineSourcesVerified': len(derived_engine),
        'protectedManifestSha256': hashlib.sha256(json.dumps(protected, sort_keys=True).encode()).hexdigest(),
        'historicalReceiptsPreserved': len(historical),
        'visualReviewSha256': sha(args.visual_review),
        'visualObservations': visual['observations'],
        'externalEvidenceSha256': visual['externalEvidenceSha256'],
        'scope': 'Selection and command touch controls preserve ordinary vertical bounds in side margins; '
                 'group packing, availability, hit geometry and hold behavior reviewed against executed host tests.',
        'physicalDeviceTested': False,
        'limits': ['Host Canvas captures show production layout geometry with adapted artwork, not a phone screenshot.',
                   'All native binaries and source remain byte-identical to published180; no native or effect retest is claimed.'],
    }
    (ROOT/'validation/margin181-review.json').write_text(json.dumps(result, indent=2)+'\n')
    print(json.dumps({'passed': True, 'build': 181, 'unchangedProductionFiles': len(protected),
                      'historicalReceiptsPreserved': len(historical)}))


if __name__ == '__main__':
    main()
