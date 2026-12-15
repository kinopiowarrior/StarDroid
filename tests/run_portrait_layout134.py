#!/usr/bin/env python3
"""Check the production HD console against the user's imported portrait artwork.

First run FrontendVisual134Harness with run_remastered_ui.py for the candidate
and the sealed 1.7.1 baseline. This test consumes their actual console rasters,
not a second implementation of RemasteredArt.console. Pillow independently
decodes the original DDS files; no game artwork is stored in the repository.
"""
from pathlib import Path
import argparse
import hashlib
import json
import subprocess

import numpy as np
from PIL import Image
from scipy.signal import fftconvolve

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def register(rim, console):
    """Locate the separately authored rim within the console using opaque RGB."""
    mask = (rim[:, :, 3] == 255).astype(np.float64)
    error = np.zeros((console.shape[0] - rim.shape[0] + 1,
                      console.shape[1] - rim.shape[1] + 1))
    for channel in range(3):
        image = console[:, :, channel].astype(np.float64)
        template = rim[:, :, channel].astype(np.float64)
        error += (fftconvolve(image * image, mask[::-1, ::-1], mode='valid')
                  - 2 * fftconvolve(image, (mask * template)[::-1, ::-1], mode='valid')
                  + np.sum(mask * template * template))
    y, x = np.unravel_index(np.argmin(error), error.shape)
    return int(x), int(y), float(error[y, x] / (3 * mask.sum()))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ['java-home', 'assets', 'baseline', 'candidate', 'output']:
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/portrait-layout134.json')
    parser.add_argument('--tested-build', type=int, default=134)
    args = parser.parse_args()
    output = args.output.resolve()
    assert not output.is_relative_to(ROOT), 'Use private scratch space for imported artwork.'
    output.mkdir(parents=True, exist_ok=True)
    production = ROOT / 'app/src/main/java/org/openbw/androidtest'
    probe = output / 'PortraitGeometry134.java'
    probe.write_text('''package org.openbw.androidtest;
public class PortraitGeometry134 { public static void main(String[] args) {
  for (int race = 0; race < 3; race++) System.out.printf("%d %d %d %d %d %d %d %d%n",
    race, PortraitLayout134.rimLeft(race), PortraitLayout134.RIM_TOP,
    PortraitLayout134.RIM_SIZE, PortraitLayout134.videoLeft(race),
    PortraitLayout134.videoTop(), PortraitLayout134.VIDEO_WIDTH, PortraitLayout134.VIDEO_HEIGHT);
}}''')
    subprocess.run([str(args.java_home / 'bin/javac'), '--release', '8', '-d', str(output),
                    str(production / 'PortraitLayout134.java'), str(probe)], check=True)
    raw = subprocess.check_output([str(args.java_home / 'bin/java'), '-cp', str(output),
                                   'org.openbw.androidtest.PortraitGeometry134'], text=True)
    geometry = [list(map(int, line.split())) for line in raw.splitlines()]
    sources = [production / name for name in ['PortraitLayout134.java', 'NativeHud.java',
                                              'NativePortrait.java', 'RemasteredArt.java']]
    sources.append(Path(__file__))
    source_hashes = {str(f.relative_to(ROOT)): sha(f) for f in sources}
    assets, results = {}, []
    for values, race_name, crop, movie in zip(geometry, ['zerg', 'terran', 'protoss'],
            [456, 468, 442], ['zhydra/zhyfid00', 'tmarine/tmafid00', 'pdragoon/pdrfid00']):
        race, rx, ry, size, vx, vy, vw, vh = values
        directory = args.assets / 'hd2/game/consoles' / race_name
        rim_path, right_path = directory / 'conover.dds', directory / 'console_right.dds'
        rim = np.array(Image.open(rim_path).convert('RGBA'))
        right = np.array(Image.open(right_path).convert('RGBA'))
        x, y, mse = register(rim, right)
        assert mse < 150, (race_name, 'Cannot independently register the authored rim', mse)
        assert (rx, ry) == (808 + x - crop, 960 - right.shape[0] + y), (race_name, values, x, y)
        assert size == rim.shape[0] == rim.shape[1]
        assert rx <= vx < vx + vw <= rx + size and ry <= vy < vy + vh <= ry + size

        movie_path = args.assets / 'hd2/portrait' / (movie + '.webm')
        dimensions = json.loads(subprocess.check_output(['ffprobe', '-v', 'error',
            '-select_streams', 'v:0', '-show_entries', 'stream=width,height',
            '-of', 'json', str(movie_path)], text=True))['streams'][0]
        assert vw * dimensions['height'] == vh * dimensions['width'], 'Portrait aspect changed'

        before_path = args.baseline / ('console-race%d.png' % race)
        after_path = args.candidate / ('console-race%d.png' % race)
        before = np.array(Image.open(before_path).convert('RGBA'))
        after = np.array(Image.open(after_path).convert('RGBA'))
        assert before.shape == after.shape == (960, 1280, 4)
        changed_region = np.zeros((960, 1280), dtype=bool)
        changed_region[820:932, 826:946] = True  # Previous Classic portrait hole.
        changed_region[vy:vy + vh, vx:vx + vw] = True
        outside = np.any(before != after, axis=2) & ~changed_region
        assert not outside.any(), (race_name, 'Unrelated console pixels changed', int(outside.sum()))

        actual = after[vy:vy + vh, vx:vx + vw]
        authored = rim[vy - ry:vy - ry + vh, vx - rx:vx - rx + vw]
        assert np.array_equal(actual[:, :, 3], authored[:, :, 3]), (race_name, 'HD aperture alpha differs')
        # Independent BC1/DXT interpolation may round RGB by one channel value.
        opaque = authored[:, :, 3] == 255
        error = np.abs(actual[:, :, :3].astype(int) - authored[:, :, :3].astype(int))
        assert error[opaque].max(initial=0) <= 1, (race_name, 'HD bezel RGB differs', error[opaque].max())
        old_only = np.zeros((960, 1280), dtype=bool)
        old_only[820:932, 826:946] = True
        old_only[vy:vy + vh, vx:vx + vw] = False
        yy, xx = np.nonzero(old_only)
        source_alpha = right[yy - (960 - right.shape[0]), xx - 808 + crop, 3]
        assert np.array_equal(after[yy, xx, 3], source_alpha), (race_name, 'Classic hole not repaired')
        for path in [rim_path, right_path, movie_path]:
            assets[str(path.relative_to(args.assets))] = sha(path)
        results.append(dict(race=race_name, authoredRimMatch=[x, y], opaqueRgbMatchMse=mse,
            rimRect=[rx, ry, size, size], movieRect=[vx, vy, vw, vh],
            originalMovie=[dimensions['width'], dimensions['height']],
            changedPixels=int(np.any(before != after, axis=2).sum()),
            unrelatedChangedPixels=int(outside.sum()), alphaPixelsChecked=int(vw * vh),
            oldHolePixelsRepaired=int(old_only.sum()),
            baselineRasterSha256=sha(before_path), candidateRasterSha256=sha(after_path)))
    assert source_hashes == {name: sha(ROOT / name) for name in source_hashes}
    result = dict(passed=True, testedBuild=args.tested_build, races=results, sourceSha256=source_hashes,
        assetSha256=assets, physicalAndroidTested=False,
        scope='Actual production composed console rasters, independently decoded authored DDS alpha and RGB, image registration, compiled production geometry, and real portrait WebM dimensions.',
        limits=['Raster output comes from the deterministic Java2D Canvas adapter, not a physical Android device.',
                'Playback lifecycle and held frames are covered separately by portrait-playback%d.' % args.tested_build])
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(dict(passed=True, testedBuild=args.tested_build, races=results)))


if __name__ == '__main__':
    main()
