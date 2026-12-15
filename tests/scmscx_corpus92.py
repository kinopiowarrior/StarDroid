#!/usr/bin/env python3
"""Fetch the pinned random scmscx.com corpus and inspect unchanged MPQ/CHK data.

No map bytes or extracted audio are admitted to the APK/source distribution.
The manifest records a seeded draw from a captured public search pool; this
script verifies that draw and exact downloaded hashes, then inventories data.
"""
from pathlib import Path
import argparse, collections, concurrent.futures, hashlib, json, random, struct, subprocess
from scan_ums_corpus90 import inspect, sections, strings

ROOT = Path(__file__).resolve().parents[1]
MAX_BYTES = 8 * 1024 * 1024


def digest(data):
    return hashlib.sha256(data).hexdigest()


def verify_selection(manifest):
    rng = random.Random(manifest['seed'])
    offsets = rng.sample(range(manifest['initialTotalResults'] - 300), 4)
    if offsets != [p['offset'] for p in manifest['poolPages']]:
        raise ValueError('Seeded page offsets differ')
    pool = {row['id']: row for page in manifest['poolPages'] for row in page['maps']}
    order = list(pool)
    rng.shuffle(order)
    if len(pool) != manifest['poolCount'] or order != manifest['shuffledMapIds']:
        raise ValueError('Seeded shuffled pool differs')
    if order[:len(manifest['screened'])] != [x['id'] for x in manifest['screened']]:
        raise ValueError('Screening did not follow the seeded order')
    selected = [x for x in manifest['screened'] if x['selected']]
    if [x['id'] for x in selected] != [x['id'] for x in manifest['maps']]:
        raise ValueError('Pinned maps differ from screened selection')
    for item in selected:
        if item['properties']['triggers'] <= 3 or not any(o in (2, 6) for o in item['playerOwners'][:8]):
            raise ValueError('Selected map does not meet recorded UMS/human criteria')
        if not 0 < item['bytes'] <= MAX_BYTES:
            raise ValueError('Selected map exceeds recorded size limit')
    hashes = [x['sha256'] for x in manifest['maps']]
    if len(set(hashes)) != len(hashes):
        raise ValueError('Duplicate corpus archive')
    previous = set()
    for path in [ROOT/'tests/ums_corpus90_sources.json', ROOT/'validation/ums89-integration.json']:
        data = json.loads(path.read_text())
        previous.update(x.get('sha256') for x in data.get('maps', data.get('results', [])))
    if previous.intersection(hashes):
        raise ValueError('Corpus overlaps prior downloaded map hashes')


def download(url, path):
    temporary = path.with_suffix(path.suffix + '.part')
    subprocess.run(['curl', '-fLsS', '--retry', '1', '--max-time', '60',
                    '--max-filesize', str(MAX_BYTES), '-A', 'Mozilla/5.0',
                    url, '-o', str(temporary)], check=True)
    temporary.replace(path)


