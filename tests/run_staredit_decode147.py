#!/usr/bin/env python3
"""Decode the caller-owned Classic editor clips and HD placeholder with the production WebM reader."""
from pathlib import Path
import argparse, hashlib, json, subprocess, sys
import numpy as np
import run_hd2_webm

ROOT = Path(__file__).resolve().parents[1]

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--generation', type=Path, required=True)
    parser.add_argument('--vpx-include', type=Path, required=True)
    parser.add_argument('--vpx-library', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT/'validation/staredit-decode147.json')
    args = parser.parse_args()
    out = args.output.resolve()
    assert not out.is_relative_to(ROOT), 'Owned artwork stays outside the source package'
    staged = out/'assets/HD2/glue'
    staged.mkdir(parents=True, exist_ok=True)
    chosen = {
        'classic-editor.webm': 'classic-webm/glue/mainmenu/editor.webm',
        'classic-editoron.webm': 'classic-webm/glue/mainmenu/editoron.webm',
        'hd-editor-placeholder.webm': 'hd2/glue/mainmenu/editor.webm',
    }
    assets = {}
    for name, relative in chosen.items():
        source = (args.generation/relative).resolve()
        assert source.is_file(), relative
        target = staged/name
        if target.is_symlink(): target.unlink()
        assert not target.exists(), 'Do not replace unexpected audit inputs'
        target.symlink_to(source)
        assets[relative] = {'sha256': sha(source), 'bytes': source.stat().st_size}
    reference = out/'reference.json'
    old_argv = sys.argv
    try:
        sys.argv = [str(run_hd2_webm.__file__), '--assets', str(out/'assets'),
                    '--vpx-include', str(args.vpx_include), '--vpx-library', str(args.vpx_library),
                    '--output', str(out/'decoder'), '--report', str(reference)]
        assert run_hd2_webm.main() == 0
    finally:
        sys.argv = old_argv
    report = json.loads(reference.read_text())
    report.update(testedBuild=147, assetSha256=assets)
    visible = {}
    for name, relative in chosen.items():
        source = args.generation/relative
        target = out/(name+'.rgba')
        result = subprocess.run([str(out/'decoder/webm-test'), str(source), str(target),
                                 '0', '500', '1000', '0'], check=True, capture_output=True, text=True)
        width, height, duration, interval = map(int, result.stdout.split())
        pixels = np.frombuffer(target.read_bytes(), dtype='<u4').reshape(4, height, width)
        alpha = pixels >> 24
        counts = [int(np.count_nonzero(frame)) for frame in alpha]
        assert np.array_equal(pixels[0], pixels[3]), 'Backward seek changes editor pixels'
        if name.startswith('classic-'):
            assert all(count > 0 for count in counts), 'Classic editor picture is blank'
            assert (width, height) == ((204,132) if 'editoron' in name else (160,140))
        else:
            assert not any(counts), 'HD placeholder now contains artwork; review menu behavior'
        visible[relative] = {'width':width, 'height':height, 'durationMs':duration,
                             'intervalMs':interval, 'visiblePixelsAt0_500_1000_0ms':counts,
                             'backwardSeekExact':True}
        target.unlink()
    report['decodedArtwork'] = visible
    report['sourceSha256'][str(Path(__file__).relative_to(ROOT))] = sha(Path(__file__))
    report['scope'] = ('Unchanged production software WebM reader and pinned libvpx decode actual imported '
                       'Classic editor idle/hover clips and the HD placeholder. Independent FFmpeg comparisons '
                       'cover first/middle/last/backward-seek RGBA, plus nonempty Classic alpha at selected times. '
                       'Menu geometry, hover dispatch and close are tested separately; no physical Android claim.')
    args.report.write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps({'passed':report['passed'], 'videos':report['videos'],
                      'selectedFramesCompared':report['selectedFramesCompared']}))

if __name__ == '__main__':
    main()
