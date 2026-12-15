#!/usr/bin/env python3
"""Package unchanged community maps with positive, bounded compatibility evidence.

Unlike package_test110.py, this archive deliberately contains no authored test
fixtures. Evidence retains its actual build number; packaging is not a rerun.
"""
import argparse
import hashlib
import json
from pathlib import Path
import zipfile

ROOT = Path(__file__).resolve().parents[1]


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--maps', type=Path, required=True,
                        help='Extracted test110 map-pack root with SOURCES.json')
    parser.add_argument('--output', type=Path,
                        default=ROOT / 'dist/StarDroid-EUD-community-maps111.zip')
    parser.add_argument('--baseline-zip', type=Path,
                        default=ROOT.parent / 'inputs/StarDroid-EUD-test-maps110.zip')
    args = parser.parse_args()
    source_bytes = (args.maps / 'SOURCES.json').read_bytes()
    originals = json.loads(source_bytes)['originalSourceCredits']
    choices = json.loads((ROOT / 'tests/community_maps111.json').read_text())
    by_path = {row['packPath']: row for row in originals}
    assert len(by_path) == len(originals) == 36
    assert {row['packPath'] for row in choices['maps']} == set(by_path)
    payloads = {}
    included = []
    excluded = []
    for choice in choices['maps']:
        credit = by_path[choice['packPath']]
        src = args.maps / choice['packPath']
        data = src.read_bytes()
        assert digest(data) == credit['sha256'] == choice['sha256'], src
        if not choice['include']:
            excluded.append({'name': src.name, 'reason': choice['reason']})
            continue
        assert choice['evidence'], src
        evidence = []
        for item in choice['evidence']:
            raw = (ROOT / item['path']).read_bytes()
            assert digest(raw) == item['sha256'], item['path']
            evidence.append(item)
        assert choice['packPath'].startswith('Maps/')
        assert len(Path(choice['packPath']).parts) == 2
        payloads[choice['packPath']] = data
        included.append({
            'packPath': choice['packPath'],
            'originalFilename': credit.get('filename', src.name),
            'originalTitle': credit.get('originalMapTitle', credit.get('title')),
            'authorCredit': credit.get('authorCredit'),
            'sourceUrl': credit.get('sourceUrl'),
            'sourceRepository': credit.get('sourceRepository'),
            'suppliedByUser': credit.get('suppliedByUser', not bool(credit.get('sourceUrl'))),
            'sha256': digest(data), 'bytes': len(data),
            'settings': choice['settings'],
            'verifiedScope': choice['scope'],
            'evidence': evidence,
        })
    assert len(included) == 32 and len(excluded) == 4
    manifest = {
        'package': 'StarDroid EUD community maps111',
        'communityMapCount': len(included), 'regressionFixtureCount': 0,
        'allMapBytesUnchanged': True, 'fullPlaythroughCertification': False,
        'scope': 'Collection of original maps with positive bounded compatibility evidence. The evidence build is retained; this package is not a fresh test111 full-corpus run.',
        'sourceManifestSha256': digest(source_bytes),
        'maps': included, 'excluded': excluded,
    }
    rows = []
    for item in included:
        builds = ', '.join(str(x) for x in sorted({e['build'] for e in item['evidence']}))
        rows.append('| ' + ' | '.join([Path(item['packPath']).name, item['settings'], item['verifiedScope'], builds]) + ' |')
    readme = '''# StarDroid EUD community maps

32 original community maps. No regression fixtures or maps created for engine testing.
Import this ZIP in StarDroid. The map files are unchanged; credit remains with
their original authors. `SOURCES.json` records provenance, exact hashes and
the build that supplied each compatibility result.

These are bounded compatibility checks, not completed winning playthroughs.
The evidence below was obtained in builds105–111; collecting it here does not
claim a fresh test111 run of every map.

## Settings and multiplayer

- Keep error recovery off for normal play; none of the listed passes required it.
- Modern timing is required for God Tower4/5 and Personal Wall Defense VT5.
- Universe uses 64-bit wireframes and Modern timing in its verified run.
- “Both” means both timing profiles were verified for the stated interaction.
- Maps marked multiplayer need the authored human slots/opposing teams. Closing
  those slots may cause the map itself to end. Idle test peers do not prove
  physical-phone network behavior.
- Legacy Korean text needs Korean decoding if Auto does not recognize it.
  Text language is separate from the timing and wireframe settings.
- Start a fresh Poker match for the terrain fixes. Old affected saves can retain
  the previously missing card-control units.

## Included maps and verified scope

| Map | Settings / setup | Verified scope | Evidence build |
| --- | --- | --- | --- |
''' + '\n'.join(rows) + '''

“Bounded run” covers the map's authored execution, save continuation and exact
replay over the recorded interval. It does not mean
every custom control or later round was exercised. Full evidence is in the
matching StarDroid source archive at the paths in `SOURCES.json`.

## Not included

''' + '\n'.join('- ' + x['name'] + ': ' + x['reason'] for x in excluded) + '\n'
    payloads['README.md'] = readme.encode('utf-8')
    payloads['SOURCES.json'] = (json.dumps(manifest, ensure_ascii=False, indent=2) + '\n').encode('utf-8')
    payloads['SHA256SUMS.txt'] = ''.join(digest(data) + '  ' + name + '\n' for name, data in sorted(payloads.items())).encode('utf-8')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.output, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        for name, data in sorted(payloads.items()):
            info = zipfile.ZipInfo(name, date_time=(2026, 11, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            archive.writestr(info, data)
    with zipfile.ZipFile(args.output) as archive:
        assert archive.testzip() is None
        assert set(archive.namelist()) == set(payloads)
        assert len(archive.namelist()) == len(payloads) == 35
        for name, data in payloads.items():
            assert archive.read(name) == data
        assert len([n for n in archive.namelist() if n.lower().endswith('.scx')]) == 32
        assert all('Regression' not in n for n in archive.namelist())
        assert not any(x['name'] == Path(n).name for x in excluded for n in archive.namelist())
    receipt = {
        'build': 111, 'passed': True,
        'scope': 'Community-map selection, unchanged payloads and actual ZIP integrity; each gameplay result retains its actual build and scope, without implying a new full-corpus run.',
        'archiveName': args.output.name, 'archiveBytes': args.output.stat().st_size,
        'archivePath': str(args.output.resolve()),
        'archiveSha256': digest(args.output.read_bytes()),
        'sourceSha256': {str(p.relative_to(ROOT)): digest(p.read_bytes()) for p in
                        [Path(__file__).resolve(), ROOT / 'tests/community_maps111.json']},
        'inputSha256': {str(args.baseline_zip.resolve()): digest(args.baseline_zip.read_bytes())},
        'includedOriginals': 32, 'excludedOriginals': 4, 'regressionFixtures': 0,
        'maps': included,
        'allOriginalHashesVerified': True, 'zipCrcPassed': True,
        'exactEntryInventoryVerified': True, 'evidenceReceiptHashesVerified': True,
        'excluded': excluded,
    }
    (ROOT / 'validation/community-maps111.json').write_text(json.dumps(receipt, indent=2) + '\n')
    (ROOT / 'docs/EUD_COMMUNITY_MAPS111.md').write_text(readme)
    print(json.dumps(receipt, indent=2))


if __name__ == '__main__':
    main()
