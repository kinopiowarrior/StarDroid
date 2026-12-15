#!/usr/bin/env python3
"""Independent read-only audit of delivered109 archives and retained108 bytes.

This does not import the package/seal/verifier implementation, execute native
code, or replace Android signature verification. Keep the resulting receipt
outside the source ZIP to avoid a recursive archive hash dependency.
"""
import argparse
import datetime
import hashlib
import json
from pathlib import Path, PurePosixPath
import stat
import zipfile

BASE_SOURCE = '67e63108f888de50b191c19b63185f905fc66970eaa490ab32e1585119c55e04'
BASE_MAPS = '6f1ed0d375a4cb43ea26bfddee442aeea6554692effae9c7c30fff50e53c925d'
LABEL = 'StarDroid-1.1.1-UMS-test109'


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


def file_digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


class Archive:
    def __init__(self, path, prefix=''):
        self.path = path
        self.z = zipfile.ZipFile(path)
        self.members = {}
        for info in self.z.infolist():
            name = info.filename
            parts = PurePosixPath(name).parts
            require(name and not name.startswith('/') and '..' not in parts
                    and '\\' not in name and '\0' not in name,
                    'Unsafe archive entry: ' + name)
            require(not stat.S_ISLNK(info.external_attr >> 16),
                    'Symlink archive entry: ' + name)
            if info.is_dir():
                continue
            require(name.startswith(prefix), 'Unexpected source prefix: ' + name)
            key = name[len(prefix):]
            require(key not in self.members, 'Duplicate archive entry: ' + name)
            self.members[key] = info

    def read(self, name):
        require(name in self.members, 'Missing archive entry: ' + name)
        return self.z.read(self.members[name])

    def hashes(self):
        return {name: digest(self.read(name)) for name in self.members}

    def json(self, name):
        return json.loads(self.read(name))


