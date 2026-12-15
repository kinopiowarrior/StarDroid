#!/usr/bin/env python3
"""Bind the focused build180 review to the published179 source and live captures."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '7791e360a29c18e412daef21a07d2256065c252b7bcb957ac1a74fc5a27c8f5f'
EDITED_NATIVE = {'native/gpu_renderer.cpp', 'native/remastered/compositor.h',
                 'native/remastered/gpu_scene.h'}


def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--baseline-source', type=Path, required=True)
    p.add_argument('--prior-tree', type=Path, required=True)
    p.add_argument('--visual-review', type=Path, required=True)
    p.add_argument('--hd-web', type=Path, required=True)
    p.add_argument('--carbot-web', type=Path, required=True)
    a = p.parse_args()
    assert digest(a.baseline_source) == BASE_SHA
    with zipfile.ZipFile(a.baseline_source) as z:
        baseline = {name.removeprefix('StarDroid-1.9.2/'): z.read(name)
                    for name in z.namelist() if not name.endswith('/')}
    hashes = {str(Path(__file__).relative_to(ROOT)): digest(__file__)}
    historical, protected = 0, 0
    for folder in ('native', 'patches', 'app/src/main/java'):
        additions = {str(path.relative_to(ROOT)) for path in (ROOT/folder).rglob('*')
                     if path.is_file() and str(path.relative_to(ROOT)) not in baseline}
        assert additions <= {'patches/native-webfix180.patch'}, ('Unexpected new source', additions)
    for name, data in baseline.items():
        if name.startswith('validation/'):
            assert (ROOT/name).read_bytes() == data, ('Historical receipt changed', name)
            historical += 1
        if (name.startswith(('native/', 'patches/', 'app/src/main/java/'))
                and name not in EDITED_NATIVE):
            assert (ROOT/name).read_bytes() == data, ('Unrelated source change', name)
            hashes[name] = digest(ROOT/name)
            protected += 1
    old_native = json.loads(baseline['validation/final-native192.json'])
    old_effects = json.loads(baseline['validation/final-effects192.json'])
    assets = {'normal/main_951.anim': digest(a.hd_web),
              'carbot/main_951.anim': digest(a.carbot_web)}
    assert all(value == old_effects['ownedAssetSha256'][name]
               for name, value in assets.items()), 'Owned Web assets changed since179'
    prior_ui = a.prior_tree/'native-engine/ui/ui.h'
    assert digest(prior_ui) == old_native['sourceSha256']['native-engine/ui/ui.h']
    for name, expected in old_native['sourceSha256'].items():
        if name.startswith('native-engine/') and name != 'native-engine/ui/ui.h':
            assert digest(ROOT/name) == expected, ('Native engine changed', name)
            hashes[name] = expected
    patch = ROOT/'patches/native-webfix180.patch'
    with tempfile.TemporaryDirectory(prefix='stardroid-web-review180-') as temp:
        temp = Path(temp)
        (temp/'ui').mkdir()
        (temp/'ui/ui.h').write_bytes(prior_ui.read_bytes())
        run = subprocess.run(['patch', '--batch', '--fuzz=0', '-p1', '-i', str(patch)],
                             cwd=temp, capture_output=True, text=True, check=True)
        assert not any(word in run.stdout.lower() for word in ('offset', 'fuzz', 'reject'))
        assert (temp/'ui/ui.h').read_bytes() == (ROOT/'native-engine/ui/ui.h').read_bytes()
    gate_path = ROOT/'validation/webfix180-effects.json'
    effects = json.loads(gate_path.read_text())
    assert effects.get('passed') is True and effects.get('sourceSha256')
    for name, expected in effects['sourceSha256'].items():
        assert digest(ROOT/name) == expected, ('Stale effects validation', name)
        hashes[name] = expected
    visual = json.loads(a.visual_review.read_text())
    assert visual.get('passed') is True and visual.get('authoredDiffuseVisuallyVerified') is True
    assert visual.get('baselineDarkWebVisuallyReproduced') is True
    assert visual.get('reviewedCaptures')
    for item in visual['reviewedCaptures']:
        assert digest(item['path']) == item['sha256'], ('Changed reviewed image', item['path'])
    for name in sorted(EDITED_NATIVE | {'patches/native-webfix180.patch',
                                      'scripts/prepare_native.py', 'native-engine/ui/ui.h'}):
        hashes[name] = digest(ROOT/name)
    assert all(digest(ROOT/name) == expected for name, expected in hashes.items())
    report = {
        'passed': True, 'version': '1.9.2', 'build': 180,
        'sourceSha256': hashes, 'sourcesUnchangedDuringRun': True,
        'baselineSourceSha256': BASE_SHA,
        'effectsReceiptSha256': digest(gate_path),
        'visualReviewSha256': digest(a.visual_review),
        'visualReview': visual,
        'historicalReceiptsUnchanged': historical,
        'protectedSourceFilesUnchanged': protected,
        'nativePatchZeroFuzzReproduction': True,
        'webAssetsUnchangedFrom179': assets,
        'sourceReview': [
            'Only image951 with modifier9 and remap3 requests unlit drawing.',
            'The draw policy suppresses material lighting even when cached material pixels already exist.',
            'CPU and GLES retain authored diffuse RGB and alpha; regular normal-alpha composition is preserved.',
            'Default false leaves other spell, unit, building and terrain draws unchanged.',
            'The GPU background snapshot still accounts for diffuse alpha when a material texture is cached.',
            'No game-data revision, simulation, protocol, Java or import change is part of the rendering fix.'
        ],
        'evidenceBoundary': [
            'Published179 enhanced-lighting capture reproduces the reported black Web; parity alone had missed it.',
            'Authored shader supports a per-draw lighting amount and a lit/unlit mix; proprietary host setup is unavailable.',
            'Review validates authored diffuse appearance and live native/software-GLES regression, not an exact retail-host pixel match.',
            'No physical Android phone or driver was used for this review.'
        ]
    }
    (ROOT/'validation/webfix180-review.json').write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps({'passed': True, 'build': 180, 'historicalReceiptsUnchanged': historical,
                      'protectedSourceFilesUnchanged': protected,
                      'reviewedCaptures': len(visual['reviewedCaptures'])}))


if __name__ == '__main__':
    main()
