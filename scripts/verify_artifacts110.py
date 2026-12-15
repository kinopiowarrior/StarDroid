#!/usr/bin/env python3
"""Verify the actual delivered archives, including isolated engine reconstruction."""
from pathlib import Path, PurePosixPath
import datetime, hashlib, importlib.util, json, subprocess, tempfile

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('package110', ROOT/'scripts/package_test110.py')
seal = importlib.util.module_from_spec(spec)
spec.loader.exec_module(seal)
need = seal.require
sha = seal.sha


def main():
    dist = ROOT/'dist'
    receipt = json.loads((dist/'package110-receipt.json').read_text())
    need(receipt.get('build') == 110 and receipt.get('validated') is True,
         'Final package receipt is missing or failed')
    for name, row in receipt['artifacts'].items():
        p = Path(name)
        need(p.is_file() and p.stat().st_size == row['size'] and seal.file_sha(p) == row['sha256'],
             'Final archive differs: '+p.name)
    source = seal.archive_files(dist/(seal.LABEL+'-source.zip'))
    prefix = seal.LABEL+'/'
    need(all(n.startswith(prefix) for n in source), 'Source ZIP root differs')
    source = {n[len(prefix):]:b for n,b in source.items()}
    snapshot = json.loads(source['SOURCE-SNAPSHOT.json'])
    need(set(source) == set(snapshot['files']) | {'SOURCE-SNAPSHOT.json'},
         'Source snapshot inventory differs')
    for n,h in snapshot['files'].items():
        need(sha(source[n]) == h, 'Source ZIP snapshot mismatch: '+n)
    baseline = seal.archive_files(seal.BASELINE_DIST/'StarDroid-1.1.1-UMS-test109-source.zip')
    old_prefix = 'StarDroid-1.1.1-UMS-test109/'
    historical = {n[len(old_prefix):]:b for n,b in baseline.items()
                  if n.startswith(old_prefix+'validation/')}
    need(all(source.get(n) == b for n,b in historical.items()),
         'Historical validation evidence changed or disappeared')
    old_tests = {n[len(old_prefix):]:b for n,b in baseline.items()
                 if n.startswith(old_prefix+'tests/')}
    need(all(source.get(n) == b for n,b in old_tests.items()),
         'Historical test runner or fixture changed or disappeared')
    native = json.loads(source['NATIVE-BUILD.json'])
    android = json.loads(source['validation/android-build110.json'])
    need(native['versionCode'] == 110 and native['fullCorpusRevalidated'] is False,
         'Final native metadata version/scope differs')
    need(android.get('passed') is True and android.get('matchingTest109Signer') is True,
         'Final Android receipt did not pass')
    apk_path = dist/(seal.LABEL+'.apk')
    need(seal.file_sha(apk_path) == android['apkSha256'] == receipt['apkSha256'],
         'Signed APK hash differs')
    apk = seal.archive_files(apk_path)
    for n,h in android['nativeLibrarySha256'].items():
        need(sha(apk[n]) == h and sha(source['native-libs/'+n.removeprefix('lib/')]) == h,
             'APK/source library differs: '+n)
    with tempfile.TemporaryDirectory(prefix='stardroid-delivered110-') as temporary:
        stage = Path(temporary)
        for n,b in source.items():
            seal.safe_name(n)
            p = stage/n
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes(b)
        result = subprocess.run(['python3', str(stage/'scripts/prepare_native.py')], cwd=stage,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        need(result.returncode == 0, 'Delivered ZIP engine preparation failed')
        reconstructed = {p.relative_to(stage).as_posix():seal.file_sha(p)
                         for p in (stage/'native-engine').rglob('*') if p.is_file()}
        need(reconstructed == native['preparedEngineSources'],
             'Delivered ZIP reconstructed engine differs')
        wrappers = {p.relative_to(stage).as_posix():seal.file_sha(p)
                    for p in (stage/'native/generated').glob('*.cpp')}
        expected = json.loads(source['validation/source-reproduction110.json'])['generatedSources']
        need(wrappers == expected, 'Delivered ZIP generated wrappers differ')
        for n,h in android['sourceSha256'].items():
            need(seal.file_sha(stage/n) == h, 'Delivered ZIP Android source differs: '+n)
    maps = seal.archive_files(dist/'StarDroid-EUD-test-maps110.zip')
    old_maps = seal.archive_files(seal.BASELINE_DIST/'StarDroid-EUD-test-maps109.zip')
    retained = {n:b for n,b in old_maps.items() if PurePosixPath(n).suffix.lower() in {'.scm','.scx'}}
    need(len(retained) == seal.BASELINE_MAP_COUNT and all(maps.get(n) == b for n,b in retained.items()),
         'Retained map bytes differ')
    total_maps = sum(PurePosixPath(n).suffix.lower() in {'.scm','.scx'} for n in maps)
    need(total_maps == receipt['totalScx'], 'Final map count differs')
    release=json.loads(source['validation/ums-release110.json'])
    provenance=json.loads(source[release['originalMapManifest']])
    need(provenance == release['newOriginalMaps'] and len(provenance)==seal.NEW_ORIGINAL_COUNT, 'New original provenance differs')
    for row in provenance:
        need(row['packPath'] in maps and sha(maps[row['packPath']])==row['sha256'] and len(maps[row['packPath']])==row['size'], 'New original bytes differ: '+row['filename'])
    credits=json.loads(maps['SOURCES.json'])
    need(credits['originalCount']==seal.BASELINE_ORIGINAL_COUNT+seal.NEW_ORIGINAL_COUNT and credits['newOriginalCount']==seal.NEW_ORIGINAL_COUNT, 'Final original-map counts differ')
    need(credits['originalSourceCredits'][-seal.NEW_ORIGINAL_COUNT:]==provenance, 'New original source credits differ')
    regression_rows=json.loads(maps['REGRESSION-TESTS.json'])
    expected_regressions=release['newRegressionMaps']
    need(len(regression_rows)==seal.BASELINE_REGRESSION_COUNT+len(expected_regressions), 'Regression-map inventory count differs')
    by_path={row['packPath']:row for row in regression_rows}
    need(len(by_path)==len(regression_rows), 'Repeated regression-map inventory path')
    for entry in expected_regressions:
        row=by_path.get(entry['packPath'])
        need(row is not None and row['license']=='CC0-1.0' and row['lastValidatedBuild']==110, 'New regression-map provenance differs')
        need(sha(maps[entry['packPath']])==row['sha256'] and row['nativeReport']==entry['report'] and row['generator']==entry['generator'], 'New regression-map evidence differs')
        for key in ('requiresEudOptions','note'):
            need(row.get(key)==entry.get(key), 'Regression option requirement or note differs')
    checksums = {}
    for line in maps['SHA256SUMS.txt'].decode().splitlines():
        h,n = line.split('  ',1)
        need(n not in checksums, 'Duplicate map checksum entry')
        checksums[n] = h
        need(n in maps and sha(maps[n]) == h, 'Map ZIP checksum differs: '+n)
    need(set(checksums) == set(maps)-{'SHA256SUMS.txt'}, 'Map checksum inventory differs')
    report = dict(build=110, passed=True, createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
                  sourceEntries=len(source), sourceSnapshotHashes=len(snapshot['files']),
                  preparedEngineFiles=len(reconstructed), generatedWrappers=len(wrappers),
                  actualDeliveredZipReconstructed=True, historicalValidationFiles=len(historical), historicalTestFiles=len(old_tests),
                  retainedMaps=len(retained), newOriginalMaps=len(provenance), newRegressionMaps=len(expected_regressions), totalMaps=total_maps, fullCorpusRevalidated=False,
                  sourceArchiveSha256=seal.file_sha(dist/(seal.LABEL+'-source.zip')),
                  mapsArchiveSha256=seal.file_sha(dist/'StarDroid-EUD-test-maps110.zip'),
                  apkSha256=seal.file_sha(apk_path), sourceSha256={
                      'scripts/verify_artifacts110.py':seal.file_sha(Path(__file__))})
    (dist/'artifact-validation110.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2))


if __name__ == '__main__':
    main()
