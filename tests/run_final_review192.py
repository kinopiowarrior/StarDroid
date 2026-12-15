#!/usr/bin/env python3
"""Independent source-bound review gate for normal1.9.2 build179.

Owned installation captures and recovered reference shaders remain external.
This gate checks their hashes and binds the separate recorded visual review;
it does not pretend that source assertions perform a visual inspection.
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
GATES = ('final-app192.json', 'final-import192.json', 'final-retained192.json',
         'final-effects192.json', 'final-effect-math192.json')
CHANGED = {
    'native': {'native/gpu_renderer.cpp', 'native/remastered/gpu_scene.h',
               'native/remastered/compositor.h'},
    'native-engine': {'native-engine/ui/ui.h'},
    'app/src/main/java': {'app/src/main/java/org/openbw/androidtest/NativeSurface.java'},
}


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def tree(folder):
    return {str(p.relative_to(folder)): sha(p) for p in folder.rglob('*')
            if p.is_file() and not p.name.endswith(('.orig', '.rej'))}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-root', type=Path, required=True)
    parser.add_argument('--visual-review', type=Path, required=True)
    args = parser.parse_args()
    inputs = {str(Path(__file__).relative_to(ROOT)): sha(__file__)}
    reports, receipts = {}, {}
    for name in GATES:
        path = ROOT/'validation'/name
        report = json.loads(path.read_text())
        assert report.get('passed') is True, name
        assert report.get('sourceSha256'), ('Unbound gate', name)
        for file, digest in report['sourceSha256'].items():
            assert sha(ROOT/file) == digest, ('Stale gate', name, file)
            assert file not in inputs or inputs[file] == digest
            inputs[file] = digest
        reports[name] = report
        receipts['validation/'+name] = sha(path)

    effects = reports['final-effects192.json']
    for key in ('candidateProcess', 'enhancedLightingProcess'):
        assert effects[key]['completed'] is True and effects[key]['exitCode'] == 0, key
    assert effects['candidate']['result']['passed'] is True
    assert effects['changedPixelsRestrictedToEffectBounds'] is True
    assert effects['completedWarpOverlaysAbsent'] is True
    assert effects['classicCapturesExactlyUnchanged'] > 0
    assert reports['final-effect-math192.json']['baselineNegativeControl']['failedAsExpected'] is True

    protected = {}
    for folder, expected in CHANGED.items():
        old, current = tree(args.baseline_root/folder), tree(ROOT/folder)
        assert old.keys() == current.keys(), ('Unexpected source additions/removals', folder)
        changed = {folder+'/'+name for name in current if current[name] != old[name]}
        assert changed == expected, ('Unexpected production scope', folder, sorted(changed))
        unchanged = {folder+'/'+name: digest for name, digest in current.items()
                     if folder+'/'+name not in changed}
        protected[folder] = {'files': len(unchanged), 'manifestSha256': hashlib.sha256(
            json.dumps(unchanged, sort_keys=True).encode()).hexdigest(),
            'changed': sorted(changed)}
        inputs.update({folder+'/'+name: digest for name, digest in current.items()})

    historical = tree(args.baseline_root/'validation')
    assert historical
    assert all(sha(ROOT/'validation'/name) == digest for name, digest in historical.items()), \
        'A historical validation receipt was modified'

    # Reapply only the final bridge patch to the exact delivered engine. This
    # proves the reviewed generated header is reproducible without mutating it.
    with tempfile.TemporaryDirectory(prefix='stardroid-review179-') as directory:
        stage = Path(directory)
        (stage/'ui').mkdir()
        shutil.copyfile(args.baseline_root/'native-engine/ui/ui.h', stage/'ui/ui.h')
        subprocess.run(['patch', '--batch', '--fuzz=0', '-p1', '-i',
                        str(ROOT/'patches/native-hd-effects179.patch')],
                       cwd=stage, check=True, capture_output=True)
        assert sha(stage/'ui/ui.h') == sha(ROOT/'native-engine/ui/ui.h')
    for name in ('patches/native-hd-effects179.patch', 'scripts/prepare_native.py',
                 'README.md', 'VALIDATION.md', 'docs/CHANGES-1.9.2.md'):
        inputs[name] = sha(ROOT/name)
    assert "apply_source_patch(fresh, 'native-hd-effects179.patch')" in \
        (ROOT/'scripts/prepare_native.py').read_text()

    surface = (ROOT/'app/src/main/java/org/openbw/androidtest/NativeSurface.java').read_text()
    assert all(token not in surface for token in
               ('openCampaignAccess192', 'confirmCampaignAccess192',
                'drawCampaignAccess192', 'profile-campaign'))
    assert 'setCampaignUnlockAll152' in surface
    assert reports['final-import192.json']['requiredExtractionRevision'] == 2

    visual = json.loads(args.visual_review.read_text())
    assert visual.get('passed') is True and visual.get('observations')
    assert visual.get('externalEvidenceSha256') and visual.get('sourceSha256')
    for path, digest in visual['externalEvidenceSha256'].items():
        assert sha(path) == digest, ('Changed visual evidence', path)
    for path, digest in visual['sourceSha256'].items():
        assert sha(ROOT/path) == digest, ('Visual review used different sources', path)
        inputs[path] = digest
    assert all(sha(ROOT/path) == digest for path, digest in inputs.items())

    report = {
        'passed': True, 'version': '1.9.2', 'build': 179,
        'sourceSha256': inputs, 'sourcesUnchangedDuringRun': True,
        'receipts': receipts, 'scopeAudit': protected,
        'historicalReceiptsPreserved': len(historical),
        'historicalReceiptManifestSha256': hashlib.sha256(
            json.dumps(historical, sort_keys=True).encode()).hexdigest(),
        'bridgePatchReproducesReviewedHeader': True,
        'visualReviewSha256': sha(args.visual_review), 'visualReview': visual,
        'reviewedProperties': [
            'Warp RGB comes from the existing imported animation; alpha remains the building silhouette.',
            'Body and warp-map crops share the authored image anchor, preserving portal center and scale on small buildings.',
            'Warp frame follows native modifier data; camera motion does not animate the material.',
            'White completion overlay fades over the ordinary body using the existing Classic light-table envelope.',
            'Only Dark Swarm337 and Disruption Web951 change from additive to alpha compositing.',
            'Both immutable pose owners survive the immediate draw; GPU pair budget and MRU order prevent eviction of the mask during map upload.',
            'GPU unit13 fits the GLES3 minimum texture-unit count; effect uniforms are reset on every ordinary or effect draw.',
            'Existing invalid-import checks remain active; valid1.9 receipts do not depend on the application version.',
            'App Options mutation and worker retained; both Player ID draw paths and their extra modal removed.',
            'Gameplay, save, local transport and extraction source contracts remain byte-identical to delivered build178.',
        ],
        'physicalAndroidTested': False,
        'limits': [
            'Desktop EGL/Mesa and host Android adapters do not prove phone GPU drivers, physical keyboards, or a specific IME.',
            'Live native CPU/GLES parity is exercised at2x for Remastered/Carbot and1x for Classic; no runtime density1/4 claim for the HD paths.',
            'Owned retail shaders support mapped/brighten semantics, but no retail-engine reference capture or host spell blend-state trace was available.',
            'The completion fade intensity is derived from the unchanged Classic light table; this is not a claim of pixel-identical retail Remastered output.',
            'Publishing, APK packaging and signing are separate subsequent gates.',
        ],
    }
    (ROOT/'validation/final-review192.json').write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps({'passed': True, 'gates': len(receipts),
                      'protectedSourceFiles': sum(v['files'] for v in protected.values()),
                      'historicalReceiptsPreserved': len(historical)}))


if __name__ == '__main__':
    main()
