#!/usr/bin/env python3
"""Verify real Cartooned sprites, terrain indices and local cache transitions."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import shlex
import struct
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
TILESETS = ('badlands', 'platform', 'install', 'ashworld', 'jungle', 'desert', 'ice', 'twilight')


def sha(path):
    value = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(4 << 20), b''):
            value.update(block)
    return value.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('normal', 'carbot', 'manifest', 'classic', 'work'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/carbot-renderer141.json')
    args = parser.parse_args()
    work = args.work.resolve()
    assert not work.is_relative_to(ROOT), 'Keep private assets and compiled tests outside the source tree'
    work.mkdir(parents=True, exist_ok=True)
    manifest = json.loads(args.manifest.read_text())
    assert manifest['name'] == 'Carbot' and manifest['id'] == 2
    assert isinstance(manifest['imageList'], list) and manifest['imageList']
    assert all(type(i) is int and 0 <= i < 999 for i in manifest['imageList'])
    image_ids = sorted(set(manifest['imageList']))
    ids_file = work / 'image-ids.txt'
    ids_file.write_text('\n'.join(map(str, image_ids)) + '\n')
    # Duplicate values are present in Blizzard's manifest, so the mask is a set.
    files = {'manifest': args.manifest}
    for label, pack in [('normal', args.normal), ('carbot', args.carbot)]:
        files.update({label + '/' + p.name: p for p in sorted(pack.glob('main_*.anim'))})
        if (pack / 'images.rel').is_file():
            files[label + '/images.rel'] = pack / 'images.rel'
        if (pack / 'carbot-hidden-shadows.bin').is_file():
            files[label + '/carbot-hidden-shadows.bin'] = pack / 'carbot-hidden-shadows.bin'
        for subdir in ('hd2/tileset', 'anim'):
            directory = pack / subdir
            if directory.is_dir():
                files.update({label + '/' + str(p.relative_to(pack)): p
                              for p in sorted(directory.rglob('*')) if p.is_file()})
    tile_coverage = []
    for name in TILESETS:
        cv5 = args.classic / 'tileset' / (name + '.cv5')
        data = cv5.read_bytes()
        assert data and len(data) % 52 == 0
        indices = [tile for offset in range(0, len(data), 52)
                   for tile in struct.unpack_from('<16H', data, offset + 20)]
        normal_file = args.normal / 'hd2/tileset' / (name + '.dds.vr4')
        carbot_file = args.carbot / 'hd2/tileset' / (name + '.dds.vr4')
        counts = []
        for path in (normal_file, carbot_file):
            with path.open('rb') as stream:
                size, count, kind = struct.unpack('<IHH', stream.read(8))
            assert size == path.stat().st_size and kind == 0x1002
            assert max(indices) < count, 'Missing referenced ' + name + ' tile'
            counts.append(count)
        files['classic/tileset/' + cv5.name] = cv5
        tile_coverage.append({'tileset': name, 'cv5Entries': len(data)//52,
                              'highestReferencedTile': max(indices),
                              'uniqueReferencedTiles': len(set(indices)),
                              'remasteredTiles': counts[0], 'carbotTiles': counts[1]})
    asset_hashes = {name: sha(path) for name, path in files.items()}
    source = ROOT / 'tests/native_carbot_renderer141.cpp'
    cxx = os.environ.get('CXX', 'g++')
    flags = ['-std=c++17', '-O2', '-g0', '-pthread', '-Wall', '-Wextra']
    raw = subprocess.check_output([cxx, *flags, '-MM', '-MT', 'deps', str(source)], text=True, cwd=ROOT)
    dependencies = {Path(__file__).resolve()}
    for line in raw.replace('\\\n', ' ').splitlines():
        dependencies.update((ROOT / p).resolve() for p in shlex.split(line.partition(':')[2]))
    source_hashes = {str(path.relative_to(ROOT)): sha(path) for path in sorted(dependencies)}
    executable = work / 'carbot-renderer141'
    with (work / 'compile.log').open('w') as log:
        result = subprocess.run([cxx, *flags, str(source), '-o', str(executable)],
                                cwd=ROOT, stdout=log, stderr=subprocess.STDOUT)
    assert result.returncode == 0, 'Compilation failed: ' + str(work / 'compile.log')
    started = time.monotonic()
    result = subprocess.run([str(executable), str(args.normal.resolve()), str(args.carbot.resolve()),
                             str(ids_file), str(work)], cwd=ROOT, capture_output=True,
                            text=True, timeout=1200)
    (work / 'run.log').write_text(result.stdout + result.stderr)
    assert result.returncode == 0, 'Native test failed: ' + (result.stdout + result.stderr)[-4000:]
    data = json.loads(next(line[7:] for line in result.stdout.splitlines() if line.startswith('RESULT ')))
    assert data['passed'] and data['images'] == 999 and data['modeSwitches'] == 12
    assert data['terrainSetsChanged'] == 8 and data['decodedFrames'] > 10000
    assert asset_hashes == {name: sha(path) for name, path in files.items()}, 'Assets changed during test'
    assert source_hashes == {name: sha(ROOT / name) for name in source_hashes}, 'Source changed during test'
    report = {'passed': True, 'testedBuild': 141, 'result': data,
              'sourceSha256': source_hashes, 'assetSha256': asset_hashes,
              'sourcesUnchangedDuringRun': True, 'assetsUnchangedDuringRun': True,
              'manifestDuplicateEntries': len(manifest['imageList']) - len(image_ids),
              'terrainCoverage': tile_coverage, 'runSeconds': time.monotonic() - started,
              'executableSha256': sha(executable), 'runLogSha256': sha(work / 'run.log'),
              'comparisonPreviewSha256': sha(work / 'carbot-renderer141.ppm'),
              'physicalAndroidTested': False,
              'scope': 'Caller-owned Cartooned and Remastered ANIM/DDS artwork through production native '
                       'asset readers. Every direct sprite frame decodes, first/middle/final crops compare '
                       'with full-atlas output, every stock CV5 tile reference fits the Cartooned terrain, '
                       'all eight terrain sets use different pixels, and twelve local style transitions '
                       'preserve borrowed frames while releasing Cartooned caches in Classic. This is '
                       'asset and component validation, not retail visual equivalence, a full map '
                       'playthrough, physical Android performance or a wireless multiplayer test.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(data))


if __name__ == '__main__':
    main()