def main():
    p = argparse.ArgumentParser(description=__doc__)
    for name in ('source', 'maps', 'apk', 'baseline-source', 'baseline-maps', 'output'):
        p.add_argument('--' + name, type=Path, required=True)
    a = p.parse_args()
    inputs = [a.source, a.maps, a.apk, a.baseline_source, a.baseline_maps]
    before = {str(path.resolve()): file_digest(path) for path in inputs}
    require(file_digest(a.baseline_source) == BASE_SOURCE, 'Delivered108 source differs')
    require(file_digest(a.baseline_maps) == BASE_MAPS, 'Delivered108 map archive differs')
    source = Archive(a.source, LABEL + '/')
    old_source = Archive(a.baseline_source, 'StarDroid-1.1.1-UMS-test108/')
    maps, old_maps, apk = Archive(a.maps), Archive(a.baseline_maps), Archive(a.apk)
    source_hashes, old_source_hashes = source.hashes(), old_source.hashes()
    map_hashes, old_map_hashes, apk_hashes = maps.hashes(), old_maps.hashes(), apk.hashes()

    snapshot = source.json('SOURCE-SNAPSHOT.json')
    require(snapshot['label'] == LABEL and snapshot['baseArchiveSha256'] == BASE_SOURCE,
            'Source snapshot version/baseline mismatch')
    require(snapshot['files'] == {n: h for n, h in source_hashes.items()
                                 if n != 'SOURCE-SNAPSHOT.json'},
            'Source snapshot does not match exact delivered membership/bytes')
    historical = [n for n in old_source_hashes if n.startswith(('tests/', 'validation/'))]
    for name in historical:
        require(source_hashes.get(name) == old_source_hashes[name],
                'Historical test or evidence changed: ' + name)
    forbidden_parts = {'native-engine', 'build-native', 'dist', 'game-data', 'game-data1161'}
    forbidden_suffixes = {'.mpq', '.exe', '.apk', '.p12', '.pfx', '.jks', '.keystore', '.pem', '.key'}
    for name in source_hashes:
        path = PurePosixPath(name)
        require(not (set(path.parts) & forbidden_parts) and path.suffix.lower() not in forbidden_suffixes,
                'Forbidden source payload: ' + name)
        if path.suffix.lower() in {'.scx', '.scm', '.zip', '.jar', '.gz', '.tgz', '.7z'}:
            require(source_hashes[name] == old_source_hashes.get(name),
                    'New or altered bundled map/archive in source: ' + name)

    native = source.json('NATIVE-BUILD.json')
    require(native['versionCode'] == 109 and native['nativeSimulationVersion'] == 109
            and native['multiplayerProtocolBuild'] == 78 and native['saveSchema'] == 19,
            'Native build version/protocol/schema mismatch')
    require(native['fullCorpusRevalidated'] is False, 'Historical full corpus promoted to current')
    expected_libs = {f'native-libs/{abi}/{name}' for abi in ('arm64-v8a', 'x86_64')
                     for name in ('libopenbw.so', 'libsmacker.so')}
    require(set(native['nativeLibraries']) == expected_libs, 'Native library inventory mismatch')
    for name, sha in native['nativeLibraries'].items():
        require(source_hashes.get(name) == sha == apk_hashes.get('lib/' + name[len('native-libs/'):]),
                'Source/APK native library differs: ' + name)
    for name, sha in native['validationHashes'].items():
        require(source_hashes.get(name) == sha, 'Delivered native report pin mismatch: ' + name)
    release = source.json(native['releaseReceipt'])
    require(digest(source.read(native['releaseReceipt'])) == native['releaseReceiptSha256'],
            'Delivered release receipt pin mismatch')
    require(release['complete'] is True and release['integrationPassed'] is True
            and release['artifacts']['apk']['sha256'] == file_digest(a.apk),
            'Release does not bind final APK')
    plan = source.json(release['releasePlan']['path'])
    require(source_hashes[release['releasePlan']['path']] == release['releasePlan']['sha256'],
            'Delivered release plan pin mismatch')
    for name, row in release['reports'].items():
        require(source_hashes.get(name) == row['sha256'], 'Delivered report changed: ' + name)
    undertower = source.json('validation/eud-undertower109.json')
    require(undertower.get('boundedCompatibilityPassed') is True
            and undertower.get('complete') is True and undertower.get('diagnosticOnly') is False,
            'UnderTower report does not establish completed bounded control acceptance')
    require(release['reports']['validation/eud-undertower109.json'].get('boundedCompatibilityPassed') is True,
            'Release receipt lost the bounded UnderTower acceptance label')
    require(len(undertower.get('runs', [])) == 6
            and {(r.get('timingProfile'), r.get('inputScript')) for r in undertower['runs']}
            == {(t, script) for t in (1, 2) for script in ('qn', 'q', 'idle')},
            'UnderTower controls do not cover both profiles and both omitted-input controls')

    is_map = lambda n: PurePosixPath(n).suffix.lower() in {'.scx', '.scm'}
    retained_maps = {n for n in old_map_hashes if is_map(n)}
    require(len(retained_maps) == 109, 'Unexpected retained map count')
    for name, sha in old_map_hashes.items():
        target = name if name in retained_maps else 'Historical test108/' + name
        require(map_hashes.get(target) == sha, 'Retained map or provenance changed: ' + name)
    originals = plan['newOriginalMaps']
    regressions = plan['newRegressionMaps']
    require(len(originals) == 7 and len(regressions) == 5, 'Unexpected new map inventory')
    require(source.json(plan['originalMapManifest']) == originals, 'Original manifest differs from plan')
    sources_doc = maps.json('SOURCES.json')
    require(sources_doc.get('build') == 109 and sources_doc.get('originalCount') == 35
            and sources_doc.get('retainedOriginalCount') == 28 and sources_doc.get('newOriginalCount') == 7,
            'Map source manifest version/counts differ')
    credits = sources_doc['originalSourceCredits']
    old_credits = old_maps.json('SOURCES.json')['originalSourceCredits']
    require(credits[:len(old_credits)] == old_credits and credits[len(old_credits):] == originals,
            'Original authorship/provenance rows changed')
    for row in originals:
        require(map_hashes.get(row['packPath']) == row['sha256']
                and len(maps.read(row['packPath'])) == row['size'],
                'Original uploaded map payload differs: ' + row['filename'])
        require(row['bundledInGame'] is False and row['suppliedByUser'] is True
                and row.get('license') != 'CC0-1.0', 'Original map licensing/bundling differs')
    regression_rows = maps.json('REGRESSION-TESTS.json')
    require(len(regression_rows) == 86, 'Unexpected regression map count')
    old_regressions = old_maps.json('REGRESSION-TESTS.json')
    require(regression_rows[:len(old_regressions)] == [dict(row, validationStatus=
            'Historical evidence; not automatically revalidated by test109') for row in old_regressions],
            'Historical regression evidence was altered or promoted to current')
    by_path = {r['packPath']: r for r in regression_rows}
    for item in regressions:
        row = by_path[item['packPath']]
        require(map_hashes.get(row['packPath']) == row['sha256']
                and row['license'] == 'CC0-1.0' and row['lastValidatedBuild'] == 109,
                'New regression payload/provenance mismatch')
        require(source_hashes[row['nativeReport']] == row['nativeReportSha256']
                and source_hashes[row['generator']] == row['generatorSha256'],
                'New regression evidence/generator pin mismatch')
        evidence = source.json(row['nativeReport'])
        require(evidence.get('passed') is True and not any(evidence.get(key) is True
                for key in ('staticEvidenceOnly', 'diagnosticOnly', 'assessmentOnly')),
                'New positive regression lacks passing runtime evidence')
    expected_maps = retained_maps | {r['packPath'] for r in originals + regressions}
    require({n for n in map_hashes if is_map(n)} == expected_maps and len(expected_maps) == 121,
            'Unexpected map archive payload membership')
    for name, sha in source_hashes.items():
        require(sha not in {map_hashes[r['packPath']] for r in originals},
                'Community map copied into source: ' + name)
    sums = {}
    for line in maps.read('SHA256SUMS.txt').decode().splitlines():
        sha, name = line.split('  ', 1)
        require(name not in sums, 'Duplicate map checksum row: ' + name)
        sums[name] = sha
    require(sums == {n: h for n, h in map_hashes.items() if n != 'SHA256SUMS.txt'},
            'Map checksum inventory differs from delivered archive')
    for name, sha in native['validationHashes'].items():
        require(map_hashes.get('Evidence test109/' + PurePosixPath(name).name) == sha,
                'Map-pack evidence differs from source: ' + name)

    after = {str(path.resolve()): file_digest(path) for path in inputs}
    require(before == after, 'Artifact changed during independent audit')
    report = dict(build=109, passed=True, createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
                  inputSha256=before, inputUnchangedDuringAudit=True,
                  auditorSha256=file_digest(Path(__file__)),
                  historicalSourceFilesUnchanged=len(historical), retainedMapPayloadsUnchanged=109,
                  newOriginalMapsUnchanged=7, newRegressionMaps=5, totalMaps=121,
                  sourceFileCount=len(source_hashes), sourceSnapshotExact=True,
                  sourceApkNativeLibrariesMatch=sorted(expected_libs),
                  reportPinsAndMapEvidenceExact=True, originalCreditsPreserved=True,
                  underTowerBoundedControlFlagsVerified=True,
                  limits=['Read-only independent archive and provenance audit.',
                          'Android signature verification and native source reconstruction have separate receipts.',
                          'Historical evidence is not promoted to current compatibility; no full map playthrough claim.'])
    a.output.parent.mkdir(parents=True, exist_ok=True)
    a.output.write_text(json.dumps(report, indent=2, ensure_ascii=False) + '\n')
    print(json.dumps(report, indent=2, ensure_ascii=False))


if __name__ == '__main__':
    main()