def extra_features(chk):
    sec = sections(chk)
    table = strings(sec)
    data = sec.get('UNIx', sec.get('UNIS', [b'']))[-1]
    names = []
    if len(data) >= 3648:
        for unit in range(228):
            index = struct.unpack_from('<H', data, 3192 + 2*unit)[0]
            if index and index < len(table):
                names.append({'unitId': unit, 'useDefaultStats': data[unit] != 0,
                              'stringId': index, 'name': ''.join(c for c in table[index] if c >= ' ' or c in '\n\t')})
    owners = collections.Counter()
    valid_owners = collections.Counter()
    for block in sec['UNIT']:
        for p in range(0, len(block) - 35, 36):
            owners[block[p + 16]] += 1
            if struct.unpack_from('<H', block, p + 8)[0] < 228:
                valid_owners[block[p + 16]] += 1
    return {'allUnitNameOverrides': names,
            'unitNameOverridesWithDefaultStats': sum(x['useDefaultStats'] for x in names),
            'placedOwnerCounts': dict(sorted(owners.items())),
            'extendedPlacedOwners': sorted(owner for owner in owners if owner >= 12),
            'extendedPlacedOwnersForValidUnitType': sorted(owner for owner in valid_owners if owner >= 12)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--download', action='store_true')
    parser.add_argument('--corpus-dir', type=Path, default=ROOT/'build-native/ums92-maps')
    parser.add_argument('--extractor', type=Path)
    args = parser.parse_args()
    manifest_path = ROOT/'tests/ums_corpus92_sources.json'
    manifest = json.loads(manifest_path.read_text())
    verify_selection(manifest)
    base = args.corpus_dir.resolve()
    for name in ['maps', 'chk']:
        (base/name).mkdir(parents=True, exist_ok=True)
    extractor = args.extractor.resolve() if args.extractor else base/'extract-map'
    if not extractor.exists():
        subprocess.run(['g++', '-std=c++17', '-O1', '-I', str(ROOT/'native-engine'),
                        str(ROOT/'tests/native_mission_extract.cpp'), '-o', str(extractor)], check=True)
    extractor.chmod(extractor.stat().st_mode | 0o111)
    sources = [manifest_path, Path(__file__).resolve(), ROOT/'tests/scan_ums_corpus90.py',
               ROOT/'tests/native_mission_extract.cpp', extractor]
    before = {str(path.relative_to(ROOT) if path.is_relative_to(ROOT) else path):
              digest(path.read_bytes()) for path in sources}

    def process(item):
        path = base/'maps'/item['filename']
        if not path.exists():
            if not args.download:
                raise FileNotFoundError(str(path) + ' (use --download)')
            download(item['downloadUrl'], path)
        raw = path.read_bytes()
        if digest(raw) != item['sha256'] or len(raw) != item['bytes']:
            raise ValueError('Map hash/length mismatch: ' + item['filename'])
        target = base/'chk'/(item['filename'] + '.chk')
        result = subprocess.run([str(extractor), str(path), 'staredit/scenario.chk', str(target)],
                                capture_output=True, text=True, timeout=30)
        if digest(path.read_bytes()) != item['sha256']:
            raise ValueError('Source archive changed during extraction: ' + item['filename'])
        if result.returncode:
            return dict(item, extractionPassed=False, extractionError=(result.stdout + result.stderr).strip())
        chk = target.read_bytes()
        try:
            features = inspect(chk)
            features.update(extra_features(chk))
            return dict(item, extractionPassed=True, chkSha256=digest(chk), chkBytes=len(chk),
                        siteChkHashMatches=digest(chk) == item['siteChkSha256'], features=features)
        except Exception as error:
            return dict(item, extractionPassed=True, chkSha256=digest(chk), chkBytes=len(chk),
                        inventoryError=str(error))

    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as workers:
        maps = list(workers.map(process, manifest['maps']))
    report = {'mapCount': len(maps), 'selectionVerified': True,
              'manifestSha256': digest(manifest_path.read_bytes()),
              'inspectorSha256': before,
              'inspectorUnchangedDuringRun': all(digest(path.read_bytes()) == before[
                  str(path.relative_to(ROOT) if path.is_relative_to(ROOT) else path)] for path in sources),
              'archiveBytesUnchanged': True,
              'scope': 'Seeded random selection, unchanged MPQ extraction and actual CHK inventory; not a playthrough.',
              'site': manifest['site'], 'maps': maps}
    (ROOT/'validation/ums-corpus-features92.json').write_text(json.dumps(report, indent=2, ensure_ascii=False)+'\n')
    native = {'maps': [dict(filename=x['filename'], sha256=x['sha256'], source_url=x['sourceUrl'],
                           local_path=str(base/'maps'/x['filename'])) for x in maps]}
    (base/'native-corpus.json').write_text(json.dumps(native, indent=2)+'\n')
    print(json.dumps({'maps': len(maps), 'selectionVerified': True,
                      'extracted': sum(x['extractionPassed'] for x in maps),
                      'inventoryErrors': sum('inventoryError' in x for x in maps),
                      'withCustomNames': sum(bool(x.get('features', {}).get('allUnitNameOverrides')) for x in maps),
                      'withWavReferences': sum(bool(x['wavPaths']) for x in maps)}))


if __name__ == '__main__':
    main()
